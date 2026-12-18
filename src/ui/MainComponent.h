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

        AudioEngine& engine;
        TopBarComponent topBar;
        juce::Component rack;
        juce::Viewport rackViewport;
        juce::Label rackStatus;
        int lastActive = -1;
        std::array<std::unique_ptr<ChannelStripComponent>, kNumConsoleChannels> strips;
        juce::TextButton addChannelButton { "+ ADD INPUT" };
        MasterSectionComponent masterSection;
        juce::Image cachedChassisBg;
    };
} // namespace skelly
