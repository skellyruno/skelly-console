#include "AudioEngine.h"
#include <cmath>

namespace skelly
{
    AudioEngine::AudioEngine()
    {
        for (int i = 0; i < kNumConsoleChannels; ++i)
            channels[static_cast<size_t>(i)] = std::make_unique<ChannelStripEngine>(i);

        monitorBus.setSize(2, 4096);
        simInputBuf.setSize(kNumConsoleChannels, 4096);
        simOutputBuf.setSize(2, 4096);
        printStagingBuf.setSize(kNumConsoleChannels, 4096);
    }

    AudioEngine::~AudioEngine()
    {
        shutdown();
    }

    void AudioEngine::initialise()
    {
        formatManager.addDefaultFormats(); // Registers VST3PluginFormat

        if (auto cacheFile = getPluginCacheFile(); cacheFile.existsAsFile())
        {
            if (auto xml = juce::XmlDocument::parse(cacheFile))
                knownPlugins.recreateFromXml(*xml);
        }

        // Startup and session restore do not open any audio device or start any tone.
        for (auto& ch : channels) ch->prepareToPlay(getSampleRate(), getBufferSize());
        undoStack.clear();
        redoStack.clear();
        pushUndoSnapshot();
    }

    std::vector<AudioEngine::AudioDeviceEntry> AudioEngine::getAvailableAudioDevices()
    {
        std::vector<AudioDeviceEntry> result;
        const auto& types = deviceManager.getAvailableDeviceTypes();
        auto* current = deviceManager.getCurrentAudioDevice();
        const auto currentType = current != nullptr ? current->getTypeName() : juce::String();
        const auto currentSetup = deviceManager.getAudioDeviceSetup();

        for (auto* type : types)
        {
            if (type == nullptr) continue;
            type->scanForDevices();
            const auto tName = type->getTypeName();

            for (const auto& name : type->getDeviceNames(true))
                result.push_back({ tName, name, true, isAudioRunning() && !isSimulatedMode()
                                                          && tName == currentType && name == currentSetup.inputDeviceName });

            for (const auto& name : type->getDeviceNames(false))
                result.push_back({ tName, name, false, isAudioRunning() && !isSimulatedMode()
                                                           && tName == currentType && name == currentSetup.outputDeviceName });
        }
        return result;
    }

    bool AudioEngine::selectAudioDevice(const juce::String& typeName, const juce::String& deviceName, bool isInput)
    {
        lastAudioError.clear();
        const bool wasSim = simulatedMode.load(std::memory_order_relaxed);
        const bool wasRunning = isAudioRunning();

        if (wasSim)
        {
            stopTimer();
            simulatedMode.store(false, std::memory_order_release);
        }

        if (deviceManager.getCurrentAudioDeviceType() != typeName)
            deviceManager.setCurrentAudioDeviceType(typeName, true);

        juce::AudioDeviceManager::AudioDeviceSetup setup = deviceManager.getAudioDeviceSetup();
        if (isInput)
        {
            setup.inputDeviceName = deviceName;
            setup.useDefaultInputChannels = true;
            if (setup.outputDeviceName.isEmpty())
            {
                if (auto* t = deviceManager.getCurrentDeviceTypeObject())
                {
                    const auto outs = t->getDeviceNames(false);
                    const int defOut = t->getDefaultDeviceIndex(false);
                    if (defOut >= 0 && defOut < outs.size())
                        setup.outputDeviceName = outs[defOut];
                }
                setup.useDefaultOutputChannels = true;
            }
        }
        else
        {
            setup.outputDeviceName = deviceName;
            setup.useDefaultOutputChannels = true;
            if (setup.inputDeviceName.isEmpty())
            {
                if (auto* t = deviceManager.getCurrentDeviceTypeObject())
                {
                    const auto ins = t->getDeviceNames(true);
                    const int defIn = t->getDefaultDeviceIndex(true);
                    if (defIn >= 0 && defIn < ins.size())
                        setup.inputDeviceName = ins[defIn];
                }
                setup.useDefaultInputChannels = true;
            }
        }

        // Open device (keeps 8 max inputs / 2 outputs if supported by hardware)
        if (!wasRunning || wasSim)
            sharedBridge.openOrCreate(true);

        const auto err = deviceManager.setAudioDeviceSetup(setup, true);
        if (err.isNotEmpty())
        {
            lastAudioError = err;
            stopAudio();
            return false;
        }

        if (deviceManager.getCurrentAudioDevice() == nullptr)
        {
            // Fallback initialise if device manager had never opened a device yet
            const auto initErr = deviceManager.initialise(kNumConsoleChannels, 2, nullptr, true, {}, &setup);
            if (initErr.isNotEmpty())
            {
                lastAudioError = initErr;
                stopAudio();
                return false;
            }
        }

        deviceManager.removeAudioCallback(this);
        deviceManager.addAudioCallback(this);
        audioRunning.store(true, std::memory_order_release);
        return true;
    }

