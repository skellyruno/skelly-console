#include "MasterSectionComponent.h"

namespace skelly
{
    MasterSectionComponent::MasterSectionComponent(AudioEngine& engineRef) : engine(engineRef)
    {
        dawStatusLabel.setText("Offline", juce::dontSendNotification);
        dawStatusLabel.setFont(palette::print(10.0f, juce::Font::bold));
        dawStatusLabel.setColour(juce::Label::backgroundColourId, juce::Colours::transparentBlack);
        dawStatusLabel.setJustificationType(juce::Justification::centredRight);
        addAndMakeVisible(dawStatusLabel);

        for (int i = 0; i < kMaxGlobalMonitorFx; ++i)
        {
            auto& s = globalFxSlots[static_cast<size_t>(i)];
            s.setTitle("Global monitor effect " + juce::String(i + 1));
            s.slotNumber = i + 1;
            s.emptyCaption = "+  Room FX";
            s.onLeftClick = [this, i]()
            {
                if (engine.getGlobalMonitorSlot(i).isLoaded())
                    engine.openGlobalPluginEditor(i);
                else
                    showGlobalPluginMenu(i);
            };
            s.onRightClick = [this, i]() { showGlobalPluginMenu(i); };
            addAndMakeVisible(s);
        }

        globalDelayLabel.setText("Monitor only", juce::dontSendNotification);
        globalDelayLabel.setFont(palette::print(9.5f, juce::Font::bold));
        addAndMakeVisible(globalDelayLabel);

        bypassButton.setClickingTogglesState(true);
        bypassButton.setTooltip("Bypass every room calibration effect");
        bypassButton.onClick = [this]() { engine.setGlobalFxBypassed(bypassButton.getToggleState()); engine.pushUndoSnapshot(); };
        addAndMakeVisible(bypassButton);

        routingBox.setText("Stereo L/R", juce::dontSendNotification);
        routingBox.setFont(palette::print(11.0f, juce::Font::bold));
        routingBox.setBorderSize(juce::BorderSize<int>(0, 8, 0, 8));
        routingBox.setJustificationType(juce::Justification::centred);
        routingBox.setTooltip("Fixed stereo pair. Configure the device outputs in Setup.");
        addAndMakeVisible(routingBox);

        peakReadout.setComponentID("monitor-peak");
        peakReadout.setText(juce::String::fromUTF8("\xe2\x80\x94"), juce::dontSendNotification);
        peakReadout.setFont(palette::digits(26.0f, juce::Font::bold));
        peakReadout.setJustificationType(juce::Justification::centredLeft);
        addAndMakeVisible(peakReadout);

        for (auto* readout : { &leftReadout, &rightReadout, &ceilingReadout })
        {
            readout->setFont(palette::digits(11.0f, juce::Font::plain));
            readout->setJustificationType(juce::Justification::centredLeft);
            addChildComponent(*readout);
        }
        ceilingReadout.setFont(palette::print(9.0f, juce::Font::bold));
        ceilingReadout.setJustificationType(juce::Justification::centred);
        leftReadout.setTitle("Left live sample peak in dBFS");
        rightReadout.setTitle("Right live sample peak in dBFS");
        ceilingReadout.setTitle("Output level limit indicator");
        outMeterL.setTitle("Left output sample peak");
        outMeterR.setTitle("Right output sample peak");
        addAndMakeVisible(outMeterL);
        addAndMakeVisible(outMeterR);

        levelKnob.setSliderStyle(juce::Slider::RotaryVerticalDrag);
        levelKnob.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        levelKnob.setRange(-60.0, 12.0, 0.1);
        levelKnob.setSkewFactorFromMidPoint(-12.0);
        levelKnob.setValue(0.0, juce::dontSendNotification);
        levelKnob.setDoubleClickReturnValue(true, 0.0);
        levelKnob.onValueChange = [this]()
        {
            const float db = static_cast<float>(levelKnob.getValue());
            engine.setOutputLevelDb(db);
            levelValueLabel.setText(db <= -59.5f ? "-inf dB" : juce::String(db, 1) + " dB", juce::dontSendNotification);
        };
        levelKnob.onDragEnd = [this]() { engine.pushUndoSnapshot(); };
        levelKnob.setTitle("Monitor output level");
        levelKnob.getProperties().set("skellyMasterWheel", true);
        levelKnob.setTooltip("Monitor output level. Double-click for unity.");
        addAndMakeVisible(levelKnob);

        levelValueLabel.setComponentID("monitor-level");
        levelValueLabel.setText("0.0 dB", juce::dontSendNotification);
        levelValueLabel.setJustificationType(juce::Justification::centred);
        levelValueLabel.setFont(palette::digits(12.5f, juce::Font::bold));
        addAndMakeVisible(levelValueLabel);

        monoButton.setClickingTogglesState(true);
        monoButton.setTooltip("Sum the monitor output to mono");
        monoButton.onClick = [this]() { engine.setMono(monoButton.getToggleState()); engine.pushUndoSnapshot(); };
        addAndMakeVisible(monoButton);

        dimButton.setClickingTogglesState(true);
        dimButton.setTooltip("Temporarily lower the monitor output by 20 dB");
        dimButton.onClick = [this]() { engine.setDim(dimButton.getToggleState()); engine.pushUndoSnapshot(); };
        addAndMakeVisible(dimButton);

        muteButton.setClickingTogglesState(true);
        muteButton.setComponentID("monitor-mute");
        muteButton.setTooltip("Mute the monitor output only");
        muteButton.onClick = [this]() { engine.setMute(muteButton.getToggleState()); engine.pushUndoSnapshot(); };
        addAndMakeVisible(muteButton);

        applyTheme();
        updateMonitorRows();
    }

