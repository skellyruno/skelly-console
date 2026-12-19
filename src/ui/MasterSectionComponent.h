#pragma once

#include <JuceHeader.h>
#include <array>
#include "../engine/AudioEngine.h"
#include "LevelMeter.h"
#include "PluginSlotComponent.h"

namespace skelly
{
    class MasterSectionComponent final : public juce::Component
    {
    public:
        explicit MasterSectionComponent(AudioEngine& engineRef);

        void paint(juce::Graphics& g) override;
        void resized() override;
        void refreshTelemetry();
        void applyTheme();

    private:
        void showGlobalPluginMenu(int slotIdx);

        AudioEngine& engine;

        juce::Rectangle<int> fxHeader, routingHeader, outputHeader, peakBay, levelPlate;
        juce::Label peakReadout, leftReadout, rightReadout, ceilingReadout;
        unsigned visibleSlots = 0;
        void updateMonitorRows();
        juce::Label dawStatusLabel;
        std::array<PluginSlotComponent, kMaxGlobalMonitorFx> globalFxSlots {
            PluginSlotComponent(true), PluginSlotComponent(true),
            PluginSlotComponent(true), PluginSlotComponent(true)
        };
        juce::Label globalDelayLabel;
        juce::TextButton bypassButton { "Bypass" };

        juce::Label routingBox;
        LevelMeter outMeterL { true };
        LevelMeter outMeterR { true };

        juce::Slider levelKnob;
        juce::Label  levelValueLabel;
        juce::TextButton monoButton { "Mono" };
        juce::TextButton dimButton  { "Dim" };
        juce::TextButton muteButton { "Mute" };
    };
} // namespace skelly
