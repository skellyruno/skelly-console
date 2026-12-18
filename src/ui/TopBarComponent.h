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
        void showAudioMenu();

        AudioEngine& engine;

        juce::TextButton fileButton   { "SESSION" };
        juce::TextButton undoButton   { "<" };
        juce::TextButton redoButton   { ">" };
        juce::TextButton devicePill   { "INPUT OFF  /  NO DEVICE OPEN" };
        juce::Label      dspLabel;
        juce::TextButton scanButton   { "SCAN VST3" };
        juce::TextButton audioButton  { "AUDIO" };

        std::unique_ptr<juce::FileChooser> fileChooser;
    };
} // namespace skelly
