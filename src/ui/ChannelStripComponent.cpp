#include "ChannelStripComponent.h"

namespace skelly
{
    ChannelStripComponent::ChannelStripComponent(AudioEngine& engineRef, int channelIndex)
        : engine(engineRef), chIndex(channelIndex)
    {
        auto& ch = engine.getChannel(chIndex);

        gainKnob.setSliderStyle(juce::Slider::RotaryVerticalDrag);
        gainKnob.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        gainKnob.setRange(-24.0, 24.0, 0.1);
        gainKnob.setValue(0.0, juce::dontSendNotification);
        gainKnob.setDoubleClickReturnValue(true, 0.0);
        gainKnob.onValueChange = [this]()
        {
            const float db = static_cast<float>(gainKnob.getValue());
            engine.getChannel(chIndex).setInputGainDb(db);
            gainValueLabel.setText(juce::String(db, 1), juce::dontSendNotification);
        };
        gainKnob.setTitle("Input gain, channel " + juce::String(chIndex + 1));
        addAndMakeVisible(gainKnob);

        gainValueLabel.setText("0.0", juce::dontSendNotification);
        gainValueLabel.setJustificationType(juce::Justification::centredRight);
        gainValueLabel.setFont(juce::FontOptions(11.0f, juce::Font::bold));
        gainValueLabel.setColour(juce::Label::textColourId, palette::textPrimary);
        addAndMakeVisible(gainValueLabel);

        addAndMakeVisible(inputMeter);

        for (int i = 0; i < kMaxPrintInserts; ++i)
        {
            auto& slotComp = printSlotButtons[static_cast<size_t>(i)];
            slotComp.setTitle("Print effect " + juce::String(i + 1) + ", channel " + juce::String(chIndex + 1));
            slotComp.onLeftClick = [this, i]()
            {
                auto& slot = engine.getChannel(chIndex).getPrintSlot(i);
                if (slot.isLoaded())
                    engine.getChannel(chIndex).openPluginEditor(slot);
                else
                    showPluginMenuForSlot(i, false);
            };
            slotComp.onRightClick = [this, i]() { showPluginMenuForSlot(i, false); };
            addAndMakeVisible(slotComp);
        }

        latencyLabel.setText("NO DELAY", juce::dontSendNotification);
        latencyLabel.setJustificationType(juce::Justification::centredRight);
        latencyLabel.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        latencyLabel.setColour(juce::Label::textColourId, palette::textMuted);
        addAndMakeVisible(latencyLabel);

        monitorButton.setTooltip("Hear this input without changing the printed signal");
        monitorButton.setClickingTogglesState(true);
        monitorButton.setToggleState(ch.isMonitorEnabled(), juce::dontSendNotification);
        monitorButton.onClick = [this]()
        {
            engine.getChannel(chIndex).setMonitorEnabled(monitorButton.getToggleState());
        };
        addAndMakeVisible(monitorButton);

        monFxBadge.setTooltip("Per-channel Monitor FX (heard, never recorded)");
        monFxBadge.onClick = [this]() { showMonitorFxPopup(); };
        addAndMakeVisible(monFxBadge);

        fader.setSliderStyle(juce::Slider::LinearVertical);
        fader.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        fader.setRange(-60.0, 12.0, 0.1);
        fader.setSkewFactorFromMidPoint(-12.0);
        fader.setValue(0.0, juce::dontSendNotification);
        fader.setDoubleClickReturnValue(true, 0.0);
        fader.onValueChange = [this]()
        {
            const float db = static_cast<float>(fader.getValue());
            engine.getChannel(chIndex).setFaderDb(db);
            faderValueLabel.setText(db <= -59.5f ? "-inf" : juce::String(db, 1) + " dB", juce::dontSendNotification);
        };
        fader.setTitle("Monitor fader, channel " + juce::String(chIndex + 1));
        addAndMakeVisible(fader);

        addAndMakeVisible(faderMeter);

        faderValueLabel.setText("0.0 dB", juce::dontSendNotification);
        faderValueLabel.setJustificationType(juce::Justification::centred);
        faderValueLabel.setFont(juce::FontOptions(11.5f, juce::Font::bold));
        faderValueLabel.setColour(juce::Label::backgroundColourId, palette::bgBay);
        faderValueLabel.setColour(juce::Label::textColourId, palette::textPrimary);
        addAndMakeVisible(faderValueLabel);

        scribbleStrip.setText(ch.getName(), juce::dontSendNotification);
        scribbleStrip.setEditable(false, true, false);
        scribbleStrip.setJustificationType(juce::Justification::centred);
        scribbleStrip.setFont(juce::FontOptions(11.5f, juce::Font::bold));
        scribbleStrip.setColour(juce::Label::backgroundColourId, palette::bgPanel);
        scribbleStrip.setColour(juce::Label::textColourId, palette::textPrimary);
        scribbleStrip.onTextChange = [this]()
        {
            engine.getChannel(chIndex).setName(scribbleStrip.getText());
        };
        addAndMakeVisible(scribbleStrip);
    }

