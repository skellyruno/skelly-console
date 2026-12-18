#include "MasterSectionComponent.h"

namespace skelly
{
    MasterSectionComponent::MasterSectionComponent(AudioEngine& engineRef) : engine(engineRef)
    {
        dawStatusLabel.setText("INPUT OFF  |  USE SETUP", juce::dontSendNotification);
        dawStatusLabel.setJustificationType(juce::Justification::centredLeft);
        dawStatusLabel.setFont(juce::FontOptions(10.5f, juce::Font::bold));
        dawStatusLabel.setColour(juce::Label::backgroundColourId, palette::bgBay);
        dawStatusLabel.setColour(juce::Label::textColourId, palette::textSecondary);
        dawStatusLabel.setJustificationType(juce::Justification::centred);
        addAndMakeVisible(dawStatusLabel);

        for (int i = 0; i < kMaxGlobalMonitorFx; ++i)
        {
            auto& s = globalFxSlots[static_cast<size_t>(i)];
            s.setTitle("Global monitor effect " + juce::String(i + 1));
            s.slotNumber = i + 1;
            s.emptyCaption = "+ ROOM FX";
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

        globalDelayLabel.setText("HEARD, NOT RECORDED   NO DELAY", juce::dontSendNotification);
        globalDelayLabel.setFont(juce::FontOptions(9.5f, juce::Font::bold));
        globalDelayLabel.setColour(juce::Label::textColourId, palette::textMuted);
        addAndMakeVisible(globalDelayLabel);

        bypassButton.setClickingTogglesState(true);
        bypassButton.setTooltip("Bypass every room calibration effect");
        bypassButton.setColour(juce::TextButton::textColourOnId, palette::amber);
        bypassButton.onClick = [this]() { engine.setGlobalFxBypassed(bypassButton.getToggleState()); };
        addAndMakeVisible(bypassButton);

        // This output is fixed to the device's configured stereo pair, not a selector.
        routingBox.setText("MAIN  L / R", juce::dontSendNotification);
        routingBox.setFont(juce::FontOptions(11.0f, juce::Font::bold));
        routingBox.setColour(juce::Label::backgroundColourId, palette::bgBay);
        routingBox.setColour(juce::Label::textColourId, palette::textPrimary);
        routingBox.setColour(juce::Label::outlineColourId, palette::borderDark);
        routingBox.setTooltip("Fixed stereo pair. Configure the device outputs in Setup.");
        addAndMakeVisible(routingBox);

        peakReadout.setComponentID("monitor-peak");
        peakReadout.setText("--", juce::dontSendNotification);
        peakReadout.setColour(juce::Label::textColourId, palette::textPrimary);
        peakReadout.setFont(juce::FontOptions(19.0f, juce::Font::bold));
        peakReadout.setJustificationType(juce::Justification::centredLeft);
        addAndMakeVisible(peakReadout);
        for (auto* readout : { &leftReadout, &rightReadout, &ceilingReadout })
        {
            readout->setFont(juce::FontOptions(10.0f, juce::Font::bold));
            readout->setColour(juce::Label::textColourId, palette::textSecondary);
            readout->setJustificationType(juce::Justification::centredLeft);
            addChildComponent(*readout);
        }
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
        levelKnob.setTitle("Monitor output level");
        levelKnob.getProperties().set("skellyMasterWheel", true);
        levelKnob.setColour(juce::Slider::rotarySliderFillColourId, palette::iceCyan);
        levelKnob.setTooltip("Monitor output level. Double-click for unity.");
        addAndMakeVisible(levelKnob);

        levelValueLabel.setComponentID("monitor-level");
        levelValueLabel.setText("0.0 dB", juce::dontSendNotification);
        levelValueLabel.setJustificationType(juce::Justification::centred);
        levelValueLabel.setFont(juce::FontOptions(12.0f, juce::Font::bold));
        levelValueLabel.setColour(juce::Label::backgroundColourId, palette::bgBay);
        levelValueLabel.setColour(juce::Label::textColourId, palette::textPrimary);
        addAndMakeVisible(levelValueLabel);

        monoButton.setClickingTogglesState(true);
        monoButton.setTooltip("Sum the monitor output to mono");
        monoButton.setColour(juce::TextButton::textColourOnId, palette::iceCyan);
        monoButton.onClick = [this]() { engine.setMono(monoButton.getToggleState()); };
        addAndMakeVisible(monoButton);

        dimButton.setClickingTogglesState(true);
        dimButton.setTooltip("Temporarily lower the monitor output");
        dimButton.setColour(juce::TextButton::textColourOnId, palette::amber);
        dimButton.onClick = [this]() { engine.setDim(dimButton.getToggleState()); };
        addAndMakeVisible(dimButton);

        muteButton.setClickingTogglesState(true);
        muteButton.setComponentID("monitor-mute");
        muteButton.setTooltip("Mute the monitor output only");
        muteButton.setColour(juce::TextButton::textColourOnId, palette::crimson);
        muteButton.setColour(juce::TextButton::buttonOnColourId, palette::crimson.darker(0.35f));
        muteButton.onClick = [this]() { engine.setMute(muteButton.getToggleState()); };
        addAndMakeVisible(muteButton);
        updateMonitorRows();
    }

    void MasterSectionComponent::paint(juce::Graphics& g)
    {
        const auto body = getLocalBounds().toFloat().reduced(0.5f);
        SkellyLookAndFeel::drawRackPanel(g, body);
        if (auto* lf = dynamic_cast<SkellyLookAndFeel*>(&getLookAndFeel()))
            lf->drawHexScrew(g, body.getRight() - 11.0f, body.getY() + 11.0f, 6.0f);
        g.setColour(palette::textPrimary);
        g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
        g.setColour(palette::iceCyan.withAlpha(0.88f));
        g.fillRoundedRectangle(10.0f, 11.0f, 3.0f, 10.0f, 1.0f);
        g.setColour(palette::textPrimary);
        g.drawText("MONITOR OUTPUT", 19, 7, getWidth() - 32, 18, juce::Justification::centredLeft);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff07090b), 0.0f, static_cast<float>(peakBay.getY()),
            juce::Colour(0xff101316), 0.0f, static_cast<float>(peakBay.getBottom()), false));
        g.fillRoundedRectangle(peakBay.toFloat(), 5.0f);
        g.setColour(palette::borderLight);
        g.drawRoundedRectangle(peakBay.toFloat().reduced(0.5f), 5.0f, 1.0f);
        g.setColour(palette::textSecondary);
        g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        g.drawText("CALIBRATION FX", fxHeader, juce::Justification::centredLeft);
        g.drawText("FIXED OUTPUT PAIR", routingHeader, juce::Justification::centredLeft);
        g.drawText("MONITOR LEVEL", outputHeader, juce::Justification::centredLeft);
        if (levelPlate.getHeight() >= 65)
        {
            g.setColour(palette::bgBay.withAlpha(0.53f));
            g.fillRoundedRectangle(levelPlate.toFloat().reduced(0.0f, 2.0f), 4.0f);
            g.setColour(palette::borderDark);
            g.drawRoundedRectangle(levelPlate.toFloat().reduced(0.5f, 2.0f), 4.0f, 0.75f);
            const int y = levelKnob.getBottom() - 19;
            g.setFont(juce::FontOptions(9.0f));
            g.setColour(palette::textMuted);
            g.drawText("-60", levelPlate.getX() + 8, y, 33, 14, juce::Justification::centred);
            g.drawText("+12", levelPlate.getRight() - 41, y, 33, 14, juce::Justification::centred);
        }
        if (leftReadout.isVisible())
        {
            const auto y = leftReadout.getY() - 3;
            g.setColour(palette::borderDark);
            g.drawHorizontalLine(y, static_cast<float>(leftReadout.getX()),
                                 static_cast<float>(leftReadout.getRight() - 1));
        }
        if (peakBay.getHeight() >= 28)
        {
            g.setColour(palette::textSecondary);
            g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
            g.drawText("SAMPLE PEAK", peakBay.withTrimmedLeft(8).withHeight(17), juce::Justification::centredLeft);
            g.setFont(juce::FontOptions(9.0f));
            if (peakBay.getHeight() > 60)
                g.drawText("dBFS", peakBay.getX() + 8, peakBay.getY() + 39, 56, 13, juce::Justification::centredLeft);
            for (auto* meter : { &outMeterL, &outMeterR })
                g.drawText(meter == &outMeterL ? "L" : "R", meter->getX(), meter->getY()-13,
                           meter->getWidth(), 12, juce::Justification::centred);
            if (outMeterL.getHeight() > 85)
            {
                for (int db : { 0, -12, -24, -36, -48, -60 })
                {
                    const int y = outMeterL.getY() + juce::roundToInt((-db / 60.0f) * (outMeterL.getHeight()-1));
                    g.setColour(db == 0 ? palette::amber : palette::textMuted);
                    g.drawText(juce::String(db), outMeterL.getX()-25, y-5, 20, 10, juce::Justification::centredRight);
                    g.drawHorizontalLine(y, static_cast<float>(outMeterL.getX()-4), static_cast<float>(outMeterL.getX()-1));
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
        auto r = getLocalBounds().reduced(9, 7);
        const bool compact = getHeight() < 360;
        r.removeFromTop(22);
        dawStatusLabel.setBounds(r.removeFromTop(22));
        r.removeFromTop(5);
        routingHeader = r.removeFromTop(14);
        routingBox.setBounds(r.removeFromTop(compact ? 19 : 22));
        r.removeFromTop(6);
        auto fx = r.removeFromTop(18);
        bypassButton.setBounds(fx.removeFromRight(58));
        fxHeader = fx;
        r.removeFromTop(3);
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
                    row = r.removeFromTop(compact ? 16 : 21);
                    r.removeFromTop(2);
                }
                if (fxGrid && tile % 2 == 0)
                {
                    slot.setBounds(row.removeFromLeft((row.getWidth() - 3) / 2));
                    row.removeFromLeft(3);
                }
                else slot.setBounds(row);
                ++tile;
            }
        }
        globalDelayLabel.setBounds(r.removeFromTop(16));
        r.removeFromTop(5);

        auto buttons = r.removeFromBottom(23);
        const int bw = (buttons.getWidth() - 6) / 3;
        monoButton.setBounds(buttons.removeFromLeft(bw));
        buttons.removeFromLeft(3);
        dimButton.setBounds(buttons.removeFromLeft(bw));
        buttons.removeFromLeft(3);
        muteButton.setBounds(buttons);
        r.removeFromBottom(5);

        auto outputControl = r.removeFromBottom(compact ? 59 : 106);
        outputHeader = outputControl.removeFromTop(17);
        levelValueLabel.setBounds(outputHeader.removeFromRight(62));
        const int knob = juce::jmin(compact ? 40 : 74, outputControl.getHeight());
        levelPlate = outputControl;
        levelKnob.setBounds(outputControl.withSizeKeepingCentre(knob, knob));
        r.removeFromBottom(4);

        peakBay = r;
        auto meter = r.reduced(8, 6).withTrimmedTop(11);
        auto segments = meter.removeFromRight(36);
        outMeterL.setBounds(segments.removeFromLeft(15));
        segments.removeFromLeft(6);
        outMeterR.setBounds(segments);
        const auto display = meter.withTrimmedRight(29);
        peakReadout.setBounds(display.withHeight(22));
        const bool enoughSpace = peakBay.getHeight() >= 112;
        for (auto* readout : { &leftReadout, &rightReadout, &ceilingReadout })
            readout->setVisible(enoughSpace);
        leftReadout.setBounds(display.withTrimmedTop(45).withHeight(15));
        rightReadout.setBounds(display.withTrimmedTop(61).withHeight(15));
        ceilingReadout.setBounds(display.withTrimmedTop(84).withHeight(15));
    }

    void MasterSectionComponent::refreshTelemetry()
    {
        if (!levelKnob.isMouseButtonDown())
            levelKnob.setValue(engine.getOutputLevelDb(), juce::dontSendNotification);
        const auto db = levelKnob.getValue();
        levelValueLabel.setText(db <= -59.5 ? "-inf dB" : juce::String(db, 1) + " dB", juce::dontSendNotification);
        bypassButton.setToggleState(engine.isGlobalFxBypassed(), juce::dontSendNotification);
        monoButton.setToggleState(engine.isMono(), juce::dontSendNotification);
        dimButton.setToggleState(engine.isDim(), juce::dontSendNotification);
        muteButton.setToggleState(engine.isMute(), juce::dontSendNotification);
        const bool running = engine.isAudioRunning();
        const float left = running ? engine.getOutputPeakL() : 0.0f;
        const float right = running ? engine.getOutputPeakR() : 0.0f;
        if (running) { outMeterL.setLevelLinear(left); outMeterR.setLevelLinear(right); }
        else { outMeterL.clear(); outMeterR.clear(); }
        const float peak = juce::jmax(left, right);
        peakReadout.setColour(juce::Label::textColourId,
            !running ? palette::textMuted : peak >= 1.0f ? palette::crimson : palette::textPrimary);
        peakReadout.setText(!running ? "--" : peak <= 0.0001f ? "-inf"
                            : juce::String(juce::Decibels::gainToDecibels(peak), 1),
                            juce::dontSendNotification);
        const auto format = [running](float value)
        {
            return !running ? juce::String("--") : value <= 0.0001f ? juce::String("-inf")
                                    : juce::String(juce::Decibels::gainToDecibels(value), 1);
        };
        leftReadout.setText("L  " + format(left), juce::dontSendNotification);
        rightReadout.setText("R  " + format(right), juce::dontSendNotification);
        ceilingReadout.setText(running ? (peak >= 1.0f ? "FULL SCALE" : engine.isMute() ? "MUTED" : "")
                                       : "AUDIO OFF", juce::dontSendNotification);
        ceilingReadout.setColour(juce::Label::textColourId, peak >= 1.0f || engine.isMute()
                               ? palette::crimson : palette::textMuted);
        routingBox.setText(engine.isMono() ? "MONO TO L / R" : "STEREO L / R", juce::dontSendNotification);
        updateMonitorRows();

        if (!running)
        {
            dawStatusLabel.setText("INPUT OFF  |  USE SETUP", juce::dontSendNotification);
            dawStatusLabel.setColour(juce::Label::textColourId, palette::textSecondary);
        }
        else if (engine.isDawConnected())
        {
            dawStatusLabel.setText("DAW LINK ACTIVE", juce::dontSendNotification);
            dawStatusLabel.setColour(juce::Label::textColourId, palette::emerald);
        }
        else
        {
            dawStatusLabel.setText(engine.isSimulatedMode() ? "SIMULATION  /  NO MIC" : "HARDWARE ON  /  NO DAW", juce::dontSendNotification);
            dawStatusLabel.setColour(juce::Label::textColourId,
                                     engine.isSimulatedMode() ? palette::iceCyan : palette::amber);
        }

        for (int i = 0; i < kMaxGlobalMonitorFx; ++i)
        {
            const auto& slot = engine.getGlobalMonitorSlot(i);
            globalFxSlots[static_cast<size_t>(i)].updateState(
                slot.getDisplayName(), slot.isLoaded(), slot.bypassed.load());
        }

        const double ms = engine.getGlobalMonitorLatencyMs();
        bypassButton.setEnabled(visibleSlots != 1u || engine.getGlobalMonitorSlot(0).isLoaded()
                                || engine.isGlobalFxBypassed());
        globalDelayLabel.setColour(juce::Label::textColourId, ms > 0.05 ? palette::amber : palette::textMuted);
        globalDelayLabel.setText(
            ms > 0.05 ? ("MONITOR ONLY  |  +" + juce::String(ms, 1) + " MS FX")
                      : "MONITOR ONLY  |  0 MS FX",
            juce::dontSendNotification);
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
            menu.addItem(99, "Scan VST3 Plugins...");
        else
        {
            juce::PopupMenu sub;
            for (int i = 0; i < types.size(); ++i)
                sub.addItem(1000 + i, types[i].name);
            menu.addSubMenu("Load Room / Monitor VST3...", sub);
        }

        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(globalFxSlots[static_cast<size_t>(slotIdx)]), [this, slotIdx, types](int res)
        {
            if (res == 1) engine.openGlobalPluginEditor(slotIdx);
            else if (res == 2)
            {
                auto& s = engine.getGlobalMonitorSlot(slotIdx);
                s.bypassed.store(!s.bypassed.load());
            }
            else if (res == 3) engine.removeGlobalMonitorPlugin(slotIdx);
            else if (res == 99) engine.scanVst3Plugins();
            else if (res >= 1000)
            {
                const int idx = res - 1000;
                if (idx >= 0 && idx < types.size())
                    engine.loadGlobalMonitorPlugin(slotIdx, types[idx]);
            }
        });
    }
} // namespace skelly
