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
        juce::TextButton undoButton   { u8"\u21b6" };
        juce::TextButton redoButton   { u8"\u21b7" };
        class InterfaceDisplay final : public juce::Button
        {
        public:
            InterfaceDisplay();
            void setStatus(const juce::String& name, const juce::String& timing, int mode);
        private:
            void paintButton(juce::Graphics&, bool, bool) override;
            juce::String device { "No device open" }, timing { "OFF" };
            int mode = 0;
        };
        InterfaceDisplay devicePill;
        juce::Label      dspLabel;
        juce::TextButton scanButton   { "SCAN VST3" };
        juce::TextButton audioButton  { "SETUP" };

        std::unique_ptr<juce::FileChooser> fileChooser;
    };
} // namespace skelly