    void AudioEngine::stopAudio()
    {
        audioRunning.store(false, std::memory_order_release);
        stopTimer();
        deviceManager.removeAudioCallback(this);
        deviceManager.closeAudioDevice();
        sharedBridge.close();
        simulatedMode.store(false, std::memory_order_release);
    }

    void AudioEngine::shutdown()
    {
        stopAudio();

        for (auto& ch : channels)
            ch->closeAllEditors();
        for (auto& g : globalMonitorSlots)
            g.editorWindow = nullptr;

        sharedBridge.close();
    }

    void AudioEngine::setSimulatedMode(bool enabled)
    {
        stopAudio();
        lastAudioError.clear();
        sharedBridge.openOrCreate(true);
        if (enabled)
        {
            simulatedMode.store(true, std::memory_order_release);

            const double sr = 48000.0;
            const int bs = 128;
            currentSampleRate.store(sr);
            currentBufferSize.store(bs);

            {
                const juce::ScopedLock sl(audioLock);
                smoothMasterGain.reset(sr, 0.003);
                for (auto& ch : channels) ch->prepareToPlay(sr, bs);
                for (auto& g : globalMonitorSlots)
                    if (g.instance != nullptr) g.instance->prepareToPlay(sr, bs);
            }

            if (auto* blk = sharedBridge.get())
            {
                blk->sampleRate.store(static_cast<uint32_t>(sr), std::memory_order_release);
                blk->bufferFrames.store(static_cast<uint32_t>(bs), std::memory_order_release);
            }

            // 128 samples @ 48 kHz ~= 2.67 ms -> run high-res timer at 3 ms for realistic sim metering
            audioRunning.store(true, std::memory_order_release);
            startTimer(3);
        }
        else
        {
            stopTimer();
            simulatedMode.store(false, std::memory_order_release);
            auto err = deviceManager.initialiseWithDefaultDevices(kNumConsoleChannels, 2);
            if (err.isNotEmpty())
            {
                lastAudioError = err;
                stopAudio();
                return;
            }
            audioRunning.store(true, std::memory_order_release);
            deviceManager.addAudioCallback(this);
        }
    }

    void AudioEngine::audioDeviceAboutToStart(juce::AudioIODevice* device)
    {
        const double sr = device != nullptr ? device->getCurrentSampleRate() : 48000.0;
        const int    bs = device != nullptr ? device->getCurrentBufferSizeSamples() : 128;

        currentSampleRate.store(sr);
        currentBufferSize.store(bs);

        const juce::ScopedLock sl(audioLock);
        smoothMasterGain.reset(sr, 0.003); // 3ms instant clickless Master Level / Mute / Dim ramp
        for (auto& ch : channels) ch->prepareToPlay(sr, bs);
        for (auto& g : globalMonitorSlots)
            if (g.instance != nullptr) g.instance->prepareToPlay(sr, bs);

        if (auto* blk = sharedBridge.get())
        {
            blk->sampleRate.store(static_cast<uint32_t>(sr), std::memory_order_release);
            blk->bufferFrames.store(static_cast<uint32_t>(bs), std::memory_order_release);
        }
    }

    void AudioEngine::audioDeviceStopped()
    {
        const juce::ScopedLock sl(audioLock);
        for (auto& ch : channels) ch->releaseResources();
        for (auto& g : globalMonitorSlots)
            if (g.instance != nullptr) g.instance->releaseResources();
    }