    void MasterSectionComponent::applyTheme()
    {
        dawStatusLabel.setColour(juce::Label::textColourId, palette::textMuted);
        globalDelayLabel.setColour(juce::Label::textColourId, palette::textMuted);
        bypassButton.setColour(juce::TextButton::textColourOnId, palette::amber);
        routingBox.setColour(juce::Label::backgroundColourId, juce::Colours::transparentBlack);
        routingBox.setColour(juce::Label::textColourId, palette::textPrimary);
        routingBox.setColour(juce::Label::outlineColourId, juce::Colours::transparentBlack);

        peakReadout.setColour(juce::Label::textColourId, palette::textPrimary);
        for (auto* readout : { &leftReadout, &rightReadout })
            readout->setColour(juce::Label::textColourId, palette::textSecondary);

        outMeterL.setTint(palette::emerald);
        outMeterR.setTint(palette::emerald);
        levelKnob.setColour(juce::Slider::rotarySliderFillColourId, palette::emerald);
        levelValueLabel.setColour(juce::Label::backgroundColourId, juce::Colours::transparentBlack);
        levelValueLabel.setColour(juce::Label::textColourId, palette::iceCyan.interpolatedWith(palette::textPrimary, 0.35f));

        monoButton.setColour(juce::TextButton::textColourOnId, palette::iceCyan);
        dimButton.setColour(juce::TextButton::textColourOnId, palette::amber);
        muteButton.setColour(juce::TextButton::textColourOnId, palette::crimson);
        muteButton.setColour(juce::TextButton::buttonOnColourId, palette::crimson.darker(0.35f));

        for (auto& s : globalFxSlots)
            s.repaint();
        repaint();
    }

