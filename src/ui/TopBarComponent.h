#pragma once

#include <JuceHeader.h>
#include <functional>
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

        std::function<void()> onThemeCycle;

    private:
        void showFileMenu();
        void openAudioSettingsModal();
        void showAudioMenu(juce::Component* anchor = nullptr);

        AudioEngine& engine;

        class ThemeEmblemButton final : public juce::Button
        {
        public:
            ThemeEmblemButton();
            void refreshThemeTooltip();
        private:
            void paintButton(juce::Graphics&, bool hover, bool pressed) override;
        };
        ThemeEmblemButton emblemButton;

        juce::TextButton fileButton   { "Session" };
        class HistoryButton final : public juce::Button
        {
        public:
            explicit HistoryButton(bool redo);
        private:
            void paintButton(juce::Graphics&, bool, bool) override;
            bool redo;
        };
        HistoryButton undoButton { false };
        HistoryButton redoButton { true };
        juce::Rectangle<int> historyCapsule;

        class InterfaceDisplay final : public juce::Button
        {
        public:
            InterfaceDisplay();
            void setStatus(const juce::String& name, const juce::String& timing, int mode);
        private:
            void paintButton(juce::Graphics&, bool, bool) override;
            juce::String device { "Select interface" }, timing { "OFF" };
            int mode = 0;
        };
        InterfaceDisplay devicePill;
        juce::Label      dspLabel;
        juce::Rectangle<int> dspWell;
        juce::TextButton scanButton   { "Scan VST3" };
        juce::TextButton audioButton  { "Setup" };

        std::unique_ptr<juce::FileChooser> fileChooser;
    };
} // namespace skelly
