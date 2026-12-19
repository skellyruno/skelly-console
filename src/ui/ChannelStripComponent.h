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
        void paintOverChildren(juce::Graphics& g) override;
        void resized() override;
        void refreshTelemetry();
        void applyTheme();
        static constexpr bool useCondensedFxBank(int height, int visibleSlots) noexcept
        { return height < 400 && visibleSlots > 2; }

    private:
        void showPluginMenuForSlot(int slotIdx, bool isMonitorSlot);
        void showMonitorFxPopup();
        void showPrintFxBank();

        class ClipLedButton final : public juce::Button
        {
        public:
            ClipLedButton();
            void setClipped(bool c);
        private:
            void paintButton(juce::Graphics&, bool hover, bool) override;
            bool clipped = false;
        };

        class CueFxButton final : public juce::Button
        {
        public:
            CueFxButton();
            void setCount(int n);
        private:
            void paintButton(juce::Graphics&, bool hover, bool pressed) override;
            int count = 0;
        };

        AudioEngine& engine;
        int chIndex = 0;

        juce::Slider gainKnob;
        juce::Label  gainValueLabel;
        LevelMeter   inputMeter { false };
        ClipLedButton clipLed;

        std::array<PluginSlotComponent, kMaxPrintInserts> printSlotButtons;
        juce::Label latencyLabel;
        juce::Slider pan;
        juce::TextButton hpf { "80 Hz" }, polarity { "INV" }, mute { "Mute" };
        juce::Rectangle<int> faderScale;
        unsigned visibleSlots = 0;
        void updatePrintRows();
        juce::Rectangle<int> printHeader, gainCaption, panHeader, preCaption, cueWell, stripStatus, cueDivider, panBounds;
        juce::TextButton fxBank { "PRINT FX BANK" };
        int lastCueState = -1;
        juce::String lastStripName;

        juce::TextButton monitorButton { "Listen" };
        CueFxButton monFxBadge;

        juce::Slider fader;
        LevelMeter   faderMeter { true };
        juce::Label  faderValueLabel;
        juce::Label  scribbleStrip;
    };
} // namespace skelly