    void ChannelStripComponent::paint(juce::Graphics& g)
    {
        const auto body = getLocalBounds().toFloat().reduced(0.5f);
        g.setColour(palette::bgStrip);
        g.fillRoundedRectangle(body, 7.0f);
        g.setColour(palette::borderLight);
        g.drawRoundedRectangle(body, 7.0f, 1.0f);
        g.setColour(palette::emerald);
        g.fillRoundedRectangle(8.0f, 7.0f, 17.0f, 2.0f, 1.0f);

        auto& ch = engine.getChannel(chIndex);

        // Top channel number + name tag
        g.setColour(palette::textPrimary);
        g.setFont(juce::FontOptions(15.0f, juce::Font::bold));
        g.drawText(juce::String(chIndex + 1).paddedLeft('0', 2), 8, 10, 28, 20, juce::Justification::centredLeft);

        g.setColour(palette::textSecondary);
        g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
        g.drawText("INPUT", 34, 12, getWidth() - 42, 16, juce::Justification::centredRight, true);

        // GAIN & INSERTS labels
        g.setColour(palette::textMuted);
        g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
        g.drawText("GAIN", gainCaption, juce::Justification::centredLeft);
        g.setColour(palette::emerald);
        g.drawText("PRINT FX", printHeader, juce::Justification::centredLeft);
        g.setColour(palette::textSecondary);
        g.drawText(juce::String(ch.getLoadedPrintCount()) + "/8", printHeader, juce::Justification::centredRight);
    }

    void ChannelStripComponent::resized()
    {
        auto r = getLocalBounds().reduced(7, 6);
        const bool compact = getHeight() <= 408 || getWidth() <= 132;
        r.removeFromTop(23);
        auto gainRow = r.removeFromTop(13);
        gainValueLabel.setBounds(gainRow.removeFromRight(40));
        gainCaption = gainRow;
        const int knob = compact ? 38 : 52;
        gainKnob.setBounds(r.removeFromTop(knob).withSizeKeepingCentre(knob, knob));
        inputMeter.setBounds(r.removeFromTop(6));
        r.removeFromTop(3);
        printHeader = r.removeFromTop(16);

        if (compact)
        {
            for (int row = 0; row < 4; ++row)
            {
                auto slots = r.removeFromTop(16);
                const int width = (slots.getWidth() - 3) / 2;
                printSlotButtons[static_cast<size_t>(row * 2)].setBounds(slots.removeFromLeft(width));
                slots.removeFromLeft(3);
                printSlotButtons[static_cast<size_t>(row * 2 + 1)].setBounds(slots);
                r.removeFromTop(2);
            }
        }
        else
        {
            for (auto& slot : printSlotButtons)
            {
                slot.setBounds(r.removeFromTop(20));
                r.removeFromTop(2);
            }
        }
        latencyLabel.setBounds(r.removeFromTop(14));
        r.removeFromTop(3);
        auto monRow = r.removeFromTop(compact ? 20 : 23);
        monFxBadge.setBounds(monRow.removeFromRight(compact ? 29 : 40));
        monRow.removeFromRight(3);
        monitorButton.setBounds(monRow);
        monitorButton.setButtonText(compact ? "MON" : "MONITOR");

        r.removeFromTop(4);
        scribbleStrip.setBounds(r.removeFromBottom(compact ? 19 : 22));
        r.removeFromBottom(3);
        faderValueLabel.setBounds(r.removeFromBottom(compact ? 15 : 19));
        r.removeFromBottom(4);
        faderMeter.setBounds(r.removeFromRight(compact ? 10 : 14));
        r.removeFromRight(3);
        fader.setBounds(r);
    }