    void AudioEngine::audioDeviceIOCallbackWithContext(const float* const* inputChannelData,
                                                       int numInputChannels,
                                                       float* const* outputChannelData,
                                                       int numOutputChannels,
                                                       int numSamples,
                                                       const juce::AudioIODeviceCallbackContext&)
    {
        processBlockInternal(inputChannelData, numInputChannels,
                             outputChannelData, numOutputChannels, numSamples);
    }

    void AudioEngine::hiResTimerCallback()
    {
        if (!simulatedMode.load(std::memory_order_relaxed))
            return;

        const int bs = currentBufferSize.load(std::memory_order_relaxed);
        const double sr = currentSampleRate.load(std::memory_order_relaxed);

        // Generate subtle, realistic multi-channel demo signals for metering & VST3 testing
        simInputBuf.clear();
        const double inc = juce::MathConstants<double>::twoPi * 220.0 / sr;
        for (int i = 0; i < bs; ++i)
        {
            const float env = 0.5f + 0.5f * std::sin(static_cast<float>(simPhase * 0.015));
            const float vocal = 0.22f * env * std::sin(static_cast<float>(simPhase));
            const float bass  = 0.14f * std::sin(static_cast<float>(simPhase * 0.5));
            const float kick  = (std::fmod(simPhase, 400.0) < 18.0) ? 0.35f * std::sin(static_cast<float>(simPhase * 0.35)) : 0.0f;

            simInputBuf.setSample(0, i, vocal);
            simInputBuf.setSample(1, i, bass);
            simInputBuf.setSample(2, i, kick);
            simInputBuf.setSample(3, i, (vocal + kick) * 0.18f);
            simPhase += inc;
            if (simPhase > juce::MathConstants<double>::twoPi * 400.0)
                simPhase = std::fmod(simPhase, juce::MathConstants<double>::twoPi * 400.0);
        }

        const float* inPtrs[kNumConsoleChannels];
        for (int c = 0; c < kNumConsoleChannels; ++c)
            inPtrs[c] = simInputBuf.getReadPointer(c);

        float* outPtrs[2] = { simOutputBuf.getWritePointer(0), simOutputBuf.getWritePointer(1) };
        processBlockInternal(inPtrs, kNumConsoleChannels, outPtrs, 2, bs);
    }

