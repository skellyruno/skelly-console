#include "ChannelStripComponent.h"

namespace skelly
{
    ChannelStripComponent::ChannelStripComponent(AudioEngine& engineRef, int channelIndex)
        : engine(engineRef), chIndex(channelIndex)
    {
        auto& ch = engine.getChannel(chIndex);
        monFxBadge.setButtonText("HEADPHONE FX  +");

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

        hpf.setClickingTogglesState(true);
        hpf.setTooltip("80 Hz high-pass filter on the printed input");
        hpf.onClick = [this]() { engine.getChannel(chIndex).setHpfEnabled(hpf.getToggleState()); };
        addAndMakeVisible(hpf);
        polarity.setClickingTogglesState(true);
        polarity.setTooltip("Invert input polarity");
        polarity.onClick = [this]() { engine.getChannel(chIndex).setPhaseInverted(polarity.getToggleState()); };
        addAndMakeVisible(polarity);
        mute.setClickingTogglesState(true);
        mute.setTitle("Mute this monitor channel");
        mute.setTooltip("Mute this channel in monitoring only");
        mute.onClick = [this]() { engine.getChannel(chIndex).setMute(mute.getToggleState()); };
        addAndMakeVisible(mute);
        pan.setSliderStyle(juce::Slider::LinearHorizontal);
        pan.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        pan.setRange(-1.0, 1.0, 0.01);
        pan.setDoubleClickReturnValue(true, 0.0);
        pan.setTitle("Monitor pan, channel " + juce::String(chIndex + 1));
        pan.setValue(ch.getPan(), juce::dontSendNotification);
        pan.onValueChange = [this]() { engine.getChannel(chIndex).setPan(static_cast<float>(pan.getValue())); };
        addAndMakeVisible(pan);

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
        updatePrintRows();
    }