    void MasterSectionComponent::paint(juce::Graphics& g)
    {
        const auto body = getLocalBounds().toFloat().reduced(0.5f);
        SkellyLookAndFeel::drawRackPanel(g, body);
        if (auto* lf = dynamic_cast<SkellyLookAndFeel*>(&getLookAndFeel()))
            lf->drawHexScrew(g, body.getRight() - 12.0f, body.getY() + 12.0f, 6.0f);

        // Luminous top accent rail marking the Master Monitor module
        g.setColour(palette::iceCyan.withAlpha(0.58f));
        g.fillRoundedRectangle(10.0f, 2.6f, juce::jmax(10.0f, body.getWidth() - 34.0f), 1.6f, 0.8f);

        g.setColour(palette::textPrimary);
        g.setFont(palette::print(16.0f, juce::Font::bold));
        g.drawText("Monitor", 11, 7, 86, 23, juce::Justification::centredLeft);

        // Compact status LED dynamically anchored 7px left of the actual status text width
        const auto statusBounds = dawStatusLabel.getBounds().toFloat();
        if (!statusBounds.isEmpty())
        {
            const bool running = engine.isAudioRunning();
            const bool muted = engine.isMute();
            const auto dotCol = muted ? palette::crimson
                              : !running ? palette::textMuted.withAlpha(0.55f)
                              : engine.isDawConnected() ? palette::emerald
                              : engine.isSimulatedMode() ? palette::iceCyan
                              : palette::emerald;
            const juce::Font sf(palette::print(10.0f, juce::Font::bold));
            const float textW = juce::GlyphArrangement::getStringWidth(sf, dawStatusLabel.getText());
            const float dx = statusBounds.getRight() - textW - 9.0f;
            const float dy = statusBounds.getCentreY();
            if (running || muted)
            {
                g.setColour(dotCol.withAlpha(0.24f));
                g.fillEllipse(dx - 5.0f, dy - 5.0f, 10.0f, 10.0f);
            }
            g.setColour(dotCol);
            g.fillEllipse(dx - 2.3f, dy - 2.3f, 4.6f, 4.6f);
        }

        g.setColour(palette::edge.withAlpha(0.28f));
        g.drawHorizontalLine(32, 10.0f, body.getRight() - 10.0f);

        // Diagonal curved-instrument-glass reflection across the Sample Peak OLED screen
        SkellyLookAndFeel::drawGlass(g, peakBay.toFloat(), true, true);

        g.setColour(palette::textSecondary);
        g.setFont(palette::print(10.0f, juce::Font::bold));
        g.drawText("Calibration FX", fxHeader, juce::Justification::centredLeft);
        g.drawText("Output pair", routingHeader, juce::Justification::centredLeft);
        g.drawText("Monitor level", outputHeader, juce::Justification::centredLeft);

        // Recessed beveled glass well around Stereo L/R / Mono to L/R
        if (!routingBox.getBounds().isEmpty())
            SkellyLookAndFeel::drawGlass(g, routingBox.getBounds().toFloat(), false);

        // Sunken phosphor OLED well behind the centered Monitor level readout
        if (!levelValueLabel.getBounds().isEmpty())
            SkellyLookAndFeel::drawOledWell(g, levelValueLabel.getBounds().toFloat().expanded(0.5f, 0.5f), palette::iceCyan);

        // Hugging -60 / +12 scale labels positioned cleanly outside the glowing arc halo
        if (levelPlate.getHeight() >= 76)
        {
            const float knobCx = static_cast<float>(levelKnob.getBounds().getCentreX());
            const float knobR = static_cast<float>(levelKnob.getWidth()) * 0.44f;
            const int y = levelKnob.getBottom() - 14;
            g.setFont(palette::digits(9.0f));
            g.setColour(palette::textMuted);
            g.drawText("-60", juce::roundToInt(knobCx - knobR - 25.0f), y, 28, 12, juce::Justification::centredRight);
            g.drawText("+12", juce::roundToInt(knobCx + knobR - 3.0f), y, 28, 12, juce::Justification::centredLeft);
        }

        if (peakBay.getHeight() >= 30)
        {
            g.setColour(palette::textSecondary);
            g.setFont(palette::print(10.0f, juce::Font::bold));
            g.drawText("Sample peak", peakBay.withTrimmedLeft(11).withTrimmedTop(6).withHeight(16), juce::Justification::centredLeft);

            // Snug dBFS caption tucked right beneath the peak figure
            if (peakBay.getHeight() > 64)
            {
                g.setFont(palette::digits(9.0f, juce::Font::bold));
                g.setColour(palette::textMuted);
                g.drawText("dBFS", peakReadout.getX() + 1, peakReadout.getBottom() - 5, 48, 12, juce::Justification::centredLeft);
            }

            if (leftReadout.isVisible())
            {
                const auto y = leftReadout.getY() - 6;
                g.setColour(palette::borderDark.withAlpha(0.85f));
                g.drawHorizontalLine(y, static_cast<float>(leftReadout.getX()),
                                     static_cast<float>(leftReadout.getRight() - 2));
            }

            // Crisp pill badge aligned to bottom-left of the Sample peak column
            if (ceilingReadout.isVisible() && ceilingReadout.getText().isNotEmpty())
            {
                const auto badge = ceilingReadout.getBounds().toFloat();
                const auto txt = ceilingReadout.getText();
                const bool alert = (txt == "FULL SCALE" || txt == "MUTED");
                const auto badgeCol = alert ? palette::crimson : palette::textMuted;
                g.setColour(badgeCol.withAlpha(alert ? 0.16f : 0.10f));
                g.fillRoundedRectangle(badge, 3.0f);
                g.setColour(badgeCol.withAlpha(alert ? 0.58f : 0.28f));
                g.drawRoundedRectangle(badge, 3.0f, 0.7f);
            }

            g.setFont(palette::digits(9.5f));
            for (auto* meter : { &outMeterL, &outMeterR })
            {
                g.setColour(palette::textSecondary);
                g.drawText(meter == &outMeterL ? "L" : "R", meter->getX(), meter->getY() - 14,
                           meter->getWidth(), 13, juce::Justification::centred);
            }
            if (outMeterL.getHeight() > 100)
            {
                // Align 0 dB and -60 dB ticks precisely to the centers of the top/bottom LED segments
                const float meterH = static_cast<float>(outMeterL.getHeight());
                const float segH = meterH / 30.0f;
                const float topY = static_cast<float>(outMeterL.getY()) + segH * 0.5f;
                const float botY = static_cast<float>(outMeterL.getBottom()) - segH * 0.5f;
                for (int db : { 0, -12, -24, -36, -48, -60 })
                {
                    const float t = static_cast<float>(-db) / 60.0f;
                    const int y = juce::roundToInt(topY + t * (botY - topY));
                    g.setColour(db == 0 ? palette::amber : palette::textMuted);
                    g.drawText(juce::String(db), outMeterL.getX() - 29, y - 6, 22, 12, juce::Justification::centredRight);
                    g.drawHorizontalLine(y, static_cast<float>(outMeterL.getX() - 5), static_cast<float>(outMeterL.getX() - 1));
                }
            }
        }
    }

