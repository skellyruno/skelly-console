#include "MasterSectionComponent.h"

namespace skelly
{
    MasterSectionComponent::MasterSectionComponent(AudioEngine& engineRef) : engine(engineRef)
    {
        dawStatusLabel.setText("INPUT OFF  /  INTERFACE", juce::dontSendNotification);
        dawStatusLabel.setJustificationType(juce::Justification::centredLeft);
        dawStatusLabel.setFont(juce::FontOptions(11.0f));
        dawStatusLabel.setColour(juce::Label::backgroundColourId, palette::bgBay);
        dawStatusLabel.setColour(juce::Label::textColourId, palette::textSecondary);
        dawStatusLabel.setJustificationType(juce::Justification::centred);
        addAndMakeVisible(dawStatusLabel);

        for (int i = 0; i < kMaxGlobalMonitorFx; ++i)
        {
            auto& s = globalFxSlots[static_cast<size_t>(i)];
            s.setTitle("Global monitor effect " + juce::String(i + 1));
            s.emptyCaption = "+ ADD CALIBRATION FX";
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
        bypassButton.onClick = [this]() { engine.setGlobalFxBypassed(bypassButton.getToggleState()); };
        addAndMakeVisible(bypassButton);

        routingBox.addItem("Main L / R", 1);
        routingBox.setEnabled(false); // The current engine writes only the configured stereo pair.
        routingBox.setSelectedId(1, juce::dontSendNotification);
        addAndMakeVisible(routingBox);

        peakReadout.setText("--", juce::dontSendNotification);
        peakReadout.setColour(juce::Label::textColourId, palette::textPrimary);
        peakReadout.setFont(juce::FontOptions(14.0f, juce::Font::bold));
        peakReadout.setJustificationType(juce::Justification::centredLeft);
        addAndMakeVisible(peakReadout);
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
        addAndMakeVisible(levelKnob);

        levelValueLabel.setText("0.0 dB", juce::dontSendNotification);
        levelValueLabel.setJustificationType(juce::Justification::centred);
        levelValueLabel.setFont(juce::FontOptions(12.0f, juce::Font::bold));
        levelValueLabel.setColour(juce::Label::backgroundColourId, palette::bgBay);
        levelValueLabel.setColour(juce::Label::textColourId, palette::textPrimary);
        addAndMakeVisible(levelValueLabel);

        monoButton.setClickingTogglesState(true);
        monoButton.onClick = [this]() { engine.setMono(monoButton.getToggleState()); };
        addAndMakeVisible(monoButton);

        dimButton.setClickingTogglesState(true);
        dimButton.onClick = [this]() { engine.setDim(dimButton.getToggleState()); };
        addAndMakeVisible(dimButton);

        muteButton.setClickingTogglesState(true);
        muteButton.setColour(juce::TextButton::buttonOnColourId, palette::crimson.darker(0.35f));
        muteButton.onClick = [this]() { engine.setMute(muteButton.getToggleState()); };
        addAndMakeVisible(muteButton);
        updateMonitorRows();
    }

    void MasterSectionComponent::paint(juce::Graphics& g)
    {
        const auto body = getLocalBounds().toFloat().reduced(0.5f);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff1e2b35), 0.0f, 0.0f,
                         palette::bgBay, 0.0f, body.getBottom(), false));
        g.fillRoundedRectangle(body, 7.0f);
        g.setColour(palette::borderLight);
        g.drawRoundedRectangle(body, 7.0f, 1.0f);
        g.setColour(juce::Colours::white.withAlpha(0.15f));
        g.drawHorizontalLine(2, body.getX() + 7.0f, body.getRight() - 7.0f);
        if (auto* lf = dynamic_cast<SkellyLookAndFeel*>(&getLookAndFeel()))
            lf->drawHexScrew(g, body.getRight() - 11.0f, body.getY() + 11.0f, 6.0f);
        g.setColour(palette::textPrimary);
        g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
        g.drawText("MONITOR OUTPUT", 10, 7, getWidth() - 20, 18, juce::Justification::centredLeft);
        g.setColour(palette::bgBay);
        g.fillRoundedRectangle(peakBay.toFloat(), 5.0f);
        g.setColour(palette::borderLight);
        g.drawRoundedRectangle(peakBay.toFloat().reduced(0.5f), 5.0f, 1.0f);
        g.setColour(palette::textSecondary);
        g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        g.drawText("CALIBRATION FX", fxHeader, juce::Justification::centredLeft);
        g.drawText("OUTPUT PAIR", routingHeader, juce::Justification::centredLeft);
        g.drawText("MONITOR LEVEL", outputHeader, juce::Justification::centredLeft);
        if (peakBay.getHeight() >= 28)
        {
            g.drawText("PEAK  /  dBFS", peakBay.withTrimmedLeft(8).withHeight(17),
                       juce::Justification::centredLeft);
            const int right = peakBay.getRight() - 8;
            g.setFont(juce::FontOptions(8.0f));
            g.drawText("L    R", right - 29, peakBay.getY() + 3, 27, 12, juce::Justification::centred);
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
        for (int i = 0; i < kMaxGlobalMonitorFx; ++i)
        {
            auto& slot = globalFxSlots[static_cast<size_t>(i)];
            const bool show = (visibleSlots & (1u << i)) != 0;
            slot.setVisible(show);
            if (show)
            {
                slot.setBounds(r.removeFromTop(compact ? 15 : 21));
                r.removeFromTop(2);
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
        levelKnob.setBounds(outputControl.withSizeKeepingCentre(knob, knob));
        r.removeFromBottom(4);

        peakBay = r;
        auto meter = r.reduced(8, 6).withTrimmedTop(9);
        auto segments = meter.removeFromRight(27);
        outMeterL.setBounds(segments.removeFromLeft(11));
        segments.removeFromLeft(5);
        outMeterR.setBounds(segments);
        peakReadout.setBounds(meter.withTrimmedTop(8).withHeight(22));
    }

    void MasterSectionComponent::refreshTelemetry()
    {
        const bool running = engine.isAudioRunning();
        const float left = running ? engine.getOutputPeakL() : 0.0f;
        const float right = running ? engine.getOutputPeakR() : 0.0f;
        outMeterL.setLevelLinear(left);
        outMeterR.setLevelLinear(right);
        const float peak = juce::jmax(left, right);
        peakReadout.setText(!running ? "--" : peak <= 0.0001f ? "-inf"
                            : juce::String(juce::Decibels::gainToDecibels(peak), 1),
                            juce::dontSendNotification);
        updateMonitorRows();

        if (!engine.isAudioRunning())
        {
            dawStatusLabel.setText("INPUT OFF  /  INTERFACE", juce::dontSendNotification);
            dawStatusLabel.setColour(juce::Label::textColourId, palette::textSecondary);
        }
        else if (engine.isDawConnected())
        {
            dawStatusLabel.setText("DAW CONNECTED  —  Skelly Console ASIO active", juce::dontSendNotification);
            dawStatusLabel.setColour(juce::Label::textColourId, palette::emerald);
        }
        else
        {
            dawStatusLabel.setText(engine.isSimulatedMode() ? "SIMULATION  /  NO MIC" : "HARDWARE ON  /  NO DAW", juce::dontSendNotification);
            dawStatusLabel.setColour(juce::Label::textColourId, palette::textSecondary);
        }

        for (int i = 0; i < kMaxGlobalMonitorFx; ++i)
        {
            const auto& slot = engine.getGlobalMonitorSlot(i);
            globalFxSlots[static_cast<size_t>(i)].updateState(
                slot.getDisplayName(), slot.isLoaded(), slot.bypassed.load());
        }

        const double ms = engine.getGlobalMonitorLatencyMs();
        globalDelayLabel.setText(
            ms > 0.05 ? ("HEARD, NOT RECORDED   +" + juce::String(ms, 1) + " MS")
                      : "HEARD, NOT RECORDED   NO DELAY",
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

        menu.showMenuAsync(juce::PopupMenu::Options(), [this, slotIdx, types](int res)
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
