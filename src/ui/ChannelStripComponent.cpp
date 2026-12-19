#include "ChannelStripComponent.h"

namespace skelly
{
    ChannelStripComponent::ClipLedButton::ClipLedButton() : juce::Button("Clear clip")
    {
        setTooltip("Peak overload indicator — click to clear");
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
    }

    void ChannelStripComponent::ClipLedButton::setClipped(bool c)
    {
        if (clipped != c) { clipped = c; repaint(); }
    }

    void ChannelStripComponent::ClipLedButton::paintButton(juce::Graphics& g, bool hover, bool)
    {
        const auto c = getLocalBounds().toFloat().getCentre();
        if (clipped)
        {
            g.setColour(palette::crimson.withAlpha(0.32f));
            g.fillEllipse(c.x - 4.8f, c.y - 4.8f, 9.6f, 9.6f);
            g.setColour(palette::crimson);
            g.fillEllipse(c.x - 2.6f, c.y - 2.6f, 5.2f, 5.2f);
        }
        else
        {
            // Larger machined unlit overload jewel bezel with tiny specular catchlight
            g.setColour(palette::bgBay.darker(0.35f));
            g.fillEllipse(c.x - 3.6f, c.y - 3.6f, 7.2f, 7.2f);
            g.setColour(palette::borderLight.withAlpha(hover ? 0.90f : 0.56f));
            g.drawEllipse(c.x - 3.6f, c.y - 3.6f, 7.2f, 7.2f, 0.75f);
            g.setColour(juce::Colours::white.withAlpha(0.14f));
            g.fillEllipse(c.x - 1.4f, c.y - 1.8f, 1.6f, 1.6f);
        }
    }

    ChannelStripComponent::CueFxButton::CueFxButton() : juce::Button("Cue FX")
    {
        setWantsKeyboardFocus(true);
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
        setTooltip("Per-channel Monitor FX (heard, never recorded)");
    }

    void ChannelStripComponent::CueFxButton::setCount(int n)
    {
        if (count != n) { count = n; repaint(); }
    }

    void ChannelStripComponent::CueFxButton::paintButton(juce::Graphics& g, bool hover, bool pressed)
    {
        auto r = getLocalBounds().toFloat().reduced(0.5f);
        if (pressed) r.translate(0.0f, 0.5f);

        // Recessed calm styling matching secondary FX depth so Print Inserts stay visually primary.
        g.setColour(hover ? palette::bgPanel.interpolatedWith(palette::iceCyan, 0.08f) : palette::bgBay.darker(0.18f));
        g.fillRoundedRectangle(r, 3.0f);
        if (count > 0)
        {
            g.setColour(palette::iceCyan.withAlpha(0.85f));
            g.fillRoundedRectangle(r.withWidth(2.6f).reduced(0.0f, 2.2f).translated(1.5f, 0.0f), 1.0f);
        }
        g.setColour(hover || hasKeyboardFocus(false) ? palette::iceCyan.withAlpha(0.82f)
                                                     : count > 0 ? palette::iceCyan.withAlpha(0.40f)
                                                                 : palette::borderDark.withAlpha(0.90f));
        g.drawRoundedRectangle(r, 3.0f, 0.8f);

        g.setFont(palette::print(10.0f, juce::Font::bold));
        g.setColour(count > 0 ? palette::iceCyan : hover ? palette::textPrimary : palette::textSecondary);
        g.drawText(count > 0 ? ("Cue FX  " + juce::String(count)) : "+  Cue FX",
                   getLocalBounds().reduced(8, 0), juce::Justification::centredLeft);
        if (count == 0)
        {
            g.setFont(palette::print(8.8f, juce::Font::bold));
            g.setColour(palette::textMuted.withAlpha(0.90f));
            g.drawText("HEARD ONLY", getLocalBounds().reduced(8, 0), juce::Justification::centredRight);
        }
    }

