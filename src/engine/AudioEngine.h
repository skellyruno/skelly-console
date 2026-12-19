#pragma once

#include <JuceHeader.h>
#include <array>
#include <atomic>
#include <memory>
#include <vector>

#include "ChannelStripEngine.h"
#include "SkellySharedMemory.h"

namespace skelly
{
    class AudioEngine final : public juce::AudioIODeviceCallback,
                              private juce::HighResolutionTimer
    {
    public:
        AudioEngine();
        ~AudioEngine() override;

        void initialise();
        void shutdown();

        // AudioIODeviceCallback
        void audioDeviceIOCallbackWithContext(const float* const* inputChannelData,
                                              int numInputChannels,
                                              float* const* outputChannelData,
                                              int numOutputChannels,
                                              int numSamples,
                                              const juce::AudioIODeviceCallbackContext& context) override;
        void audioDeviceAboutToStart(juce::AudioIODevice* device) override;
        void audioDeviceStopped() override;

        // Real device listing & selection (audio stays off until the user picks a device)
        struct AudioDeviceEntry
        {
            juce::String typeName;
            juce::String name;
            bool isInput = false;
            bool isActive = false;
        };
        std::vector<AudioDeviceEntry> getAvailableAudioDevices();
        bool selectAudioDevice(const juce::String& typeName, const juce::String& deviceName, bool isInput);

        // Internal fixture hook (not exposed in UI menus)
        void setSimulatedMode(bool enabled);
        void stopAudio();
        bool isAudioRunning() const noexcept { return audioRunning.load(std::memory_order_acquire); }
        juce::String getLastAudioError() const { return lastAudioError; }
        bool isSimulatedMode() const noexcept { return simulatedMode.load(std::memory_order_relaxed); }

        // Hardware / device info
        juce::AudioDeviceManager& getDeviceManager() { return deviceManager; }
        juce::String getActiveDeviceSummary() const;
        double getSampleRate() const noexcept { return currentSampleRate.load(std::memory_order_relaxed); }
        int    getBufferSize() const noexcept { return currentBufferSize.load(std::memory_order_relaxed); }

        // VST3 Hosting & Scanning
        void scanVst3Plugins(std::function<void(int)> onFinished = nullptr);
        bool isScanningPlugins() const noexcept { return scanningPlugins.load(std::memory_order_relaxed); }
        const juce::KnownPluginList& getKnownPlugins() const { return knownPlugins; }

        void loadPrintPlugin(int channelIdx, int slotIdx, const juce::PluginDescription& desc);
        void removePrintPlugin(int channelIdx, int slotIdx);
        void loadMonitorPlugin(int channelIdx, int slotIdx, const juce::PluginDescription& desc);
        void removeMonitorPlugin(int channelIdx, int slotIdx);
        void loadGlobalMonitorPlugin(int slotIdx, const juce::PluginDescription& desc);
        void removeGlobalMonitorPlugin(int slotIdx);
        void openGlobalPluginEditor(int slotIdx);

        // Channels & Global Monitor
        ChannelStripEngine& getChannel(int idx) { return *channels[static_cast<size_t>(idx)]; }
        int  getActiveChannelCount() const noexcept { return activeChannelCount.load(std::memory_order_relaxed); }
        void setActiveChannelCount(int count) noexcept { activeChannelCount.store(juce::jlimit(1, kNumConsoleChannels, count), std::memory_order_release); }
        PluginSlot& getGlobalMonitorSlot(int idx) { return globalMonitorSlots[static_cast<size_t>(idx)]; }

        void setGlobalFxBypassed(bool b) noexcept { globalFxBypassed.store(b, std::memory_order_relaxed); }
        bool isGlobalFxBypassed() const noexcept  { return globalFxBypassed.load(std::memory_order_relaxed); }

        void setOutputLevelDb(float db) noexcept  { outputLevelDb.store(juce::jlimit(-60.0f, 12.0f, db), std::memory_order_relaxed); }
        float getOutputLevelDb() const noexcept   { return outputLevelDb.load(std::memory_order_relaxed); }

        void setMono(bool on) noexcept            { monoEnabled.store(on, std::memory_order_relaxed); }
        bool isMono() const noexcept              { return monoEnabled.load(std::memory_order_relaxed); }

        void setDim(bool on) noexcept             { dimEnabled.store(on, std::memory_order_relaxed); }
        bool isDim() const noexcept               { return dimEnabled.load(std::memory_order_relaxed); }

        void setMute(bool on) noexcept            { muteEnabled.store(on, std::memory_order_relaxed); }
        bool isMute() const noexcept              { return muteEnabled.load(std::memory_order_relaxed); }

        void setTalkback(bool on) noexcept        { talkbackEnabled.store(on, std::memory_order_relaxed); }
        bool isTalkback() const noexcept          { return talkbackEnabled.load(std::memory_order_relaxed); }

        void setGlobalDryRec(bool dry) noexcept   { for (auto& ch : channels) ch->setGlobalDryRec(dry); }
        void setMonitorBlend(float b) noexcept    { monitorBlend.store(juce::jlimit(0.0f, 1.0f, b), std::memory_order_relaxed); }
        float getMonitorBlend() const noexcept    { return monitorBlend.load(std::memory_order_relaxed); }
        void clearAllClips() noexcept             { for (auto& ch : channels) ch->clearClip(); }
        float getOutputRmsL() const noexcept      { return outputRmsL.load(std::memory_order_relaxed); }
        float getOutputRmsR() const noexcept      { return outputRmsR.load(std::memory_order_relaxed); }
        void setChannelFaderLinked(int idx, float db) noexcept;

        float getOutputPeakL() const noexcept     { return outputPeakL.load(std::memory_order_relaxed); }
        float getOutputPeakR() const noexcept     { return outputPeakR.load(std::memory_order_relaxed); }
        float getDspLoadPercent() const noexcept  { return dspLoadPercent.load(std::memory_order_relaxed); }
        bool  isDawConnected() const noexcept;
        double getGlobalMonitorLatencyMs() const noexcept;

        // Session Save / Load & Undo/Redo
        bool saveSessionToFile(const juce::File& file) const;
        bool loadSessionFromFile(const juce::File& file);
        void pushUndoSnapshot();
        bool canUndo() const noexcept { return undoStack.size() > 1; }
        bool canRedo() const noexcept { return !redoStack.empty(); }
        bool undo();
        bool redo();

    private:
        void hiResTimerCallback() override;
        void processBlockInternal(const float* const* inputs, int numInputs,
                                  float* const* outputs, int numOutputs,
                                  int numSamples);
        juce::File getPluginCacheFile() const;

        juce::AudioDeviceManager deviceManager;
        juce::AudioPluginFormatManager formatManager;
        juce::KnownPluginList knownPlugins;
        juce::CriticalSection audioLock;

        std::array<std::unique_ptr<ChannelStripEngine>, kNumConsoleChannels> channels;
        std::array<PluginSlot, kMaxGlobalMonitorFx> globalMonitorSlots;

        bridge::SharedAudioBridge sharedBridge;

        std::atomic<int>    activeChannelCount { 2 }; // Starts clean: 1 Mic + 1 Line (0% CPU for inactive strips)
        std::atomic<bool>   simulatedMode     { false };
        std::atomic<bool>   audioRunning      { false };
        std::atomic<bool>   scanningPlugins   { false };
        bool suppressUndoPush = false;
        juce::String lastAudioError;
        std::atomic<double> currentSampleRate { 48000.0 };
        std::atomic<int>    currentBufferSize { 128 };
        std::atomic<float>  dspLoadPercent    { 0.0f };

        std::atomic<bool>  globalFxBypassed { false };
        std::atomic<float> outputLevelDb    { 0.0f };
        std::atomic<bool>  monoEnabled      { false };
        std::atomic<bool>  dimEnabled       { false };
        std::atomic<bool>  muteEnabled      { false };
        std::atomic<bool>  talkbackEnabled  { false };
        std::atomic<float> monitorBlend     { 0.5f };
        std::atomic<float> outputPeakL      { 0.0f };
        std::atomic<float> outputPeakR      { 0.0f };
        std::atomic<float> outputRmsL       { 0.0f };
        std::atomic<float> outputRmsR       { 0.0f };
        juce::SmoothedValue<float> smoothMasterGain { 1.0f };

        juce::AudioBuffer<float> monitorBus;
        juce::AudioBuffer<float> simInputBuf;
        juce::AudioBuffer<float> simOutputBuf;
        juce::AudioBuffer<float> printStagingBuf;
        juce::MidiBuffer emptyMidi;
        double simPhase = 0.0;

        std::vector<juce::String> undoStack;
        std::vector<juce::String> redoStack;
        juce::String serializeStateXml(bool includePlugins) const;
        void applyStateXml(const juce::XmlElement& xml, bool restorePlugins);
    };
} // namespace skelly