    void MasterSectionComponent::updateMonitorRows()
    {
        unsigned mask = 0;
        int firstEmpty = -1;
        for (int i = 0; i < kMaxGlobalMonitorFx; ++i)
        {
            if (engine.getGlobalMonitorSlot(i).isLoaded()) mask |= (1u << i);
            else if (firstEmpty < 0) firstEmpty = i;
        }
        if (firstEmpty >= 0) mask |= (1u << firstEmpty);
        if (visibleSlots == mask) return;
        visibleSlots = mask;
        resized();
        repaint();
    }

    void MasterSectionComponent::resized()
    {
        auto r = getLocalBounds().reduced(10, 8);
        const bool compact = getHeight() < 400;

        auto header = r.removeFromTop(24);
        dawStatusLabel.setBounds(header.removeFromRight(92).withTrimmedRight(18));
        r.removeFromTop(6);

        routingHeader = r.removeFromTop(15);
        routingBox.setBounds(r.removeFromTop(compact ? 21 : 24));
        r.removeFromTop(7);

        auto fx = r.removeFromTop(20);
        bypassButton.setBounds(fx.removeFromRight(62));
        fxHeader = fx;
        r.removeFromTop(6);

        const bool fxGrid = compact && (visibleSlots & (visibleSlots - 1u)) != 0;
        int tile = 0;
        juce::Rectangle<int> row;
        for (int i = 0; i < kMaxGlobalMonitorFx; ++i)
        {
            auto& slot = globalFxSlots[static_cast<size_t>(i)];
            const bool show = (visibleSlots & (1u << i)) != 0;
            slot.setVisible(show);
            if (show)
            {
                if (!fxGrid || tile % 2 == 0)
                {
                    row = r.removeFromTop(compact ? 18 : 22);
                    r.removeFromTop(3);
                }
                if (fxGrid && tile % 2 == 0)
                {
                    slot.setBounds(row.removeFromLeft((row.getWidth() - 4) / 2));
                    row.removeFromLeft(4);
                }
                else slot.setBounds(row);
                ++tile;
            }
        }
        globalDelayLabel.setBounds(r.removeFromTop(15));
        r.removeFromTop(5);

        auto buttons = r.removeFromBottom(26);
        const int bw = (buttons.getWidth() - 8) / 3;
        monoButton.setBounds(buttons.removeFromLeft(bw));
        buttons.removeFromLeft(4);
        dimButton.setBounds(buttons.removeFromLeft(bw));
        buttons.removeFromLeft(4);
        muteButton.setBounds(buttons);
        r.removeFromBottom(7);

        auto outputControl = r.removeFromBottom(compact ? 70 : 126);
        outputHeader = outputControl.removeFromTop(16);
        if (compact)
        {
            levelValueLabel.setBounds(outputHeader.removeFromRight(62));
            const int knob = juce::jmin(48, outputControl.getHeight());
            levelPlate = outputControl;
            levelKnob.setBounds(outputControl.withSizeKeepingCentre(knob, knob));
        }
        else
        {
            auto readoutRow = outputControl.removeFromBottom(20);
            levelValueLabel.setBounds(readoutRow.withSizeKeepingCentre(74, 18));
            outputControl.removeFromBottom(2);
            const int knob = juce::jmin(84, outputControl.getHeight());
            levelPlate = outputControl;
            levelKnob.setBounds(outputControl.withSizeKeepingCentre(knob, knob));
        }
        r.removeFromBottom(6);

        peakBay = r;
        auto meter = r.reduced(10, 10).withTrimmedTop(16);
        auto segments = meter.removeFromRight(40);
        outMeterL.setBounds(segments.removeFromLeft(17));
        segments.removeFromLeft(6);
        outMeterR.setBounds(segments);
        const auto display = meter.withTrimmedRight(32);
        const bool enoughSpace = peakBay.getHeight() >= 126;
        for (auto* readout : { &leftReadout, &rightReadout, &ceilingReadout })
            readout->setVisible(enoughSpace);
        if (enoughSpace)
        {
            peakReadout.setBounds(display.withHeight(28));
            leftReadout.setBounds(display.withTrimmedTop(54).withHeight(17));
            rightReadout.setBounds(display.withTrimmedTop(72).withHeight(17));
            ceilingReadout.setBounds(display.getX(), outMeterL.getBottom() - 18, juce::jmin(76, display.getWidth()), 17);
        }
        else
        {
            // Center peak readout vertically in compact views so it never floats orphaned at top
            peakReadout.setBounds(display.withSizeKeepingCentre(display.getWidth(), 26).translated(0, -5));
        }
    }