    void AudioEngine::processBlockInternal(const float* const* inputs, int numInputs,
                                           float* const* outputs, int numOutputs,
                                           int numSamples)
    {
        juce::ScopedNoDenormals noDenormals; // Hardware FTZ/DAZ: prevents VST3 denormal CPU spikes
        const double t0 = juce::Time::getMillisecondCounterHiRes();

        const juce::ScopedTryLock sl(audioLock);
        if (!sl.isLocked())
        {
            for (int ch = 0; ch < numOutputs; ++ch)
                if (outputs[ch] != nullptr)
                    std::memset(outputs[ch], 0, static_cast<size_t>(numSamples) * sizeof(float));
            return;
        }

        const int safeSamples = juce::jmin(numSamples, static_cast<int>(bridge::kMaxBufferFrames));
        monitorBus.clear(0, safeSamples);

        bool anySolo = false;
        for (const auto& ch : channels)
            if (ch->isSolo()) { anySolo = true; break; }

        float* monL = monitorBus.getWritePointer(0);
        float* monR = monitorBus.getWritePointer(1);

        // 1. Process ONLY active input channels (0.00% DSP overhead for unused strips)
        const int activeCount = activeChannelCount.load(std::memory_order_acquire);
        for (int c = 0; c < activeCount; ++c)
        {
            const float* hwIn = (c < numInputs && inputs != nullptr) ? inputs[c] : nullptr;
            float* printDst   = printStagingBuf.getWritePointer(c);
            channels[static_cast<size_t>(c)]->processChannel(hwIn, printDst, monL, monR, safeSamples, anySolo);
        }
        for (int c = activeCount; c < kNumConsoleChannels; ++c)
            std::memset(printStagingBuf.getWritePointer(c), 0, static_cast<size_t>(safeSamples) * sizeof(float));

        // 2. Exchange buffers with Virtual ASIO Driver (SkellyASIO64.dll) over lock-free Shared Memory
        if (auto* blk = sharedBridge.get())
        {
            sharedBridge.updateHostHeartbeat();
            const uint32_t nextSlot = (blk->activeBufferIndex.load(std::memory_order_relaxed) + 1u) & 1u;

            for (int c = 0; c < kNumConsoleChannels; ++c)
                std::memcpy(blk->hostToDaw[nextSlot][c],
                            printStagingBuf.getReadPointer(c),
                            static_cast<size_t>(safeSamples) * sizeof(float));

            blk->bufferFrames.store(static_cast<uint32_t>(safeSamples), std::memory_order_relaxed);
            blk->activeBufferIndex.store(nextSlot, std::memory_order_release);
            blk->frameCounter.fetch_add(1u, std::memory_order_relaxed);
            sharedBridge.signalHostReady();

            // Mix DAW stereo playback return (ch 0/1) into Monitor Bus if connected
            if (blk->dawConnected.load(std::memory_order_acquire) != 0u)
            {
                const uint32_t prevSlot = nextSlot ^ 1u;
                const float* dawL = blk->dawToHost[prevSlot][0];
                const float* dawR = blk->dawToHost[prevSlot][1];
                for (int i = 0; i < safeSamples; ++i)
                {
                    monL[i] += dawL[i];
                    monR[i] += dawR[i];
                }
            }
        }

        // 3. Global Monitor FX (Heard, Never Recorded — e.g. Room / Headphone Correction)
        if (!globalFxBypassed.load(std::memory_order_relaxed))
        {
            juce::AudioBuffer<float> globalView(monitorBus.getArrayOfWritePointers(), 2, safeSamples);
            for (auto& slot : globalMonitorSlots)
            {
                if (slot.instance != nullptr && !slot.bypassed.load(std::memory_order_relaxed))
                {
                    emptyMidi.clear();
                    slot.instance->processBlock(globalView, emptyMidi);
                }
            }
        }

        // 4. Master Monitor Controller: 3ms clickless Level / MONO / DIM / TALK / MUTE + RMS
        const float outDb  = outputLevelDb.load(std::memory_order_relaxed);
        float targetGain = (outDb <= -59.5f || muteEnabled.load(std::memory_order_relaxed))
                            ? 0.0f
                            : juce::Decibels::decibelsToGain(outDb);
        if (dimEnabled.load(std::memory_order_relaxed) || talkbackEnabled.load(std::memory_order_relaxed))
            targetGain *= 0.1f; // -20 dB dim / talkback duck
        smoothMasterGain.setTargetValue(targetGain);

        const bool isMonoSum = monoEnabled.load(std::memory_order_relaxed);
        float pkL = 0.0f, pkR = 0.0f, sqL = 0.0f, sqR = 0.0f;

        for (int i = 0; i < safeSamples; ++i)
        {
            const float mg = smoothMasterGain.getNextValue();
            float l = monL[i] * mg;
            float r = monR[i] * mg;
            if (isMonoSum)
            {
                const float m = 0.5f * (l + r);
                l = r = m;
            }
            pkL = juce::jmax(pkL, std::abs(l));
            pkR = juce::jmax(pkR, std::abs(r));
            sqL += l * l;
            sqR += r * r;

            if (outputs != nullptr && numOutputs >= 2)
            {
                if (outputs[0]) outputs[0][i] = l;
                if (outputs[1]) outputs[1][i] = r;
            }
        }

        const float invN = 1.0f / static_cast<float>(juce::jmax(1, safeSamples));
        outputPeakL.store(pkL, std::memory_order_relaxed);
        outputPeakR.store(pkR, std::memory_order_relaxed);
        outputRmsL.store(std::sqrt(sqL * invN), std::memory_order_relaxed);
        outputRmsR.store(std::sqrt(sqR * invN), std::memory_order_relaxed);

        // Compute smoothed DSP load %
        const double elapsedMs = juce::Time::getMillisecondCounterHiRes() - t0;
        const double budgetMs  = (1000.0 * static_cast<double>(safeSamples)) / juce::jmax(1.0, currentSampleRate.load());
        const float instantPct = static_cast<float>(juce::jlimit(0.0, 100.0, (elapsedMs / budgetMs) * 100.0));
        const float prevPct    = dspLoadPercent.load(std::memory_order_relaxed);
        dspLoadPercent.store(prevPct * 0.85f + instantPct * 0.15f, std::memory_order_relaxed);
    }

