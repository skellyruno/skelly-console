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
        void resized() override;

    private:
        void timerCallback() override;
        void rebuildChassisCache();
        void layoutRack();
        void updateRackStatus();
        void moveRack(int direction);
        void addInput(bool line);
        class AddInputPanel final : public juce::Component
        {
        public:
            AddInputPanel();
            void paint(juce::Graphics&) override;
            void resized() override;
            int remaining = 0;
            juce::TextButton mic { "+ ADD MIC" }, line { "+ ADD LINE" };
        };

        AudioEngine& engine;
        TopBarComponent topBar;
        juce::Component rack;
        juce::Viewport rackViewport;
        juce::TooltipWindow tooltips { this, 650 };
        juce::Label rackStatus;
        juce::TextButton rackLeft { "<" }, rackRight { ">" };
        int lastActive = -1;
        std::array<std::unique_ptr<ChannelStripComponent>, kNumConsoleChannels> strips;
        AddInputPanel addPanel;
        MasterSectionComponent masterSection;
        juce::Image cachedChassisBg;
    };
} // namespace skelly