    void MasterSectionComponent::refreshTelemetry()
    {
        if (!levelKnob.isMouseButtonDown())
            levelKnob.setValue(engine.getOutputLevelDb(), juce::dontSendNotification);
        const auto db = levelKnob.getValue();
        const auto nextLvl = db <= -59.5 ? juce::String("-inf dB") : juce::String(db, 1) + " dB";
        if (levelValueLabel.getText() != nextLvl)
            levelValueLabel.setText(nextLvl, juce::dontSendNotification);

        if (bypassButton.getToggleState() != engine.isGlobalFxBypassed())
            bypassButton.setToggleState(engine.isGlobalFxBypassed(), juce::dontSendNotification);
        if (monoButton.getToggleState() != engine.isMono())
            monoButton.setToggleState(engine.isMono(), juce::dontSendNotification);
        if (dimButton.getToggleState() != engine.isDim())
            dimButton.setToggleState(engine.isDim(), juce::dontSendNotification);
        if (muteButton.getToggleState() != engine.isMute())
            muteButton.setToggleState(engine.isMute(), juce::dontSendNotification);

        const bool running = engine.isAudioRunning();
        const float left = running ? engine.getOutputPeakL() : 0.0f;
        const float right = running ? engine.getOutputPeakR() : 0.0f;
        if (running) { outMeterL.setLevelLinear(left); outMeterR.setLevelLinear(right); }
        else { outMeterL.clear(); outMeterR.clear(); }

        const float peak = juce::jmax(left, right);
        const auto pkCol = !running ? palette::textMuted : peak >= 1.0f ? palette::crimson : palette::textPrimary;
        const auto pkText = !running ? juce::String::fromUTF8("\xe2\x80\x94")
                          : peak <= 0.0001f ? juce::String("-inf")
                          : juce::String(juce::Decibels::gainToDecibels(peak), 1);
        if (peakReadout.findColour(juce::Label::textColourId) != pkCol)
            peakReadout.setColour(juce::Label::textColourId, pkCol);
        if (peakReadout.getText() != pkText)
            peakReadout.setText(pkText, juce::dontSendNotification);

        const auto format = [running](float value)
        {
            return !running ? juce::String::fromUTF8("\xe2\x80\x94")
                 : value <= 0.0001f ? juce::String("-inf")
                 : juce::String(juce::Decibels::gainToDecibels(value), 1);
        };
        const auto nextL = "L   " + format(left);
        const auto nextR = "R   " + format(right);
        if (leftReadout.getText() != nextL) leftReadout.setText(nextL, juce::dontSendNotification);
        if (rightReadout.getText() != nextR) rightReadout.setText(nextR, juce::dontSendNotification);

        const auto prevBadge = ceilingReadout.getText();
        const juce::String newBadge = engine.isMute() ? "MUTED"
            : !running ? "AUDIO OFF"
            : peak >= 1.0f ? "FULL SCALE"
            : "";
        if (prevBadge != newBadge)
        {
            ceilingReadout.setText(newBadge, juce::dontSendNotification);
            const bool isAlert = (newBadge == "MUTED" || newBadge == "FULL SCALE");
            ceilingReadout.setColour(juce::Label::textColourId, isAlert ? palette::crimson : palette::textMuted);
            repaint(peakBay);
        }

        const auto nextRoute = engine.isMono() ? juce::String("Mono to L/R") : juce::String("Stereo L/R");
        if (routingBox.getText() != nextRoute)
            routingBox.setText(nextRoute, juce::dontSendNotification);
        updateMonitorRows();

        const auto prevStatus = dawStatusLabel.getText();
        const juce::String nextStatus = !running ? "Offline"
            : engine.isDawConnected() ? "DAW link"
            : engine.isSimulatedMode() ? "Fixture"
            : "Active";
        const auto nextStatusCol = !running ? palette::textMuted
            : engine.isDawConnected() ? palette::emerald
            : engine.isSimulatedMode() ? palette::iceCyan
            : palette::emerald;
        if (prevStatus != nextStatus)
        {
            dawStatusLabel.setText(nextStatus, juce::dontSendNotification);
            dawStatusLabel.setColour(juce::Label::textColourId, nextStatusCol);
            repaint(0, 0, getWidth(), 34);
        }

        for (int i = 0; i < kMaxGlobalMonitorFx; ++i)
        {
            const auto& slot = engine.getGlobalMonitorSlot(i);
            globalFxSlots[static_cast<size_t>(i)].updateState(
                slot.getDisplayName(), slot.isLoaded(), slot.bypassed.load());
        }

        const double ms = engine.getGlobalMonitorLatencyMs();
        const bool canBypass = (visibleSlots != 1u || engine.getGlobalMonitorSlot(0).isLoaded()
                                || engine.isGlobalFxBypassed());
        if (bypassButton.isEnabled() != canBypass)
            bypassButton.setEnabled(canBypass);
        const auto delayCol = ms > 0.05 ? palette::amber : palette::textMuted;
        const auto delayTxt = ms > 0.05 ? ("Monitor only  |  +" + juce::String(ms, 1) + " ms")
                                        : juce::String("Monitor only");
        if (globalDelayLabel.findColour(juce::Label::textColourId) != delayCol)
            globalDelayLabel.setColour(juce::Label::textColourId, delayCol);
        if (globalDelayLabel.getText() != delayTxt)
            globalDelayLabel.setText(delayTxt, juce::dontSendNotification);
    }