    juce::String AudioEngine::getActiveDeviceSummary() const
    {
        if (!isAudioRunning())
            return "INPUT OFF  /  NO DEVICE OPEN";
        const int srKhz = static_cast<int>(currentSampleRate.load() / 1000.0);
        const int bs    = currentBufferSize.load();
        if (simulatedMode.load())
            return "Simulated interface (8 in, 8 out)  |  " + juce::String(srKhz) + " kHz / " + juce::String(bs);

        if (auto* dev = deviceManager.getCurrentAudioDevice())
            return dev->getName() + "  |  " + juce::String(srKhz) + " kHz / " + juce::String(bs);

        return "No audio device selected";
    }

    bool AudioEngine::isDawConnected() const noexcept
    {
        if (auto* blk = sharedBridge.get())
            return blk->dawConnected.load(std::memory_order_acquire) != 0u;
        return false;
    }

    double AudioEngine::getGlobalMonitorLatencyMs() const noexcept
    {
        if (globalFxBypassed.load(std::memory_order_relaxed))
            return 0.0;
        int samples = 0;
        for (const auto& s : globalMonitorSlots)
            if (s.instance != nullptr && !s.bypassed.load(std::memory_order_relaxed))
                samples += s.instance->getLatencySamples();
        return (currentSampleRate.load() > 0.0) ? (1000.0 * static_cast<double>(samples) / currentSampleRate.load()) : 0.0;
    }

    void AudioEngine::scanVst3Plugins(std::function<void(int)> onFinished)
    {
        bool expected = false;
        if (!scanningPlugins.compare_exchange_strong(expected, true))
            return;

        const auto seedTypes = knownPlugins.getTypes();
        const int previousCount = seedTypes.size();
        const auto cacheFile = getPluginCacheFile();
        const auto deadFile = cacheFile.getSiblingFile("dead_plugins.txt");
        juce::Thread::launch([this, cb = std::move(onFinished), seedTypes, previousCount, cacheFile, deadFile]()
        {
            juce::KnownPluginList discovered;
            for (const auto& t : seedTypes)
                discovered.addType(t);

            bool changed = false;
            for (int i = 0; i < formatManager.getNumFormats(); ++i)
            {
                auto* fmt = formatManager.getFormat(i);
                if (fmt == nullptr) continue;

                // Skip non-existent search directories up front so scans finish much faster.
                juce::FileSearchPath rawPaths = fmt->getDefaultLocationsToSearch();
                juce::FileSearchPath existingPaths;
                for (int p = 0; p < rawPaths.getNumPaths(); ++p)
                {
                    const auto dir = rawPaths[p];
                    if (dir.isDirectory())
                        existingPaths.addIfNotAlreadyThere(dir);
                }
                if (existingPaths.getNumPaths() == 0)
                    continue;

                const int before = discovered.getNumTypes();
                juce::PluginDirectoryScanner scanner(discovered, *fmt, existingPaths, true, deadFile);
                juce::String name;
                // dontRescanIfAlreadyInList=true skips cached, unchanged plugins immediately.
                while (scanner.scanNextFile(true, name)) {}
                if (discovered.getNumTypes() != before)
                    changed = true;
            }

            if (changed || !cacheFile.existsAsFile())
            {
                if (auto xml = discovered.createXml())
                    xml->writeTo(cacheFile);
            }

            const auto foundTypes = discovered.getTypes();
            const int count = foundTypes.size();
            juce::MessageManager::callAsync([this, cb, count, previousCount, foundTypes]()
            {
                if (count != previousCount)
                {
                    knownPlugins.clear();
                    for (const auto& t : foundTypes)
                        knownPlugins.addType(t);
                }
                scanningPlugins.store(false, std::memory_order_release);
                if (cb)
                    cb(count);
            });
        });
    }

