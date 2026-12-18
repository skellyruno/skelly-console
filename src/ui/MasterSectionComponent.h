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

    private:
        void showGlobalPluginMenu(int slotIdx);

        AudioEngine& engine;

        juce::Rectangle<int> fxHeader, routingHeader, outputHeader, peakBay;
        juce::Label peakReadout;
        unsigned visibleSlots = 0;
        void updateMonitorRows();
        juce::Label dawStatusLabel;
        std::array<PluginSlotComponent, kMaxGlobalMonitorFx> globalFxSlots {
            PluginSlotComponent(true), PluginSlotComponent(true),
            PluginSlotComponent(true), PluginSlotComponent(true)
        };
        juce::Label globalDelayLabel;
        juce::TextButton bypassButton { "BYPASS" };

        juce::ComboBox routingBox;
        LevelMeter outMeterL { true };
        LevelMeter outMeterR { true };

        juce::Slider levelKnob;
        juce::Label  levelValueLabel;
        juce::TextButton monoButton { "MONO" };
        juce::TextButton dimButton  { "QUIET" };
        juce::TextButton muteButton { "MUTE" };
    };
} // namespace skelly