    ChannelStripComponent::ChannelStripComponent(AudioEngine& engineRef, int channelIndex)
        : engine(engineRef), chIndex(channelIndex)
    {
        auto& ch = engine.getChannel(chIndex);
        gainKnob.getProperties().set("skellyBipolar", true);
        gainKnob.setTooltip("Printed input gain (dB). Double-click for unity.");
        pan.setTooltip("Monitor pan only. Double-click to center.");
        fader.setTooltip("Monitor fader only. Double-click for unity.");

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
        gainKnob.onDragEnd = [this]() { engine.pushUndoSnapshot(); };
        gainKnob.setTitle("Input gain, channel " + juce::String(chIndex + 1));
        addAndMakeVisible(gainKnob);

        gainValueLabel.setComponentID("input-gain-" + juce::String(chIndex));
        gainValueLabel.setText("0.0 dB", juce::dontSendNotification);
        gainValueLabel.setJustificationType(juce::Justification::centred);
        gainValueLabel.setFont(palette::digits(11.5f, juce::Font::bold));
        addAndMakeVisible(gainValueLabel);

        inputMeter.setTitle("Input peak after trim and high-pass, before inserts");
        addAndMakeVisible(inputMeter);

        clipLed.onClick = [this]() { engine.getChannel(chIndex).clearClip(); clipLed.setClipped(false); };
        addAndMakeVisible(clipLed);

        hpf.setClickingTogglesState(true);
        hpf.setTitle("80 Hz input high-pass filter");
        hpf.setTooltip("80 Hz high-pass filter before print inserts");
        hpf.onClick = [this]() { engine.getChannel(chIndex).setHpfEnabled(hpf.getToggleState()); engine.pushUndoSnapshot(); };
        addAndMakeVisible(hpf);

        polarity.setClickingTogglesState(true);
        polarity.setTitle("Input polarity inversion");
        polarity.setTooltip("Invert input polarity (180 degrees)");
        polarity.onClick = [this]() { engine.getChannel(chIndex).setPhaseInverted(polarity.getToggleState()); engine.pushUndoSnapshot(); };
        addAndMakeVisible(polarity);

        mute.setClickingTogglesState(true);
        mute.setTitle("Mute this monitor channel");
        mute.setTooltip("Mute this channel in monitoring only");
        mute.onClick = [this]() { engine.getChannel(chIndex).setMute(mute.getToggleState()); engine.pushUndoSnapshot(); };
        addAndMakeVisible(mute);

        pan.setSliderStyle(juce::Slider::LinearHorizontal);
        pan.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        pan.setRange(-1.0, 1.0, 0.01);
        pan.setDoubleClickReturnValue(true, 0.0);
        pan.setTitle("Monitor pan, channel " + juce::String(chIndex + 1));
        pan.setValue(ch.getPan(), juce::dontSendNotification);
        pan.onValueChange = [this]()
        {
            engine.getChannel(chIndex).setPan(static_cast<float>(pan.getValue()));
            repaint(panHeader);
        };
        pan.onDragEnd = [this]() { engine.pushUndoSnapshot(); };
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

        latencyLabel.setText("", juce::dontSendNotification);
        latencyLabel.setJustificationType(juce::Justification::centredRight);
        latencyLabel.setFont(palette::print(10.0f, juce::Font::bold));
        addAndMakeVisible(latencyLabel);

        monitorButton.setComponentID("cue-monitor-" + juce::String(chIndex));
        monitorButton.setTooltip("Hear this input without changing the printed signal");
        monitorButton.setClickingTogglesState(true);
        monitorButton.setToggleState(ch.isMonitorEnabled(), juce::dontSendNotification);
        monitorButton.onClick = [this]()
        {
            engine.getChannel(chIndex).setMonitorEnabled(monitorButton.getToggleState());
            engine.pushUndoSnapshot();
        };
        addAndMakeVisible(monitorButton);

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
            faderValueLabel.setText(db <= -59.5f ? "-inf dB" : juce::String(db, 1) + " dB", juce::dontSendNotification);
        };
        fader.onDragEnd = [this]() { engine.pushUndoSnapshot(); };
        fader.setTitle("Monitor fader, channel " + juce::String(chIndex + 1));
        addAndMakeVisible(fader);

        faderMeter.setTitle("Cue peak after fader and pan");
        addAndMakeVisible(faderMeter);

        faderValueLabel.setComponentID("cue-fader-" + juce::String(chIndex));
        faderValueLabel.setText("0.0 dB", juce::dontSendNotification);
        faderValueLabel.setJustificationType(juce::Justification::centred);
        faderValueLabel.setFont(palette::digits(12.5f, juce::Font::bold));
        addAndMakeVisible(faderValueLabel);