    void AudioEngine::loadPrintPlugin(int channelIdx, int slotIdx, const juce::PluginDescription& desc)
    {
        juce::String err;
        auto inst = formatManager.createPluginInstance(desc, currentSampleRate.load(), currentBufferSize.load(), err);
        if (inst != nullptr)
        {
            channels[static_cast<size_t>(channelIdx)]->setPrintPlugin(slotIdx, std::move(inst), desc, audioLock);
            pushUndoSnapshot();
        }
    }

    void AudioEngine::removePrintPlugin(int channelIdx, int slotIdx)
    {
        channels[static_cast<size_t>(channelIdx)]->removePrintPlugin(slotIdx, audioLock);
        pushUndoSnapshot();
    }

    void AudioEngine::loadMonitorPlugin(int channelIdx, int slotIdx, const juce::PluginDescription& desc)
    {
        juce::String err;
        auto inst = formatManager.createPluginInstance(desc, currentSampleRate.load(), currentBufferSize.load(), err);
        if (inst != nullptr)
        {
            channels[static_cast<size_t>(channelIdx)]->setMonitorPlugin(slotIdx, std::move(inst), desc, audioLock);
            pushUndoSnapshot();
        }
    }

    void AudioEngine::removeMonitorPlugin(int channelIdx, int slotIdx)
    {
        channels[static_cast<size_t>(channelIdx)]->removeMonitorPlugin(slotIdx, audioLock);
        pushUndoSnapshot();
    }

    void AudioEngine::loadGlobalMonitorPlugin(int slotIdx, const juce::PluginDescription& desc)
    {
        if (slotIdx < 0 || slotIdx >= kMaxGlobalMonitorFx) return;
        juce::String err;
        auto inst = formatManager.createPluginInstance(desc, currentSampleRate.load(), currentBufferSize.load(), err);
        if (inst == nullptr) return;

        inst->enableAllBuses();
        inst->prepareToPlay(currentSampleRate.load(), currentBufferSize.load());
        auto& slot = globalMonitorSlots[static_cast<size_t>(slotIdx)];
        slot.editorWindow = nullptr;
        {
            const juce::ScopedLock sl(audioLock);
            slot.instance    = std::move(inst);
            slot.description = desc;
            slot.bypassed.store(false, std::memory_order_relaxed);
        }
        pushUndoSnapshot();
    }

    void AudioEngine::removeGlobalMonitorPlugin(int slotIdx)
    {
        if (slotIdx < 0 || slotIdx >= kMaxGlobalMonitorFx) return;
        auto& slot = globalMonitorSlots[static_cast<size_t>(slotIdx)];
        slot.editorWindow = nullptr;
        {
            const juce::ScopedLock sl(audioLock);
            slot.instance = nullptr;
            slot.description = {};
        }
        pushUndoSnapshot();
    }

    void AudioEngine::openGlobalPluginEditor(int slotIdx)
    {
        if (slotIdx < 0 || slotIdx >= kMaxGlobalMonitorFx) return;
        channels[0]->openPluginEditor(globalMonitorSlots[static_cast<size_t>(slotIdx)]);
    }

    juce::File AudioEngine::getPluginCacheFile() const
    {
        auto dir = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                       .getChildFile("SkellyConsole");
        dir.createDirectory();
        return dir.getChildFile("vst3_cache.xml");
    }

    bool AudioEngine::saveSessionToFile(const juce::File& file) const
    {
        auto xml = juce::XmlDocument::parse(serializeStateXml(true));
        return xml != nullptr && xml->writeTo(file);
    }

    bool AudioEngine::loadSessionFromFile(const juce::File& file)
    {
        auto root = juce::XmlDocument::parse(file);
        if (root == nullptr || !root->hasTagName("SkellyConsoleSession"))
            return false;

        suppressUndoPush = true;
        applyStateXml(*root, true);
        suppressUndoPush = false;
        undoStack.clear();
        redoStack.clear();
        pushUndoSnapshot();
        return true;
    }

