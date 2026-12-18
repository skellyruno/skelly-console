#pragma once

#include <JuceHeader.h>
#include "../engine/AudioEngine.h"
#include "../engine/AutoUpdater.h"

namespace skelly
{
    class TopBarComponent final : public juce::Component
    {
    public:
        explicit TopBarComponent(AudioEngine& engineRef);

        void paint(juce::Graphics& g) override;
        void resized() override;
        void refreshTelemetry();

    private:
        void showFileMenu();
        void openAudioSettingsModal();

        AudioEngine& engine;

        juce::TextButton fileButton   { "FILE" };
        juce::TextButton undoButton   { "<" };
        juce::TextButton redoButton   { ">" };
        juce::TextButton devicePill   { "Simulated interface (8 in, 8 out)  |  48 kHz / 128" };
        juce::Label      dspLabel;
        juce::TextButton scanButton   { "SCAN VST3" };
        juce::TextButton audioButton  { "AUDIO" };

        std::unique_ptr<juce::FileChooser> fileChooser;
    };
} // namespace skelly