    void MasterSectionComponent::showGlobalPluginMenu(int slotIdx)
    {
        juce::PopupMenu menu;
        auto& slot = engine.getGlobalMonitorSlot(slotIdx);
        if (slot.isLoaded())
        {
            menu.addItem(1, "Open Plugin UI");
            menu.addItem(2, slot.bypassed.load() ? "Enable" : "Bypass");
            menu.addItem(3, "Remove");
            menu.addSeparator();
        }

        const auto types = engine.getKnownPlugins().getTypes();
        if (types.isEmpty())
            menu.addItem(99, "Scan Plugins...", !engine.isScanningPlugins());
        else
        {
            juce::PopupMenu sub;
            for (int i = 0; i < types.size(); ++i)
                sub.addItem(1000 + i, types[i].name);
            menu.addSubMenu("Load Room / Monitor Plugin...", sub);
        }

        const auto self = juce::Component::SafePointer<MasterSectionComponent>(this);
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(globalFxSlots[static_cast<size_t>(slotIdx)]),
                           [self, slotIdx, types](int res)
        {
            if (self == nullptr) return;
            if (res == 1) self->engine.openGlobalPluginEditor(slotIdx);
            else if (res == 2)
            {
                auto& s = self->engine.getGlobalMonitorSlot(slotIdx);
                s.bypassed.store(!s.bypassed.load());
            }
            else if (res == 3) self->engine.removeGlobalMonitorPlugin(slotIdx);
            else if (res == 99) self->engine.scanVst3Plugins();
            else if (res >= 1000)
            {
                const int idx = res - 1000;
                if (idx >= 0 && idx < types.size())
                    self->engine.loadGlobalMonitorPlugin(slotIdx, types[idx]);
            }
        });
    }
} // namespace skelly
