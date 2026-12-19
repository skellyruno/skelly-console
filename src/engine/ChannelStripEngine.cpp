#include "ChannelStripEngine.h"
#include <cmath>

namespace skelly
{
    namespace
    {
        class PluginEditorWindow final : public juce::DocumentWindow
        {
        public:
            PluginEditorWindow(const juce::String& title,
                               juce::AudioProcessorEditor* editor,
                               std::function<void()> onClose)
                : DocumentWindow(title, juce::Colour(0xff101315), DocumentWindow::closeButton),
                  closeCb(std::move(onClose))
            {
                setUsingNativeTitleBar(true);
                setContentOwned(editor, true);
                setAlwaysOnTop(true);
                centreWithSize(getWidth(), getHeight());
                setVisible(true);
            }

            void closeButtonPressed() override
            {
                if (closeCb) closeCb();
            }

        private:
            std::function<void()> closeCb;
        };

        const char* defaultChannelName(int idx)
        {
            static constexpr const char* kNames[kNumConsoleChannels] = {
                "Mic 1 (Vocal)", "Line 1 (Instrumental)", "Mic 2 (Kick)", "Mic 3 (Room)",
                "Line 5 (pad L)", "Line 6 (pad R)", "Line 7", "Line 8"
            };
            return (idx >= 0 && idx < kNumConsoleChannels) ? kNames[idx] : "Input";
        }
    } // namespace

    ChannelStripEngine::ChannelStripEngine(int index)
        : channelIndex(index), channelName(defaultChannelName(index))
    {
        scratchPrintBuf.setSize(2, 4096);
        scratchMonBuf.setSize(2, 4096);
    }

    ChannelStripEngine::~ChannelStripEngine()
    {
        closeAllEditors();
        releaseResources();
    }

    void ChannelStripEngine::prepareToPlay(double sampleRate, int maxBlockSize)
    {
        currentSampleRate = sampleRate > 0.0 ? sampleRate : 48000.0;
        currentBlockSize  = juce::jmax(32, maxBlockSize);

        scratchPrintBuf.setSize(2, currentBlockSize, false, true, true);
        scratchMonBuf.setSize(2, currentBlockSize, false, true, true);

        // Exact 80 Hz HPF coefficient for current sample rate + 12 ms clickless ramps
        hpfCoeff = std::exp(-juce::MathConstants<float>::twoPi * 80.0f / static_cast<float>(currentSampleRate));
        hpfPrevIn = 0.0f;
        hpfPrevOut = 0.0f;
        smoothInGain.reset(currentSampleRate, 0.012);
        smoothFader.reset(currentSampleRate, 0.012);

        for (auto& slot : printSlots)
            if (slot.instance != nullptr)
                slot.instance->prepareToPlay(currentSampleRate, currentBlockSize);

        for (auto& slot : monitorSlots)
            if (slot.instance != nullptr)
                slot.instance->prepareToPlay(currentSampleRate, currentBlockSize);

        recalculateLatency();
    }

    void ChannelStripEngine::releaseResources()
    {
        for (auto& slot : printSlots)
            if (slot.instance != nullptr)
                slot.instance->releaseResources();

        for (auto& slot : monitorSlots)
            if (slot.instance != nullptr)
                slot.instance->releaseResources();
    }

