#pragma once

#include <JuceHeader.h>
#include <array>
#include "../engine/AudioEngine.h"
#include "LevelMeter.h"
#include "PluginSlotComponent.h"

namespace skelly
{
    class ChannelStripComponent final : public juce::Component
    {
    public:
        ChannelStripComponent(AudioEngine& engineRef, int channelIndex);

        void paint(juce::Graphics& g) override;
        void resized() override;
        void refreshTelemetry();

    private:
        void showPluginMenuForSlot(int slotIdx, bool isMonitorSlot);
        void showMonitorFxPopup();

        AudioEngine& engine;
        int chIndex = 0;

        juce::Slider gainKnob;
        juce::Label  gainValueLabel;
        LevelMeter   inputMeter { false };

        std::array<PluginSlotComponent, kMaxPrintInserts> printSlotButtons;
        juce::Label latencyLabel;
        juce::Slider pan;
        juce::TextButton hpf { "80 Hz" }, polarity { "INV" }, mute { "M" };
        juce::Rectangle<int> faderScale;
        unsigned visibleSlots = 0;
        void updatePrintRows();
        juce::Rectangle<int> printHeader, gainCaption, panHeader;
        juce::String lastStripName;

        juce::TextButton monitorButton { "MONITOR" };
        juce::TextButton monFxBadge    { "0 FX" };

        juce::Slider fader;
        LevelMeter   faderMeter { true };
        juce::Label  faderValueLabel;
        juce::Label  scribbleStrip;
    };
} // namespace skelly
