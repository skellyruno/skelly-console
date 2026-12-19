#pragma once

#include <JuceHeader.h>
#include <array>
#include <atomic>
#include <memory>

namespace skelly
{
    static constexpr int kNumConsoleChannels = 8;
    static constexpr int kMaxPrintInserts    = 8;
    static constexpr int kMaxMonitorInserts  = 4;
    static constexpr int kMaxGlobalMonitorFx = 4;

    struct PluginSlot
    {
        std::unique_ptr<juce::AudioPluginInstance> instance;
        juce::PluginDescription description;
        std::atomic<bool> bypassed { false };
        std::unique_ptr<juce::DocumentWindow> editorWindow;

        bool isLoaded() const noexcept { return instance != nullptr; }
        juce::String getDisplayName() const
        {
            return isLoaded() ? description.name : juce::String();
        }
    };

    class ChannelStripEngine
    {
    public:
        explicit ChannelStripEngine(int index);
        ~ChannelStripEngine();

        void prepareToPlay(double sampleRate, int maxBlockSize);
        void releaseResources();

        // Real-time audio thread processing:
        // 1) Applies input gain + up to 8 Print VST3 inserts -> outputs processed print buffer.
        // 2) Taps post-print -> Monitor-only VST3 inserts -> channel fader -> accumulates into monitorBus.
        void processChannel(const float* hardwareIn,
                            float* printOut,
                            float* monitorBusL,
                            float* monitorBusR,
                            int numSamples,
                            bool anySoloActive);

        // Plugin management (message thread, synchronized via audioLock)
        void setPrintPlugin(int slotIdx, std::unique_ptr<juce::AudioPluginInstance> inst,
                            const juce::PluginDescription& desc, juce::CriticalSection& audioLock);
        void removePrintPlugin(int slotIdx, juce::CriticalSection& audioLock);
        void setPrintBypassed(int slotIdx, bool shouldBypass);

        void setMonitorPlugin(int slotIdx, std::unique_ptr<juce::AudioPluginInstance> inst,
                              const juce::PluginDescription& desc, juce::CriticalSection& audioLock);
        void removeMonitorPlugin(int slotIdx, juce::CriticalSection& audioLock);
        void setMonitorBypassed(int slotIdx, bool shouldBypass);

        void openPluginEditor(PluginSlot& slot);
        void closeAllEditors();

        // Parameters & telemetry
        int getIndex() const noexcept { return channelIndex; }
        juce::String getName() const  { return channelName; }
        void setName(const juce::String& n) { channelName = n; }

        void setInputGainDb(float db) noexcept  { inputGainDb.store(juce::jlimit(-24.0f, 24.0f, db), std::memory_order_relaxed); }
        float getInputGainDb() const noexcept   { return inputGainDb.load(std::memory_order_relaxed); }

        void setFaderDb(float db) noexcept      { faderDb.store(juce::jlimit(-60.0f, 12.0f, db), std::memory_order_relaxed); }
        float getFaderDb() const noexcept       { return faderDb.load(std::memory_order_relaxed); }

        void setMonitorEnabled(bool on) noexcept { monitorEnabled.store(on, std::memory_order_relaxed); }
        bool isMonitorEnabled() const noexcept   { return monitorEnabled.load(std::memory_order_relaxed); }

        void setSolo(bool on) noexcept           { soloed.store(on, std::memory_order_relaxed); }
        bool isSolo() const noexcept             { return soloed.load(std::memory_order_relaxed); }

        void setMute(bool on) noexcept           { muted.store(on, std::memory_order_relaxed); }
        bool isMute() const noexcept             { return muted.load(std::memory_order_relaxed); }

        void setHpfEnabled(bool on) noexcept     { hpfEnabled.store(on, std::memory_order_relaxed); }
        bool isHpfEnabled() const noexcept       { return hpfEnabled.load(std::memory_order_relaxed); }

        void setPhaseInverted(bool on) noexcept  { phaseInverted.store(on, std::memory_order_relaxed); }
        bool isPhaseInverted() const noexcept    { return phaseInverted.load(std::memory_order_relaxed); }

        void setPrintWet(bool wet) noexcept      { printWet.store(wet, std::memory_order_relaxed); }
        bool isPrintWet() const noexcept         { return printWet.load(std::memory_order_relaxed); }

        void setGlobalDryRec(bool dry) noexcept  { globalDryRec.store(dry, std::memory_order_relaxed); }
        void setPan(float p) noexcept            { panValue.store(juce::jlimit(-1.0f, 1.0f, p), std::memory_order_relaxed); }
        float getPan() const noexcept            { return panValue.load(std::memory_order_relaxed); }
        void setStereoLinked(bool l) noexcept    { stereoLinked.store(l, std::memory_order_relaxed); }
        bool isStereoLinked() const noexcept     { return stereoLinked.load(std::memory_order_relaxed); }

        float getInputPeakLinear() const noexcept   { return inputPeak.load(std::memory_order_relaxed); }
        float getFaderPeakLinear() const noexcept   { return faderPeak.load(std::memory_order_relaxed); }
        bool  hasClipped() const noexcept           { return clipped.load(std::memory_order_relaxed); }
        void  clearClip() noexcept                  { clipped.store(false, std::memory_order_relaxed); }
        int   getTotalPrintLatencySamples() const noexcept { return printLatencySamples.load(std::memory_order_relaxed); }
        double getTotalPrintLatencyMs() const noexcept;

        int getLoadedPrintCount() const noexcept;
        int getLoadedMonitorCount() const noexcept;

        PluginSlot& getPrintSlot(int i)   { return printSlots[static_cast<size_t>(i)]; }
        PluginSlot& getMonitorSlot(int i) { return monitorSlots[static_cast<size_t>(i)]; }

        std::unique_ptr<juce::XmlElement> saveToXml() const;

    private:
        void recalculateLatency() noexcept;

        int channelIndex = 0;
        juce::String channelName;

        double currentSampleRate = 48000.0;
        int    currentBlockSize  = 128;

        std::atomic<float> inputGainDb { 0.0f };
        std::atomic<float> faderDb     { 0.0f };
        std::atomic<bool>  monitorEnabled { true };
        std::atomic<bool>  soloed { false };
        std::atomic<bool>  muted { false };
        std::atomic<bool>  hpfEnabled { false };
        std::atomic<bool>  phaseInverted { false };
        std::atomic<bool>  printWet { true };
        std::atomic<bool>  globalDryRec { false };
        std::atomic<float> panValue { 0.0f };
        std::atomic<bool>  stereoLinked { false };

        // Clickless parameter smoothing (zero zipper noise)
        juce::SmoothedValue<float> smoothInGain { 1.0f };
        juce::SmoothedValue<float> smoothFader  { 1.0f };

        // Sample-rate-accurate 80 Hz 1-pole Butterworth HPF state
        float hpfCoeff = 0.9896f;
        float hpfPrevIn = 0.0f;
        float hpfPrevOut = 0.0f;

        std::atomic<float> inputPeak { 0.0f };
        std::atomic<float> faderPeak { 0.0f };
        std::atomic<bool>  clipped   { false };
        std::atomic<int>   printLatencySamples { 0 };

        std::array<PluginSlot, kMaxPrintInserts>   printSlots;
        std::array<PluginSlot, kMaxMonitorInserts> monitorSlots;

        juce::AudioBuffer<float> scratchPrintBuf;
        juce::AudioBuffer<float> scratchMonBuf;
        juce::MidiBuffer emptyMidi;
    };
} // namespace skelly