    void ChannelStripEngine::processChannel(const float* hardwareIn,
                                            float* printOut,
                                            float* monitorBusL,
                                            float* monitorBusR,
                                            int numSamples,
                                            bool anySoloActive)
    {
        const float targetInGain = juce::Decibels::decibelsToGain(inputGainDb.load(std::memory_order_relaxed))
                                   * (phaseInverted.load(std::memory_order_relaxed) ? -1.0f : 1.0f);
        smoothInGain.setTargetValue(targetInGain);
        const bool useHpf = hpfEnabled.load(std::memory_order_relaxed);
        const bool recordWet = printWet.load(std::memory_order_relaxed) && !globalDryRec.load(std::memory_order_relaxed);

        float* pL = scratchPrintBuf.getWritePointer(0);
        float* pR = scratchPrintBuf.getWritePointer(1);

        float inPk = 0.0f;
        for (int i = 0; i < numSamples; ++i)
        {
            float s = (hardwareIn != nullptr ? hardwareIn[i] : 0.0f) * smoothInGain.getNextValue();
            if (useHpf)
            {
                const float y = hpfCoeff * (hpfPrevOut + s - hpfPrevIn);
                hpfPrevIn = s;
                hpfPrevOut = y;
                s = y;
            }
            pL[i] = s;
            pR[i] = s;
            const float a = std::abs(s);
            if (a > inPk) inPk = a;
        }
        inputPeak.store(inPk, std::memory_order_relaxed);

        // If SAFE DRY mode is active, send clean pre-insert signal to DAW while still monitoring wet
        if (printOut != nullptr && !recordWet)
            std::memcpy(printOut, pL, static_cast<size_t>(numSamples) * sizeof(float));

        // Process up to 8 Print VST3 inserts in strict real-time mode
        juce::AudioBuffer<float> printView(scratchPrintBuf.getArrayOfWritePointers(), 2, numSamples);
        for (auto& slot : printSlots)
        {
            if (slot.instance != nullptr && !slot.bypassed.load(std::memory_order_relaxed))
            {
                emptyMidi.clear();
                slot.instance->processBlock(printView, emptyMidi);
            }
        }

        // Write post-Print wet signal to DAW send buffer
        if (printOut != nullptr && recordWet)
            std::memcpy(printOut, pL, static_cast<size_t>(numSamples) * sizeof(float));

        // Parallel Monitor tap (heard, never recorded) — respects Mute + Solo + clickless fader ramp
        const bool audible = monitorEnabled.load(std::memory_order_relaxed) &&
                             !muted.load(std::memory_order_relaxed) &&
                             (!anySoloActive || soloed.load(std::memory_order_relaxed));

        const float faderVal = faderDb.load(std::memory_order_relaxed);
        const float targetFader = (!audible || faderVal <= -59.5f) ? 0.0f : juce::Decibels::decibelsToGain(faderVal);
        smoothFader.setTargetValue(targetFader);
        const float panAngle = (panValue.load(std::memory_order_relaxed) + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
        const float panL = std::cos(panAngle);
        const float panR = std::sin(panAngle);

        float* mL = scratchMonBuf.getWritePointer(0);
        float* mR = scratchMonBuf.getWritePointer(1);
        std::memcpy(mL, pL, static_cast<size_t>(numSamples) * sizeof(float));
        std::memcpy(mR, pR, static_cast<size_t>(numSamples) * sizeof(float));

        juce::AudioBuffer<float> monView(scratchMonBuf.getArrayOfWritePointers(), 2, numSamples);
        for (auto& slot : monitorSlots)
        {
            if (slot.instance != nullptr && !slot.bypassed.load(std::memory_order_relaxed))
            {
                emptyMidi.clear();
                slot.instance->processBlock(monView, emptyMidi);
            }
        }

        float postPk = 0.0f;
        for (int i = 0; i < numSamples; ++i)
        {
            const float g = smoothFader.getNextValue();
            // NaN/Inf + +12 dBFS safety clamp so buggy 3rd-party VST3s never blow up monitors
            const float sl = std::isfinite(mL[i]) ? juce::jlimit(-4.0f, 4.0f, mL[i]) : 0.0f;
            const float sr = std::isfinite(mR[i]) ? juce::jlimit(-4.0f, 4.0f, mR[i]) : 0.0f;
            const float l = sl * g * panL;
            const float r = sr * g * panR;
            const float a = juce::jmax(std::abs(l), std::abs(r));
            if (a > postPk) postPk = a;

            if (monitorBusL != nullptr) monitorBusL[i] += l;
            if (monitorBusR != nullptr) monitorBusR[i] += r;
        }
        faderPeak.store(postPk, std::memory_order_relaxed);
        if (postPk >= 0.99f || inPk >= 0.99f)
            clipped.store(true, std::memory_order_relaxed);
    }

    void ChannelStripEngine::setPrintPlugin(int slotIdx,
                                            std::unique_ptr<juce::AudioPluginInstance> inst,
                                            const juce::PluginDescription& desc,
                                            juce::CriticalSection& audioLock)
    {
        if (slotIdx < 0 || slotIdx >= kMaxPrintInserts) return;
        if (inst != nullptr)
        {
            inst->setNonRealtime(false); // Force lowest-latency live VST3 processing path
            inst->enableAllBuses();
            inst->prepareToPlay(currentSampleRate, currentBlockSize);
        }

        auto& slot = printSlots[static_cast<size_t>(slotIdx)];
        slot.editorWindow = nullptr;
        {
            const juce::ScopedLock sl(audioLock);
            slot.instance    = std::move(inst);
            slot.description = desc;
            slot.bypassed.store(false, std::memory_order_relaxed);
        }
        recalculateLatency();
    }

    void ChannelStripEngine::removePrintPlugin(int slotIdx, juce::CriticalSection& audioLock)
    {
        if (slotIdx < 0 || slotIdx >= kMaxPrintInserts) return;
        auto& slot = printSlots[static_cast<size_t>(slotIdx)];
        slot.editorWindow = nullptr;
        {
            const juce::ScopedLock sl(audioLock);
            slot.instance = nullptr;
            slot.description = {};
            slot.bypassed.store(false, std::memory_order_relaxed);
        }
        recalculateLatency();
    }

    void ChannelStripEngine::setPrintBypassed(int slotIdx, bool shouldBypass)
    {
        if (slotIdx < 0 || slotIdx >= kMaxPrintInserts) return;
        printSlots[static_cast<size_t>(slotIdx)].bypassed.store(shouldBypass, std::memory_order_relaxed);
        recalculateLatency();
    }

    void ChannelStripEngine::setMonitorPlugin(int slotIdx,
                                              std::unique_ptr<juce::AudioPluginInstance> inst,
                                              const juce::PluginDescription& desc,
                                              juce::CriticalSection& audioLock)
    {
        if (slotIdx < 0 || slotIdx >= kMaxMonitorInserts) return;
        if (inst != nullptr)
        {
            inst->enableAllBuses();
            inst->prepareToPlay(currentSampleRate, currentBlockSize);
        }

        auto& slot = monitorSlots[static_cast<size_t>(slotIdx)];
        slot.editorWindow = nullptr;
        {
            const juce::ScopedLock sl(audioLock);
            slot.instance    = std::move(inst);
            slot.description = desc;
            slot.bypassed.store(false, std::memory_order_relaxed);
        }
    }

    void ChannelStripEngine::removeMonitorPlugin(int slotIdx, juce::CriticalSection& audioLock)
    {
        if (slotIdx < 0 || slotIdx >= kMaxMonitorInserts) return;
        auto& slot = monitorSlots[static_cast<size_t>(slotIdx)];
        slot.editorWindow = nullptr;
        {
            const juce::ScopedLock sl(audioLock);
            slot.instance = nullptr;
            slot.description = {};
            slot.bypassed.store(false, std::memory_order_relaxed);
        }
    }

    void ChannelStripEngine::setMonitorBypassed(int slotIdx, bool shouldBypass)
    {
        if (slotIdx < 0 || slotIdx >= kMaxMonitorInserts) return;
        monitorSlots[static_cast<size_t>(slotIdx)].bypassed.store(shouldBypass, std::memory_order_relaxed);
    }

    void ChannelStripEngine::openPluginEditor(PluginSlot& slot)
    {
        if (slot.instance == nullptr) return;
        if (slot.editorWindow != nullptr)
        {
            slot.editorWindow->toFront(true);
            return;
        }
        if (auto* ed = slot.instance->createEditorIfNeeded())
        {
            slot.editorWindow = std::make_unique<PluginEditorWindow>(
                "Skelly Console — " + slot.description.name,
                ed,
                [&slot]() { slot.editorWindow = nullptr; });
        }
    }

    void ChannelStripEngine::closeAllEditors()
    {
        for (auto& s : printSlots)   s.editorWindow = nullptr;
        for (auto& s : monitorSlots) s.editorWindow = nullptr;
    }

    void ChannelStripEngine::recalculateLatency() noexcept
    {
        int total = 0;
        for (const auto& s : printSlots)
            if (s.instance != nullptr && !s.bypassed.load(std::memory_order_relaxed))
                total += s.instance->getLatencySamples();
        printLatencySamples.store(total, std::memory_order_relaxed);
    }

    double ChannelStripEngine::getTotalPrintLatencyMs() const noexcept
    {
        const int samples = printLatencySamples.load(std::memory_order_relaxed);
        return (currentSampleRate > 0.0) ? (1000.0 * static_cast<double>(samples) / currentSampleRate) : 0.0;
    }

    int ChannelStripEngine::getLoadedPrintCount() const noexcept
    {
        int c = 0;
        for (const auto& s : printSlots) if (s.isLoaded()) ++c;
        return c;
    }

    int ChannelStripEngine::getLoadedMonitorCount() const noexcept
    {
        int c = 0;
        for (const auto& s : monitorSlots) if (s.isLoaded()) ++c;
        return c;
    }

    std::unique_ptr<juce::XmlElement> ChannelStripEngine::saveToXml() const
    {
        auto xml = std::make_unique<juce::XmlElement>("Channel");
        xml->setAttribute("index", channelIndex);
        xml->setAttribute("name", channelName);
        xml->setAttribute("inputGainDb", static_cast<double>(getInputGainDb()));
        xml->setAttribute("faderDb", static_cast<double>(getFaderDb()));
        xml->setAttribute("pan", static_cast<double>(getPan()));
        xml->setAttribute("hpf", isHpfEnabled());
        xml->setAttribute("phase", isPhaseInverted());
        xml->setAttribute("printWet", isPrintWet());
        xml->setAttribute("muted", isMute());
        xml->setAttribute("stereoLinked", isStereoLinked());
        xml->setAttribute("monitor", isMonitorEnabled());

        if (auto* prints = xml->createNewChildElement("PrintInserts"); prints != nullptr)
        {
            for (int i = 0; i < kMaxPrintInserts; ++i)
            {
                const auto& slot = printSlots[static_cast<size_t>(i)];
                if (slot.isLoaded())
                {
                    auto* el = prints->createNewChildElement("Slot");
                    el->setAttribute("index", i);
                    el->setAttribute("bypassed", slot.bypassed.load());
                    if (auto descXml = slot.description.createXml())
                        el->addChildElement(descXml.release());

                    juce::MemoryBlock state;
                    slot.instance->getStateInformation(state);
                    el->setAttribute("state", state.toBase64Encoding());
                }
            }
        }
        auto* mons = xml->createNewChildElement("MonitorInserts");
        for (int i = 0; i < kMaxMonitorInserts; ++i)
        {
            const auto& slot = monitorSlots[static_cast<size_t>(i)];
            if (slot.isLoaded())
            {
                auto* el = mons->createNewChildElement("Slot");
                el->setAttribute("index", i);
                el->setAttribute("bypassed", slot.bypassed.load());
                if (auto descXml = slot.description.createXml())
                    el->addChildElement(descXml.release());

                juce::MemoryBlock state;
                slot.instance->getStateInformation(state);
                el->setAttribute("state", state.toBase64Encoding());
            }
        }
        return xml;
    }
} // namespace skelly