    void ChannelStripComponent::paint(juce::Graphics& g)
    {
        const auto body = getLocalBounds().toFloat().reduced(0.5f);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff1d2b35), 0.0f, 0.0f,
                         palette::bgBay, 0.0f, body.getBottom(), false));
        g.fillRoundedRectangle(body, 7.0f);
        g.setColour(palette::borderLight);
        g.drawRoundedRectangle(body, 7.0f, 1.0f);
        g.setColour(juce::Colours::white.withAlpha(0.12f));
        g.drawHorizontalLine(2, body.getX() + 7.0f, body.getRight() - 7.0f);
        if (auto* lf = dynamic_cast<SkellyLookAndFeel*>(&getLookAndFeel()))
            lf->drawHexScrew(g, body.getRight() - 11.0f, body.getY() + 11.0f, 5.5f);
        auto& ch = engine.getChannel(chIndex);
        const bool line = ch.getName().startsWithIgnoreCase("Line");
        const auto accent = line ? palette::iceCyan : palette::emerald;
        g.setColour(palette::textPrimary);
        g.setFont(juce::FontOptions(14.0f, juce::Font::bold));
        g.drawText(juce::String(chIndex + 1).paddedLeft('0', 2), 9, 7, 25, 21, juce::Justification::centredLeft);
        g.setColour(accent);
        g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        g.drawText(line ? "LINE" : "MIC", 34, 7, getWidth() - 43, 21, juce::Justification::centredLeft);
        g.setColour(palette::textMuted);
        g.drawFittedText("GAIN", gainCaption, juce::Justification::centredLeft, 1, 0.65f);
        g.setColour(palette::textSecondary);
        g.drawText("INSERTS", printHeader, juce::Justification::centredLeft);
        g.setColour(accent);
        g.drawText(juce::String(ch.getLoadedPrintCount()) + " / 8", printHeader, juce::Justification::centredRight);

        if (faderScale.getHeight() > 85)
        {
            g.setFont(juce::FontOptions(9.0f));
            constexpr float marks[] { 12.0f, 6.0f, 0.0f, -6.0f, -12.0f, -24.0f, -48.0f };
            for (auto mark : marks)
            {
                const int y = fader.getY() + juce::roundToInt(fader.getPositionOfValue(mark));
                g.setColour(mark == 0.0f ? accent : palette::textMuted);
                g.drawText((mark > 0 ? "+" : "") + juce::String(juce::roundToInt(mark)),
                           faderScale.getX(), y - 6, 20, 12, juce::Justification::centredRight);
            }
        }
    }

    void ChannelStripComponent::updatePrintRows()
    {
        auto& ch = engine.getChannel(chIndex);
        unsigned mask = 0;
        int firstEmpty = -1;
        for (int i = 0; i < kMaxPrintInserts; ++i)
        {
            if (ch.getPrintSlot(i).isLoaded()) mask |= (1u << i);
            else if (firstEmpty < 0) firstEmpty = i;
        }
        if (firstEmpty >= 0) mask |= (1u << firstEmpty);
        if (visibleSlots == mask) return;
        visibleSlots = mask;
        resized();
        repaint();
    }

    void ChannelStripComponent::resized()
    {
        auto r = getLocalBounds().reduced(8, 7);
        const bool compact = getHeight() < 360;
        r.removeFromTop(25);
        auto gain = r.removeFromTop(compact ? 38 : 47);
        const int knob = compact ? 36 : 44;
        gainKnob.setBounds(gain.removeFromLeft(knob + 3).withSizeKeepingCentre(knob, knob));
        gain.removeFromLeft(5);
        gainCaption = gain.removeFromTop(15);
        gainValueLabel.setBounds(gainCaption.removeFromRight(40));
        gain.removeFromTop(2);
        hpf.setBounds(gain.removeFromLeft(juce::jmax(0, (gain.getWidth()-4)/2)).removeFromTop(18));
        gain.removeFromLeft(4);
        polarity.setBounds(gain.removeFromTop(18));
        hpf.setButtonText(compact ? "HPF" : "80 Hz");
        inputMeter.setBounds(r.removeFromTop(6));
        r.removeFromTop(5);
        printHeader = r.removeFromTop(17);

        int count = 0;
        for (int i = 0; i < kMaxPrintInserts; ++i) if (visibleSlots & (1u << i)) ++count;
        const bool useGrid = compact ? count > 3 : count > 5;
        int entry = 0;
        juce::Rectangle<int> row;
        for (int i = 0; i < kMaxPrintInserts; ++i)
        {
            auto& slot = printSlotButtons[static_cast<size_t>(i)];
            const bool show = (visibleSlots & (1u << i)) != 0;
            slot.setVisible(show);
            if (!show) continue;
            if (!useGrid || entry % 2 == 0)
            {
                row = r.removeFromTop(compact ? 16 : 20);
                r.removeFromTop(3);
            }
            if (useGrid && entry % 2 == 0 && entry + 1 < count)
            {
                slot.setBounds(row.removeFromLeft((row.getWidth() - 3) / 2));
                row.removeFromLeft(3);
            }
            else slot.setBounds(row);
            ++entry;
        }

        latencyLabel.setBounds(r.removeFromTop(14));
        monFxBadge.setBounds(r.removeFromTop(21));
        r.removeFromTop(5);
        pan.setBounds(r.removeFromTop(16));
        r.removeFromTop(4);

        scribbleStrip.setBounds(r.removeFromBottom(22));
        auto monitors = r.removeFromBottom(21);
        mute.setBounds(monitors.removeFromRight(23));
        monitors.removeFromRight(3);
        monitorButton.setBounds(monitors);
        monitorButton.setButtonText("MONITOR");
        r.removeFromBottom(3);
        faderValueLabel.setBounds(r.removeFromBottom(16));
        r.removeFromBottom(3);

        faderScale = r.removeFromLeft(r.getHeight() > 85 ? 22 : 0).reduced(0, 8);
        faderMeter.setBounds(r.removeFromRight(12).reduced(0, 4));
        r.removeFromRight(4);
        fader.setBounds(r);
        fader.setColour(juce::Slider::trackColourId,
                         (engine.getChannel(chIndex).getName().startsWithIgnoreCase("Line")
                           ? palette::iceCyan : palette::emerald));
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
        monFxBadge.setButtonText(monCount ? "HEADPHONE FX  /  " + juce::String(monCount)
                                        : "HEADPHONE FX  +");
        monFxBadge.setColour(juce::TextButton::textColourOffId, palette::iceCyan);
        if (!scribbleStrip.isBeingEdited())
            scribbleStrip.setText(ch.getName(), juce::dontSendNotification);
        hpf.setToggleState(ch.isHpfEnabled(), juce::dontSendNotification);
        polarity.setToggleState(ch.isPhaseInverted(), juce::dontSendNotification);
        mute.setToggleState(ch.isMute(), juce::dontSendNotification);
        updatePrintRows();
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