    void ChannelStripComponent::refreshTelemetry()
    {
        auto& ch = engine.getChannel(chIndex);
        inputMeter.setLevelLinear(engine.isAudioRunning() ? ch.getInputPeakLinear() : 0.0f);
        faderMeter.setLevelLinear(engine.isAudioRunning() ? ch.getFaderPeakLinear() : 0.0f);

        for (int i = 0; i < kMaxPrintInserts; ++i)
        {
            const auto& slot = ch.getPrintSlot(i);
            printSlotButtons[static_cast<size_t>(i)].updateState(
                slot.getDisplayName(), slot.isLoaded(), slot.bypassed.load());
        }

        const double latMs = ch.getTotalPrintLatencyMs();
        if (latMs > 0.05)
        {
            latencyLabel.setText("+" + juce::String(latMs, 1) + " MS", juce::dontSendNotification);
            latencyLabel.setColour(juce::Label::textColourId, palette::amber);
        }
        else
        {
            latencyLabel.setText("NO DELAY", juce::dontSendNotification);
            latencyLabel.setColour(juce::Label::textColourId, palette::textMuted);
        }

        const int monCount = ch.getLoadedMonitorCount();
        monFxBadge.setButtonText(juce::String(monCount) + " FX");
    }

    void ChannelStripComponent::showPluginMenuForSlot(int slotIdx, bool isMonitorSlot)
    {
        juce::PopupMenu menu;
        auto& ch   = engine.getChannel(chIndex);
        auto& slot = isMonitorSlot ? ch.getMonitorSlot(slotIdx) : ch.getPrintSlot(slotIdx);

        if (slot.isLoaded())
        {
            menu.addItem(1, "Open Plugin UI");
            menu.addItem(2, slot.bypassed.load() ? "Enable Plugin" : "Bypass Plugin");
            menu.addItem(3, "Remove Plugin");
            menu.addSeparator();
        }

        const auto types = engine.getKnownPlugins().getTypes();
        if (types.isEmpty())
        {
            menu.addItem(99, "Scan VST3 Plugins...");
        }
        else
        {
            juce::PopupMenu loadSub;
            for (int i = 0; i < types.size(); ++i)
                loadSub.addItem(1000 + i, types[i].name + "  (" + types[i].manufacturerName + ")");
            menu.addSubMenu("Load VST3...", loadSub);
        }

        menu.showMenuAsync(juce::PopupMenu::Options(), [this, slotIdx, isMonitorSlot, types](int res)
        {
            auto& chRef   = engine.getChannel(chIndex);
            auto& slotRef = isMonitorSlot ? chRef.getMonitorSlot(slotIdx) : chRef.getPrintSlot(slotIdx);

            if (res == 1) chRef.openPluginEditor(slotRef);
            else if (res == 2)
            {
                if (isMonitorSlot) chRef.setMonitorBypassed(slotIdx, !slotRef.bypassed.load());
                else               chRef.setPrintBypassed(slotIdx, !slotRef.bypassed.load());
            }
            else if (res == 3)
            {
                if (isMonitorSlot) engine.removeMonitorPlugin(chIndex, slotIdx);
                else               engine.removePrintPlugin(chIndex, slotIdx);
            }
            else if (res == 99)
            {
                engine.scanVst3Plugins();
            }
            else if (res >= 1000)
            {
                const int idx = res - 1000;
                if (idx >= 0 && idx < types.size())
                {
                    if (isMonitorSlot) engine.loadMonitorPlugin(chIndex, slotIdx, types[idx]);
                    else               engine.loadPrintPlugin(chIndex, slotIdx, types[idx]);
                }
            }
        });
    }

    void ChannelStripComponent::showMonitorFxPopup()
    {
        juce::PopupMenu menu;
        menu.addSectionHeader("MONITOR FX — HEARD, NEVER RECORDED");
        auto& ch = engine.getChannel(chIndex);
        for (int i = 0; i < kMaxMonitorInserts; ++i)
        {
            const auto& slot = ch.getMonitorSlot(i);
            const auto label = slot.isLoaded() ? ("Slot " + juce::String(i + 1) + ": " + slot.getDisplayName())
                                               : ("Slot " + juce::String(i + 1) + ": + Add Monitor VST3...");
            menu.addItem(i + 1, label);
        }
        menu.showMenuAsync(juce::PopupMenu::Options(), [this](int res)
        {
            if (res >= 1 && res <= kMaxMonitorInserts)
                showPluginMenuForSlot(res - 1, true);
        });
    }
} // namespace skelly