        scribbleStrip.setText(ch.getName(), juce::dontSendNotification);
        scribbleStrip.setEditable(false, true, false);
        scribbleStrip.setTitle("Input label, channel " + juce::String(chIndex + 1));
        scribbleStrip.setTooltip("Double-click to rename this strip");
        lastStripName = ch.getName();
        scribbleStrip.setJustificationType(juce::Justification::centred);
        scribbleStrip.setFont(palette::print(13.0f, juce::Font::bold));
        scribbleStrip.onTextChange = [this]()
        {
            engine.getChannel(chIndex).setName(scribbleStrip.getText());
            engine.pushUndoSnapshot();
        };
        addAndMakeVisible(scribbleStrip);

        applyTheme();
        updatePrintRows();
    }

    void ChannelStripComponent::applyTheme()
    {
        const auto name = engine.getChannel(chIndex).getName();
        const auto tint = name.startsWithIgnoreCase("Line ") ? palette::iceCyan
                        : name.startsWithIgnoreCase("Mic ") ? palette::emerald
                        : palette::textSecondary;

        // Role-tinted phosphor OLED readouts matching the hardware console aesthetic
        const auto oledTint = tint.interpolatedWith(palette::textPrimary, 0.38f);
        gainValueLabel.setColour(juce::Label::textColourId, oledTint);
        gainValueLabel.setColour(juce::Label::backgroundColourId, juce::Colours::transparentBlack);
        faderValueLabel.setColour(juce::Label::backgroundColourId, juce::Colours::transparentBlack);
        faderValueLabel.setColour(juce::Label::textColourId, oledTint);

        // Etched dark scribble nameplate without loud 4-sided box outline
        scribbleStrip.setColour(juce::Label::backgroundColourId, palette::bgBay.brighter(0.05f));
        scribbleStrip.setColour(juce::Label::textColourId, palette::textPrimary);
        scribbleStrip.setColour(juce::Label::outlineColourId, palette::borderDark.withAlpha(0.75f));

        mute.setColour(juce::TextButton::textColourOnId, palette::crimson);
        mute.setColour(juce::TextButton::buttonOnColourId, palette::crimson.darker(0.55f));
        monitorButton.setColour(juce::TextButton::textColourOnId, tint);
        hpf.setColour(juce::TextButton::textColourOnId, palette::emerald);
        polarity.setColour(juce::TextButton::textColourOnId, palette::amber);

        fader.setColour(juce::Slider::trackColourId, tint);
        gainKnob.setColour(juce::Slider::rotarySliderFillColourId, tint);
        inputMeter.setTint(tint);
        faderMeter.setTint(tint);
        pan.setColour(juce::Slider::trackColourId, palette::iceCyan);
        monFxBadge.repaint();
        repaint();
    }

    void ChannelStripComponent::paint(juce::Graphics& g)
    {
        const auto body = getLocalBounds().toFloat().reduced(0.5f);
        SkellyLookAndFeel::drawRackPanel(g, body);
        if (auto* lf = dynamic_cast<SkellyLookAndFeel*>(&getLookAndFeel()))
            lf->drawHexScrew(g, body.getRight() - 12.0f, body.getY() + 12.0f, 6.0f);

        auto& ch = engine.getChannel(chIndex);
        const bool line = ch.getName().startsWithIgnoreCase("Line ");
        const bool mic = ch.getName().startsWithIgnoreCase("Mic ");
        const auto accent = line ? palette::iceCyan : mic ? palette::emerald : palette::textSecondary;

        // Subtle luminous top header strip matching Mic/Line role
        g.setColour(accent.withAlpha(0.60f));
        g.fillRoundedRectangle(12.0f, 2.5f, juce::jmax(10.0f, body.getWidth() - 36.0f), 1.6f, 0.8f);

        // Shared optical vertical centerline — NO vertical bar before Mic / Line; colored role label reads cleanly.
        const int hdrY = 7;
        const int hdrH = 23;
        g.setColour(palette::textPrimary);
        g.setFont(palette::digits(17.0f, juce::Font::bold));
        g.drawText(juce::String(chIndex + 1).paddedLeft('0', 2), 10, hdrY, 27, hdrH, juce::Justification::centredLeft);

        g.setFont(palette::print(11.5f, juce::Font::bold));
        g.setColour(accent);
        g.drawText(line ? "Line" : mic ? "Mic" : "Input", 37, hdrY, 44, hdrH, juce::Justification::centredLeft);

        if (!stripStatus.isEmpty())
        {
            g.setFont(palette::print(9.5f, juce::Font::bold));
            g.setColour(lastCueState == 2 ? palette::crimson : palette::textMuted);
            g.drawText(lastCueState == 2 ? "MUTED" : lastCueState == 0 ? "CUE OFF" : "",
                       stripStatus, juce::Justification::centredRight);
        }

        g.setColour(palette::edge.withAlpha(0.30f));
        g.drawHorizontalLine(32, 10.0f, body.getRight() - 10.0f);

        // Sunken phosphor OLED well behind the Trim dB readout
        if (!gainValueLabel.getBounds().isEmpty())
            SkellyLookAndFeel::drawOledWell(g, gainValueLabel.getBounds().toFloat().expanded(1.0f, 0.5f), accent);

        g.setFont(palette::print(10.0f, juce::Font::bold));
        g.setColour(palette::textMuted);
        g.drawFittedText("Trim", gainCaption, juce::Justification::centredLeft, 1, 0.65f);
        g.setFont(palette::print(9.5f, juce::Font::bold));
        g.drawText("Pre", preCaption, juce::Justification::centredLeft);

        // Dynamic hairline rules spanning cleanly to strip margins around MONITOR / CUE text
        if (!cueDivider.isEmpty())
        {
            const int cy = cueDivider.getCentreY();
            const float left = static_cast<float>(cueDivider.getX());
            const float right = static_cast<float>(cueDivider.getRight());
            const float mid = static_cast<float>(cueDivider.getCentreX());
            const float halfLabel = 41.0f;
            g.setColour(palette::edge.withAlpha(0.28f));
            if (mid - halfLabel > left + 2.0f)
                g.drawHorizontalLine(cy, left, mid - halfLabel);
            if (mid + halfLabel < right - 2.0f)
                g.drawHorizontalLine(cy, mid + halfLabel, right);
            g.setFont(palette::print(8.5f, juce::Font::bold));
            g.setColour(palette::iceCyan.withAlpha(0.80f));
            g.drawText("MONITOR / CUE", cueDivider, juce::Justification::centred);
        }

        if (!cueWell.isEmpty())
        {
            const auto well = cueWell.toFloat();
            juce::ColourGradient depth(palette::bgBay.darker(0.20f), well.getX(), well.getY(),
                                       palette::bgStrip.darker(0.14f), well.getX(), well.getBottom(), false);
            g.setGradientFill(depth);
            g.fillRoundedRectangle(well, 3.5f);
            g.setColour(palette::bgBay.withAlpha(0.85f));
            g.drawHorizontalLine(juce::roundToInt(well.getY()) + 1, well.getX() + 3.0f, well.getRight() - 3.0f);
        }

        g.setFont(palette::print(10.5f, juce::Font::bold));
        g.setColour(palette::textSecondary);
        g.drawText("Print inserts", printHeader, juce::Justification::centredLeft);

        if (!panHeader.isEmpty())
        {
            g.setFont(palette::print(10.0f, juce::Font::bold));
            g.setColour(palette::iceCyan);
            g.drawText(getHeight() < 400 ? "Pan" : "Cue pan", panHeader, juce::Justification::centredLeft);
            const auto value = juce::roundToInt(pan.getValue() * 100.0);
            const auto direction = value == 0 ? juce::String("C")
                : juce::String(value < 0 ? "L " : "R ") + juce::String(std::abs(value));
            g.setFont(palette::digits(10.0f, juce::Font::bold));
            g.setColour(palette::textSecondary);
            g.drawText(direction, panHeader, juce::Justification::centredRight);
        }

        // Subtle L / R end pips cleanly flanking the Cue pan track
        if (!panBounds.isEmpty())
        {
            g.setFont(palette::digits(8.5f, juce::Font::bold));
            g.setColour(palette::textMuted.withAlpha(0.78f));
            g.drawText("L", panBounds.getX() - 12, panBounds.getY(), 11, panBounds.getHeight(), juce::Justification::centred);
            g.drawText("R", panBounds.getRight() + 1, panBounds.getY(), 11, panBounds.getHeight(), juce::Justification::centred);
        }

        if (const auto loaded = ch.getLoadedPrintCount(); loaded > 0)
        {
            g.setFont(palette::digits(10.5f, juce::Font::bold));
            g.setColour(accent);
            g.drawText(juce::String(loaded) + "/8", printHeader, juce::Justification::centredRight);
        }

        if (faderScale.getHeight() > 76)
        {
            g.setFont(palette::digits(9.5f));
            constexpr float marks[] { 12.0f, 6.0f, 0.0f, -6.0f, -12.0f, -24.0f, -48.0f };
            const float fcx = static_cast<float>(fader.getBounds().getCentreX());

            // Dual-side precision SSL/UAD ladder ticks flanking the milled fader slot
            for (int tickDb = 12; tickDb >= -54; tickDb -= 3)
            {
                const int ty = fader.getY() + juce::roundToInt(fader.getPositionOfValue(static_cast<double>(tickDb)));
                const bool isMajor = (tickDb == 12 || tickDb == 6 || tickDb == 0 || tickDb == -6 || tickDb == -12 || tickDb == -24 || tickDb == -48);
                const float len = (tickDb == 0) ? 16.0f : isMajor ? 11.0f : 6.0f;
                const float gap = 9.0f;
                g.setColour(tickDb == 0 ? accent.withAlpha(0.75f)
                                        : palette::textMuted.withAlpha(isMajor ? 0.36f : 0.16f));
                g.drawHorizontalLine(ty, fcx - gap - len, fcx - gap);
                g.drawHorizontalLine(ty, fcx + gap, fcx + gap + len);
            }

            for (auto mark : marks)
            {
                const int y = fader.getY() + juce::roundToInt(fader.getPositionOfValue(mark));
                g.setColour(mark == 0.0f ? accent : palette::textMuted);
                const auto end = static_cast<float>(faderScale.getRight()) + 2.0f;
                g.drawHorizontalLine(y, end - (mark == 0.0f ? 6.0f : 3.0f), end);
                g.drawText((mark > 0 ? "+" : "") + juce::String(juce::roundToInt(mark)),
                           faderScale.getX(), y - 6, 19, 12, juce::Justification::centredRight);
            }
        }

        // Sunken phosphor OLED well behind the fader dB readout
        const auto fv = faderValueLabel.getBounds().toFloat();
        if (!fv.isEmpty())
            SkellyLookAndFeel::drawOledWell(g, fv.expanded(0.5f, 0.5f), accent);
    }

    void ChannelStripComponent::paintOverChildren(juce::Graphics& g)
    {
        auto& ch = engine.getChannel(chIndex);
        const bool line = ch.getName().startsWithIgnoreCase("Line ");
        const bool mic = ch.getName().startsWithIgnoreCase("Mic ");
        const auto accent = line ? palette::iceCyan : mic ? palette::emerald : palette::textSecondary;

        // Paint slim role end-caps ON TOP of scribbleStrip border so they render razor-sharp and unclipped
        const auto sb = scribbleStrip.getBounds().toFloat();
        if (!sb.isEmpty())
        {
            g.setColour(accent.withAlpha(0.88f));
            g.fillRoundedRectangle(sb.getX() + 1.0f, sb.getY() + 3.0f, 2.4f, sb.getHeight() - 6.0f, 1.0f);
            g.fillRoundedRectangle(sb.getRight() - 3.4f, sb.getY() + 3.0f, 2.4f, sb.getHeight() - 6.0f, 1.0f);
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
        auto r = getLocalBounds().reduced(9, 8);
        const bool compact = getHeight() < 400;
        r.removeFromTop(compact ? 29 : 31);

        auto gain = r.removeFromTop(compact ? 42 : 52);
        const int knob = compact ? 40 : 49;
        gainKnob.setBounds(gain.removeFromLeft(knob + 4).withSizeKeepingCentre(knob, knob));
        gain.removeFromLeft(5);
        gainCaption = gain.removeFromTop(18);
        gainValueLabel.setBounds(gainCaption.removeFromRight(compact ? 48 : 56).reduced(0, 1));
        gain.removeFromTop(3);
        hpf.setBounds(gain.removeFromLeft(juce::jmax(0, (gain.getWidth() - 4) / 2)).removeFromTop(20));
        gain.removeFromLeft(4);
        polarity.setBounds(gain.removeFromTop(20));
        hpf.setButtonText(compact ? "HPF" : "80 Hz");

        r.removeFromTop(compact ? 2 : 4);
        auto pre = r.removeFromTop(compact ? 12 : 14);
        preCaption = pre.removeFromLeft(26);
        clipLed.setBounds(pre.removeFromRight(13));
        pre.removeFromRight(3);
        inputMeter.setBounds(pre.reduced(0, 2));
        r.removeFromTop(compact ? 5 : 7);
        printHeader = r.removeFromTop(18);

        int count = 0;
        for (int i = 0; i < kMaxPrintInserts; ++i) if (visibleSlots & (1u << i)) ++count;
        const bool useBank = useCondensedFxBank(getHeight(), count);
        const bool useGrid = compact ? count == 2 : count > 5;
        fxBank.setVisible(useBank);
        if (useBank) fxBank.setBounds(r.removeFromTop(21));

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
                row = r.removeFromTop(compact ? 18 : 22);
                r.removeFromTop(3);
            }
            if (useGrid && entry % 2 == 0 && entry + 1 < count)
            {
                slot.setBounds(row.removeFromLeft((row.getWidth() - 4) / 2));
                row.removeFromLeft(4);
            }
            else slot.setBounds(row);
            ++entry;
        }

        latencyLabel.setBounds(r.removeFromTop(compact ? 10 : 14));
        if (!compact)
        {
            cueDivider = r.removeFromTop(12);
            r.removeFromTop(2);
        }
        else
        {
            cueDivider = {};
        }

        monFxBadge.setBounds(r.removeFromTop(compact ? 20 : 22));
        r.removeFromTop(compact ? 3 : 6);
        if (compact)
        {
            panHeader = r.removeFromTop(18);
            pan.setBounds(panHeader.withTrimmedLeft(28).withTrimmedRight(31));
            panBounds = {};
        }
        else
        {
            panHeader = r.removeFromTop(15);
            auto panRow = r.removeFromTop(18);
            panBounds = panRow.reduced(12, 0);
            pan.setBounds(panBounds);
        }
        r.removeFromTop(compact ? 3 : 5);

        scribbleStrip.setBounds(r.removeFromBottom(24));
        r.removeFromBottom(4);
        auto monitors = r.removeFromBottom(23);
        mute.setBounds(monitors.removeFromRight(juce::jmin(46, monitors.getWidth() / 3 + 8)));
        mute.setButtonText("Mute");
        monitors.removeFromRight(4);
        monitorButton.setBounds(monitors);
        monitorButton.setButtonText("Listen");
        r.removeFromBottom(4);
        faderValueLabel.setBounds(r.removeFromBottom(18));
        r.removeFromBottom(4);

        cueWell = r.expanded(2, 1);
        r.removeFromLeft(2);
        faderScale = r.removeFromLeft(r.getHeight() > 95 ? 24 : 0).reduced(0, 9);
        faderMeter.setBounds(r.removeFromRight(14).reduced(0, 4));
        r.removeFromRight(5);
        fader.setBounds(r);

        stripStatus = getWidth() > 162 ? juce::Rectangle<int>(82, 7, getWidth() - 102, 23)
                                       : juce::Rectangle<int>();
        applyTheme();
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

        const auto newGainText = juce::String(gainKnob.getValue(), 1) + " dB";
        if (gainValueLabel.getText() != newGainText)
            gainValueLabel.setText(newGainText, juce::dontSendNotification);

        const auto faderDb = fader.getValue();
        const auto newFaderText = faderDb <= -59.5 ? juce::String("-inf dB") : juce::String(faderDb, 1) + " dB";
        if (faderValueLabel.getText() != newFaderText)
            faderValueLabel.setText(newFaderText, juce::dontSendNotification);

        const bool monOn = ch.isMonitorEnabled();
        if (monitorButton.getToggleState() != monOn)
            monitorButton.setToggleState(monOn, juce::dontSendNotification);
        if (engine.isAudioRunning())
        {
            inputMeter.setLevelLinear(ch.getInputPeakLinear());
            clipLed.setClipped(ch.hasClipped());
        }
        else
        {
            inputMeter.clear();
            clipLed.setClipped(false);
        }
        if (engine.isAudioRunning() && monOn && !ch.isMute())
            faderMeter.setLevelLinear(ch.getFaderPeakLinear());
        else faderMeter.clear();

        const int cueState = ch.isMute() ? 2 : monOn ? 1 : 0;
        if (lastCueState != cueState) { lastCueState = cueState; repaint(stripStatus); }
        const auto bankText = "PRINT FX BANK  " + juce::String(ch.getLoadedPrintCount()) + "/8";
        if (fxBank.getButtonText() != bankText)
            fxBank.setButtonText(bankText);

        for (int i = 0; i < kMaxPrintInserts; ++i)
        {
            const auto& slot = ch.getPrintSlot(i);
            printSlotButtons[static_cast<size_t>(i)].updateState(
                slot.getDisplayName(), slot.isLoaded(), slot.bypassed.load());
        }

        const double latMs = ch.getTotalPrintLatencyMs();
        const auto newLatText = latMs > 0.05 ? ("+" + juce::String(latMs, 1) + " ms print") : juce::String();
        const auto newLatCol = latMs > 0.05 ? palette::amber : palette::textMuted;
        if (latencyLabel.getText() != newLatText)
            latencyLabel.setText(newLatText, juce::dontSendNotification);
        if (latencyLabel.findColour(juce::Label::textColourId) != newLatCol)
            latencyLabel.setColour(juce::Label::textColourId, newLatCol);

        monFxBadge.setCount(ch.getLoadedMonitorCount());

        if (!scribbleStrip.isBeingEdited())
        {
            const auto name = ch.getName();
            if (lastStripName != name)
            {
                lastStripName = name;
                scribbleStrip.setText(name, juce::dontSendNotification);
                resized();
                repaint();
            }
        }

        if (hpf.getToggleState() != ch.isHpfEnabled())
            hpf.setToggleState(ch.isHpfEnabled(), juce::dontSendNotification);
        if (polarity.getToggleState() != ch.isPhaseInverted())
            polarity.setToggleState(ch.isPhaseInverted(), juce::dontSendNotification);
        if (mute.getToggleState() != ch.isMute())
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
            menu.addItem(99, "Scan Plugins...", !engine.isScanningPlugins());
        }
        else
        {
            juce::PopupMenu loadSub;
            for (int i = 0; i < types.size(); ++i)
                loadSub.addItem(1000 + i, types[i].name + "  (" + types[i].manufacturerName + ")");
            menu.addSubMenu("Load Plugin...", loadSub);
        }

        const auto options = isMonitorSlot ? juce::PopupMenu::Options().withTargetComponent(monFxBadge)
            : fxBank.isVisible() ? juce::PopupMenu::Options().withTargetComponent(fxBank)
            : juce::PopupMenu::Options().withTargetComponent(printSlotButtons[static_cast<size_t>(slotIdx)]);
        const auto self = juce::Component::SafePointer<ChannelStripComponent>(this);
        menu.showMenuAsync(options, [self, slotIdx, isMonitorSlot, types](int res)
        {
            if (self == nullptr) return;
            auto& chRef   = self->engine.getChannel(self->chIndex);
            auto& slotRef = isMonitorSlot ? chRef.getMonitorSlot(slotIdx) : chRef.getPrintSlot(slotIdx);

            if (res == 1) chRef.openPluginEditor(slotRef);
            else if (res == 2)
            {
                if (isMonitorSlot) chRef.setMonitorBypassed(slotIdx, !slotRef.bypassed.load());
                else               chRef.setPrintBypassed(slotIdx, !slotRef.bypassed.load());
            }
            else if (res == 3)
            {
                if (isMonitorSlot) self->engine.removeMonitorPlugin(self->chIndex, slotIdx);
                else               self->engine.removePrintPlugin(self->chIndex, slotIdx);
            }
            else if (res == 99)
            {
                self->engine.scanVst3Plugins();
            }
            else if (res >= 1000)
            {
                const int idx = res - 1000;
                if (idx >= 0 && idx < types.size())
                {
                    if (isMonitorSlot) self->engine.loadMonitorPlugin(self->chIndex, slotIdx, types[idx]);
                    else               self->engine.loadPrintPlugin(self->chIndex, slotIdx, types[idx]);
                }
            }
        });
    }

    void ChannelStripComponent::showPrintFxBank()
    {
        juce::PopupMenu menu;
        menu.addSectionHeader("PRINT INSERTS");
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
        const auto self = juce::Component::SafePointer<ChannelStripComponent>(this);
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(monFxBadge), [self](int res)
        {
            if (self != nullptr && res >= 1 && res <= kMaxMonitorInserts)
                self->showPluginMenuForSlot(res - 1, true);
        });
    }
} // namespace skelly