    juce::String AudioEngine::serializeStateXml(bool includePlugins) const
    {
        auto root = std::make_unique<juce::XmlElement>("SkellyConsoleSession");
        root->setAttribute("version", SKELLY_VERSION_STRING);
        root->setAttribute("activeChannelCount", getActiveChannelCount());
        root->setAttribute("outputLevelDb", static_cast<double>(getOutputLevelDb()));
        root->setAttribute("mono", isMono());
        root->setAttribute("dim", isDim());
        root->setAttribute("mute", isMute());
        root->setAttribute("globalFxBypassed", isGlobalFxBypassed());

        if (includePlugins)
        {
            auto* globals = root->createNewChildElement("GlobalMonitorInserts");
            for (int i = 0; i < kMaxGlobalMonitorFx; ++i)
            {
                const auto& slot = globalMonitorSlots[static_cast<size_t>(i)];
                if (slot.isLoaded())
                {
                    auto* el = globals->createNewChildElement("Slot");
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

        for (const auto& ch : channels)
        {
            auto chXml = ch->saveToXml();
            if (!includePlugins)
            {
                if (auto* p = chXml->getChildByName("PrintInserts")) chXml->removeChildElement(p, true);
                if (auto* m = chXml->getChildByName("MonitorInserts")) chXml->removeChildElement(m, true);
            }
            root->addChildElement(chXml.release());
        }

        return root->toString();
    }

    void AudioEngine::applyStateXml(const juce::XmlElement& root, bool restorePlugins)
    {
        if (root.hasAttribute("activeChannelCount"))
            setActiveChannelCount(root.getIntAttribute("activeChannelCount", 2));
        setOutputLevelDb(static_cast<float>(root.getDoubleAttribute("outputLevelDb", 0.0)));
        setMono(root.getBoolAttribute("mono", false));
        setDim(root.getBoolAttribute("dim", false));
        setMute(root.getBoolAttribute("mute", false));
        setGlobalFxBypassed(root.getBoolAttribute("globalFxBypassed", false));

        if (restorePlugins)
        {
            for (int i = 0; i < kMaxGlobalMonitorFx; ++i)
                removeGlobalMonitorPlugin(i);
            if (auto* globals = root.getChildByName("GlobalMonitorInserts"))
            {
                for (auto* slotEl : globals->getChildWithTagNameIterator("Slot"))
                {
                    const int sIdx = slotEl->getIntAttribute("index", -1);
                    if (sIdx < 0 || sIdx >= kMaxGlobalMonitorFx) continue;
                    if (auto* descEl = slotEl->getChildByName("PLUGIN"))
                    {
                        juce::PluginDescription desc;
                        if (desc.loadFromXml(*descEl))
                        {
                            loadGlobalMonitorPlugin(sIdx, desc);
                            auto& slot = globalMonitorSlots[static_cast<size_t>(sIdx)];
                            slot.bypassed.store(slotEl->getBoolAttribute("bypassed", false), std::memory_order_relaxed);
                            const auto b64 = slotEl->getStringAttribute("state");
                            juce::MemoryBlock mb;
                            if (b64.isNotEmpty() && mb.fromBase64Encoding(b64) && slot.instance != nullptr)
                                slot.instance->setStateInformation(mb.getData(), static_cast<int>(mb.getSize()));
                        }
                    }
                }
            }
        }

        for (auto* chEl : root.getChildWithTagNameIterator("Channel"))
        {
            const int idx = chEl->getIntAttribute("index", -1);
            if (idx < 0 || idx >= kNumConsoleChannels) continue;
            auto& ch = *channels[static_cast<size_t>(idx)];
            ch.setName(chEl->getStringAttribute("name", ch.getName()));
            ch.setInputGainDb(static_cast<float>(chEl->getDoubleAttribute("inputGainDb", 0.0)));
            ch.setFaderDb(static_cast<float>(chEl->getDoubleAttribute("faderDb", 0.0)));
            ch.setPan(static_cast<float>(chEl->getDoubleAttribute("pan", 0.0)));
            ch.setHpfEnabled(chEl->getBoolAttribute("hpf", false));
            ch.setPhaseInverted(chEl->getBoolAttribute("phase", false));
            ch.setPrintWet(chEl->getBoolAttribute("printWet", true));
            ch.setMute(chEl->getBoolAttribute("muted", false));
            ch.setStereoLinked(chEl->getBoolAttribute("stereoLinked", false));
            ch.setMonitorEnabled(chEl->getBoolAttribute("monitor", true));

            if (!restorePlugins) continue;

            for (int i = 0; i < kMaxPrintInserts; ++i)
                ch.removePrintPlugin(i, audioLock);
            for (int i = 0; i < kMaxMonitorInserts; ++i)
                ch.removeMonitorPlugin(i, audioLock);

            if (auto* prints = chEl->getChildByName("PrintInserts"))
            {
                for (auto* slotEl : prints->getChildWithTagNameIterator("Slot"))
                {
                    const int sIdx = slotEl->getIntAttribute("index", -1);
                    if (sIdx < 0 || sIdx >= kMaxPrintInserts) continue;
                    if (auto* descEl = slotEl->getChildByName("PLUGIN"))
                    {
                        juce::PluginDescription desc;
                        if (desc.loadFromXml(*descEl))
                        {
                            loadPrintPlugin(idx, sIdx, desc);
                            ch.setPrintBypassed(sIdx, slotEl->getBoolAttribute("bypassed", false));
                            const auto b64 = slotEl->getStringAttribute("state");
                            juce::MemoryBlock mb;
                            if (b64.isNotEmpty() && mb.fromBase64Encoding(b64))
                                if (auto* inst = ch.getPrintSlot(sIdx).instance.get())
                                    inst->setStateInformation(mb.getData(), static_cast<int>(mb.getSize()));
                        }
                    }
                }
            }
            if (auto* mons = chEl->getChildByName("MonitorInserts"))
            {
                for (auto* slotEl : mons->getChildWithTagNameIterator("Slot"))
                {
                    const int sIdx = slotEl->getIntAttribute("index", -1);
                    if (sIdx < 0 || sIdx >= kMaxMonitorInserts) continue;
                    if (auto* descEl = slotEl->getChildByName("PLUGIN"))
                    {
                        juce::PluginDescription desc;
                        if (desc.loadFromXml(*descEl))
                        {
                            loadMonitorPlugin(idx, sIdx, desc);
                            ch.setMonitorBypassed(sIdx, slotEl->getBoolAttribute("bypassed", false));
                            const auto b64 = slotEl->getStringAttribute("state");
                            juce::MemoryBlock mb;
                            if (b64.isNotEmpty() && mb.fromBase64Encoding(b64))
                                if (auto* inst = ch.getMonitorSlot(sIdx).instance.get())
                                    inst->setStateInformation(mb.getData(), static_cast<int>(mb.getSize()));
                        }
                    }
                }
            }
        }
    }

    void AudioEngine::setChannelFaderLinked(int idx, float db) noexcept
    {
        if (idx < 0 || idx >= kNumConsoleChannels) return;
        channels[static_cast<size_t>(idx)]->setFaderDb(db);
        if (channels[static_cast<size_t>(idx)]->isStereoLinked() && idx + 1 < kNumConsoleChannels)
            channels[static_cast<size_t>(idx + 1)]->setFaderDb(db);
    }

    void AudioEngine::pushUndoSnapshot()
    {
        if (suppressUndoPush) return;
        const auto snap = serializeStateXml(false);
        if (!undoStack.empty() && undoStack.back() == snap)
            return;
        undoStack.push_back(snap);
        if (undoStack.size() > 48)
            undoStack.erase(undoStack.begin());
        redoStack.clear();
    }

    bool AudioEngine::undo()
    {
        if (undoStack.size() <= 1) return false;
        redoStack.push_back(undoStack.back());
        undoStack.pop_back();
        if (auto xml = juce::XmlDocument::parse(undoStack.back()))
        {
            suppressUndoPush = true;
            applyStateXml(*xml, false);
            suppressUndoPush = false;
            return true;
        }
        return false;
    }

    bool AudioEngine::redo()
    {
        if (redoStack.empty()) return false;
        auto snap = redoStack.back();
        redoStack.pop_back();
        undoStack.push_back(snap);
        if (auto xml = juce::XmlDocument::parse(snap))
        {
            suppressUndoPush = true;
            applyStateXml(*xml, false);
            suppressUndoPush = false;
            return true;
        }
        return false;
    }
} // namespace skelly
