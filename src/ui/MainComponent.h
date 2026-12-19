#pragma once

#include <JuceHeader.h>
#include <array>
#include "../engine/AudioEngine.h"
#include "TopBarComponent.h"
#include "ChannelStripComponent.h"
#include "MasterSectionComponent.h"

namespace skelly
{
    class MainComponent final : public juce::Component,
                                private juce::Timer
    {
    public:
        explicit MainComponent(AudioEngine& engineRef);
        ~MainComponent() override { stopTimer(); }

        void paint(juce::Graphics& g) override;
        void paintOverChildren(juce::Graphics& g) override;
        void resized() override;
        bool keyPressed(const juce::KeyPress& key) override;
        void applyTheme();

        std::function<void(ConsoleTheme)> onThemeChanged;

    private:
        void timerCallback() override;
        void rebuildChassisCache();
        void layoutRack();
        void updateRackStatus();
        void moveRack(int direction);
        void addInput(bool line);
        class ChevronButton final : public juce::Button
        {
        public:
            explicit ChevronButton(bool right);
        private:
            void paintButton(juce::Graphics&, bool hover, bool pressed) override;
            bool isRight;
        };
        class AddStripButton final : public juce::Button
        {
        public:
            AddStripButton(const juce::String& label, bool isLine);
            void paintButton(juce::Graphics&, bool hover, bool pressed) override;
        private:
            juce::String text;
            bool line;
        };
        class AddInputPanel final : public juce::Component
        {
        public:
            AddInputPanel();
            void paint(juce::Graphics&) override;
            void resized() override;
            int remaining = 0;
            AddStripButton mic { "Mic", false }, line { "Line", true };
        };

        AudioEngine& engine;
        TopBarComponent topBar;
        juce::Component rack;
        juce::Viewport rackViewport;
        juce::TooltipWindow tooltips { this, 650 };
        juce::Label rackStatus;
        juce::Label monitorBarLabel;
        ChevronButton rackLeft { false }, rackRight { true };
        juce::String lastRackLabel;
        int lastActive = -1;
        std::array<std::unique_ptr<ChannelStripComponent>, kNumConsoleChannels> strips;
        AddInputPanel addPanel;
        MasterSectionComponent masterSection;
        juce::Image cachedChassisBg;
    };
} // namespace skelly
