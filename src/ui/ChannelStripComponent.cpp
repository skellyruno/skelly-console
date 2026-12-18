#include "ChannelStripComponent.h"

namespace skelly
{
    ChannelStripComponent::ChannelStripComponent(AudioEngine& engineRef, int channelIndex)
        : engine(engineRef), chIndex(channelIndex)
    {
        auto& ch = engine.getChannel(chIndex);
        monFxBadge.setButtonText("CUE FX  +");
        gainKnob.getProperties().set("skellyBipolar", true);
        gainKnob.setTooltip("Printed input gain (dB). Double-click for unity.");
        pan.setTooltip("Monitor pan only. Double-click to center.");
        fader.setTooltip("Monitor fader only. Double-click for unity.");
        mute.setColour(juce::TextButton::textColourOnId, palette::crimson);
        mute.setColour(juce::TextButton::buttonOnColourId, palette::crimson.darker(0.55f));

        gainKnob.setSliderStyle(juce::Slider::RotaryVerticalDrag);
        gainKnob.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        gainKnob.setRange(-24.0, 24.0, 0.1);
        gainKnob.setValue(0.0, juce::dontSendNotification);
        gainKnob.setDoubleClickReturnValue(true, 0.0);
        gainKnob.onValueChange = [this]()
        {
            const float db = static_cast<float>(gainKnob.getValue());
            engine.getChannel(chIndex).setInputGainDb(db);
            gainValueLabel.setText(juce::String(db, 1) + " dB", juce::dontSendNotification);
        };
        gainKnob.setTitle("Input gain, channel " + juce::String(chIndex + 1));
        addAndMakeVisible(gainKnob);

        gainValueLabel.setComponentID("input-gain-" + juce::String(chIndex));
        gainValueLabel.setText("0.0 dB", juce::dontSendNotification);
        gainValueLabel.setJustificationType(juce::Justification::centredRight);
        gainValueLabel.setFont(palette::digits(11.5f, juce::Font::bold));
        gainValueLabel.setColour(juce::Label::textColourId, palette::textPrimary);
        addAndMakeVisible(gainValueLabel);

        inputMeter.setTitle("Input peak after trim and high-pass, before inserts");
        addAndMakeVisible(inputMeter);

        hpf.setClickingTogglesState(true);
        hpf.setTitle("80 Hz input high-pass filter");
        hpf.setTooltip("80 Hz high-pass filter before print inserts");
        hpf.onClick = [this]() { engine.getChannel(chIndex).setHpfEnabled(hpf.getToggleState()); };
        addAndMakeVisible(hpf);
        polarity.setClickingTogglesState(true);
        polarity.setTitle("Input polarity inversion");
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
        pan.onValueChange = [this]() {
            engine.getChannel(chIndex).setPan(static_cast<float>(pan.getValue()));
            repaint(panHeader);
        };
        addAndMakeVisible(pan);

        for (int i = 0; i < kMaxPrintInserts; ++i)
        {
            auto& slotComp = printSlotButtons[static_cast<size_t>(i)];
            slotComp.slotNumber = i + 1;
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

        fxBank.setTitle("Show the complete print effect bank");
        fxBank.setTooltip("All eight original insert positions, with effect and bypass state");
        fxBank.onClick = [this]() { showPrintFxBank(); };
        addChildComponent(fxBank);
        latencyLabel.setText("NO DELAY", juce::dontSendNotification);
        latencyLabel.setJustificationType(juce::Justification::centredRight);
        latencyLabel.setFont(palette::print(10.0f, juce::Font::bold));
        latencyLabel.setColour(juce::Label::textColourId, palette::textMuted);
        addAndMakeVisible(latencyLabel);

        monitorButton.setComponentID("cue-monitor-" + juce::String(chIndex));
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

        faderMeter.setTitle("Cue peak after fader and pan");
        addAndMakeVisible(faderMeter);

        faderValueLabel.setComponentID("cue-fader-" + juce::String(chIndex));
        faderValueLabel.setText("0.0 dB", juce::dontSendNotification);
        faderValueLabel.setJustificationType(juce::Justification::centred);
        faderValueLabel.setFont(palette::digits(12.0f, juce::Font::bold));
        faderValueLabel.setColour(juce::Label::backgroundColourId, palette::bgBay);
        faderValueLabel.setColour(juce::Label::textColourId, palette::textPrimary);
        addAndMakeVisible(faderValueLabel);

        scribbleStrip.setText(ch.getName(), juce::dontSendNotification);
        scribbleStrip.setEditable(false, true, false);
        scribbleStrip.setTitle("Input label, channel " + juce::String(chIndex + 1));
        scribbleStrip.setTooltip("Double-click to rename this strip");
        lastStripName = ch.getName();
        scribbleStrip.setJustificationType(juce::Justification::centred);
        scribbleStrip.setFont(palette::print(12.5f, juce::Font::bold));
        scribbleStrip.setColour(juce::Label::backgroundColourId, juce::Colour(0xff141b1e));
        scribbleStrip.setColour(juce::Label::textColourId, palette::textPrimary);
        scribbleStrip.setColour(juce::Label::outlineColourId, palette::edge.withAlpha(0.48f));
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
        SkellyLookAndFeel::drawRackPanel(g, body);
        if (auto* lf = dynamic_cast<SkellyLookAndFeel*>(&getLookAndFeel()))
            lf->drawHexScrew(g, body.getRight() - 11.0f, body.getY() + 11.0f, 5.5f);
        auto& ch = engine.getChannel(chIndex);
        const bool line = ch.getName().startsWithIgnoreCase("Line ");
        const bool mic = ch.getName().startsWithIgnoreCase("Mic ");
        const auto accent = line ? palette::iceCyan : mic ? palette::emerald : palette::textSecondary;
        g.setColour(palette::textPrimary);
        g.setFont(palette::digits(16.0f, juce::Font::bold));
        g.drawText(juce::String(chIndex + 1).paddedLeft('0', 2), 9, 7, 25, 21, juce::Justification::centredLeft);
        g.setColour(accent.withAlpha(0.83f));
        g.fillRoundedRectangle(36.0f, 12.0f, 2.0f, 9.0f, 0.8f);
        g.setFont(palette::print(10.5f, juce::Font::bold));
        g.drawText(line ? "Line" : mic ? "Mic" : "Input", 42, 8, 38, 17, juce::Justification::centredLeft);
        if (!stripStatus.isEmpty())
        {
            g.setColour(lastCueState == 2 ? palette::crimson : palette::textMuted);
            g.drawText(lastCueState == 2 ? "MUTED" : lastCueState == 0 ? "CUE OFF" : "",
                       stripStatus, juce::Justification::centredRight);
        }
        g.setColour(palette::edge.withAlpha(0.35f));
        g.drawHorizontalLine(29, 9.0f, body.getRight() - 9.0f);
        g.setColour(palette::textMuted);
        g.drawFittedText("Trim", gainCaption, juce::Justification::centredLeft, 1, 0.65f);
        g.setFont(palette::print(9.0f, juce::Font::bold));
        g.drawText("Pre", preCaption, juce::Justification::centredLeft);
        if (!cueWell.isEmpty())
        {
            const auto well = cueWell.toFloat();
            juce::ColourGradient depth(juce::Colour(0xff11161a), well.getX(), well.getY(),
                                       juce::Colour(0xff161b1e), well.getX(), well.getBottom(), false);
            g.setGradientFill(depth);
            g.fillRoundedRectangle(well, 3.0f);
            g.setColour(palette::bgBay.withAlpha(0.78f));
            g.drawHorizontalLine(juce::roundToInt(well.getY())+1, well.getX()+3.0f, well.getRight()-3.0f);
        }
        g.setFont(palette::print(10.0f, juce::Font::bold));
        g.setColour(palette::textSecondary);
        g.drawText("Print inserts", printHeader, juce::Justification::centredLeft);
        if (!panHeader.isEmpty())
        {
            g.setColour(palette::iceCyan);
            g.drawText(getHeight() < 360 ? "Pan" : "Cue pan", panHeader, juce::Justification::centredLeft);
            const auto value = juce::roundToInt(pan.getValue() * 100.0);
            const auto direction = value == 0 ? juce::String("C") :
                juce::String(value < 0 ? "L " : "R ") + juce::String(std::abs(value));
            g.setColour(palette::textSecondary);
            g.drawText(direction, panHeader, juce::Justification::centredRight);
        }
        if (const auto loaded = ch.getLoadedPrintCount(); loaded > 0)
        {
            g.setFont(palette::digits(10.5f, juce::Font::bold));
            g.setColour(accent);
            g.drawText(juce::String(loaded) + "/8", printHeader, juce::Justification::centredRight);
        }

        if (faderScale.getHeight() > 70)
        {
            g.setFont(palette::digits(9.5f));
            constexpr float marks[] { 12.0f, 6.0f, 0.0f, -6.0f, -12.0f, -24.0f, -48.0f };
            for (auto mark : marks)
            {
                const int y = fader.getY() + juce::roundToInt(fader.getPositionOfValue(mark));
                g.setColour(mark == 0.0f ? accent : palette::textMuted);
                const auto end = static_cast<float>(faderScale.getRight()) + 2.0f;
                g.drawHorizontalLine(y, end - (mark == 0.0f ? 5.0f : 2.5f), end);
                g.drawText((mark > 0 ? "+" : "") + juce::String(juce::roundToInt(mark)),
                           faderScale.getX(), y - 6, 17, 12, juce::Justification::centredRight);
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
        gainValueLabel.setBounds(gainCaption.removeFromRight(compact ? 41 : 48));
        gain.removeFromTop(2);
        hpf.setBounds(gain.removeFromLeft(juce::jmax(0, (gain.getWidth()-4)/2)).removeFromTop(18));
        gain.removeFromLeft(4);
        polarity.setBounds(gain.removeFromTop(18));
        hpf.setButtonText(compact ? "HPF" : "80 Hz");
        auto pre = r.removeFromTop(10);
        preCaption = pre.removeFromLeft(23);
        inputMeter.setBounds(pre.reduced(0, 2));
        r.removeFromTop(5);
        printHeader = r.removeFromTop(17);

        int count = 0;
        for (int i = 0; i < kMaxPrintInserts; ++i) if (visibleSlots & (1u << i)) ++count;
        const bool useBank = useCondensedFxBank(getHeight(), count);
        const bool useGrid = compact ? count == 2 : count > 5;
        fxBank.setVisible(useBank);
        if (useBank) fxBank.setBounds(r.removeFromTop(19));
        int entry = 0;
        juce::Rectangle<int> row;
        for (int i = 0; i < kMaxPrintInserts; ++i)
        {
            auto& slot = printSlotButtons[static_cast<size_t>(i)];
            const bool show = !useBank && (visibleSlots & (1u << i)) != 0;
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

        latencyLabel.setBounds(r.removeFromTop(compact ? 11 : 14));
        monFxBadge.setBounds(r.removeFromTop(21));
        r.removeFromTop(compact ? 2 : 5);
        if (compact)
        {
            panHeader = r.removeFromTop(16);
            pan.setBounds(panHeader.withTrimmedLeft(25).withTrimmedRight(28));
        }
        else
        {
            panHeader = r.removeFromTop(14);
            pan.setBounds(r.removeFromTop(16));
        }
        r.removeFromTop(4);

        scribbleStrip.setBounds(r.removeFromBottom(22));
        auto monitors = r.removeFromBottom(21);
        mute.setBounds(monitors.removeFromRight(juce::jmin(41, monitors.getWidth() / 3 + 7)));
        mute.setButtonText("Mute");
        monitors.removeFromRight(3);
        monitorButton.setBounds(monitors);
        monitorButton.setButtonText("Listen");
        r.removeFromBottom(3);
        faderValueLabel.setBounds(r.removeFromBottom(16));
        r.removeFromBottom(3);

        cueWell = r.expanded(2, 1);
        faderScale = r.removeFromLeft(r.getHeight() > 86 ? 23 : 0).reduced(0, 8);
        faderMeter.setBounds(r.removeFromRight(12).reduced(0, 4));
        r.removeFromRight(4);
        fader.setBounds(r);
        stripStatus = getWidth() > 146 ? juce::Rectangle<int>(73, 9, getWidth() - 91, 17)
                                      : juce::Rectangle<int>();
        const auto name = engine.getChannel(chIndex).getName();
        const auto tint = name.startsWithIgnoreCase("Line ") ? palette::iceCyan
            : name.startsWithIgnoreCase("Mic ") ? palette::emerald : palette::textSecondary;
        fader.setColour(juce::Slider::trackColourId, tint);
        gainKnob.setColour(juce::Slider::rotarySliderFillColourId, tint);
        inputMeter.setTint(tint);
        faderMeter.setTint(tint);
        pan.setColour(juce::Slider::trackColourId, palette::iceCyan);
    }

    void ChannelStripComponent::refreshTelemetry()
    {
        auto& ch = engine.getChannel(chIndex);
        const auto sync = [](juce::Slider& slider, float value)
        {
            if (!slider.isMouseButtonDown() && std::abs(slider.getValue() - value) > 0.006)
                slider.setValue(value, juce::dontSendNotification);
        };
        sync(gainKnob, ch.getInputGainDb());
        sync(fader, ch.getFaderDb());
        const auto oldPan = pan.getValue();
        sync(pan, ch.getPan());
        if (oldPan != pan.getValue()) repaint(panHeader);
        gainValueLabel.setText(juce::String(gainKnob.getValue(), 1) + " dB", juce::dontSendNotification);
        const auto faderDb = fader.getValue();
        faderValueLabel.setText(faderDb <= -59.5 ? "-inf dB" : juce::String(faderDb, 1) + " dB",
                                juce::dontSendNotification);
        monitorButton.setToggleState(ch.isMonitorEnabled(), juce::dontSendNotification);
        if (engine.isAudioRunning()) inputMeter.setLevelLinear(ch.getInputPeakLinear());
        else inputMeter.clear();
        if (engine.isAudioRunning() && ch.isMonitorEnabled() && !ch.isMute())
            faderMeter.setLevelLinear(ch.getFaderPeakLinear());
        else faderMeter.clear();
        const int cueState = ch.isMute() ? 2 : ch.isMonitorEnabled() ? 1 : 0;
        if (lastCueState != cueState) { lastCueState = cueState; repaint(stripStatus); }
        fxBank.setButtonText("PRINT FX BANK  " + juce::String(ch.getLoadedPrintCount()) + "/8");

        for (int i = 0; i < kMaxPrintInserts; ++i)
        {
            const auto& slot = ch.getPrintSlot(i);
            printSlotButtons[static_cast<size_t>(i)].updateState(
                slot.getDisplayName(), slot.isLoaded(), slot.bypassed.load());
        }

        const double latMs = ch.getTotalPrintLatencyMs();
        if (latMs > 0.05)
        {
            latencyLabel.setText("+" + juce::String(latMs, 1) + " ms print", juce::dontSendNotification);
            latencyLabel.setColour(juce::Label::textColourId, palette::amber);
        }
        else
        {
            latencyLabel.setText("", juce::dontSendNotification);
            latencyLabel.setColour(juce::Label::textColourId, palette::textMuted);
        }

        const int monCount = ch.getLoadedMonitorCount();
        monFxBadge.setButtonText(monCount ? "Cue FX   " + juce::String(monCount)
                                        : "Cue FX   +");
        monFxBadge.setColour(juce::TextButton::textColourOffId, monCount ? palette::iceCyan : palette::textSecondary);
        if (!scribbleStrip.isBeingEdited())
        {
            const auto name = ch.getName();
            scribbleStrip.setText(name, juce::dontSendNotification);
            if (lastStripName != name) { lastStripName = name; resized(); repaint(); }
        }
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

        const auto options = isMonitorSlot ? juce::PopupMenu::Options().withTargetComponent(monFxBadge)
            : fxBank.isVisible() ? juce::PopupMenu::Options().withTargetComponent(fxBank)
            : juce::PopupMenu::Options().withTargetComponent(printSlotButtons[static_cast<size_t>(slotIdx)]);
        menu.showMenuAsync(options, [this, slotIdx, isMonitorSlot, types](int res)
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

    void ChannelStripComponent::showPrintFxBank()
    {
        juce::PopupMenu menu;
        menu.addSectionHeader("PRINT INSERTS");
        // Ordered physical positions, including unoccupied ones.
        for (int i = 0; i < kMaxPrintInserts; ++i)
        {
            const auto& slot = engine.getChannel(chIndex).getPrintSlot(i);
            const auto label = juce::String(i + 1).paddedLeft('0', 2) + "  " +
                (slot.isLoaded() ? slot.getDisplayName() + (slot.bypassed.load() ? "  (bypassed)" : "")
                                 : juce::String("+ Add VST3"));
            menu.addItem(i + 1, label);
        }
        const auto self = juce::Component::SafePointer<ChannelStripComponent>(this);
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(fxBank), [self](int selected)
        {
            if (self != nullptr && selected > 0 && selected <= kMaxPrintInserts)
                self->showPluginMenuForSlot(selected - 1, false);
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
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(monFxBadge), [this](int res)
        {
            if (res >= 1 && res <= kMaxMonitorInserts)
                showPluginMenuForSlot(res - 1, true);
        });
    }
} // namespace skelly
