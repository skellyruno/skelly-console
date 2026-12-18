#include "MasterSectionComponent.h"

namespace skelly
{
    MasterSectionComponent::MasterSectionComponent(AudioEngine& engineRef) : engine(engineRef)
    {
        dawStatusLabel.setText("OFF  /  ENABLE IN AUDIO", juce::dontSendNotification);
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
    }

    void MasterSectionComponent::paint(juce::Graphics& g)
    {
        const auto body = getLocalBounds().toFloat().reduced(0.5f);
        g.setColour(palette::bgStrip);
        g.fillRoundedRectangle(body, 7.0f);
        g.setColour(palette::borderLight);
        g.drawRoundedRectangle(body, 7.0f, 1.0f);

        g.setColour(palette::emerald);
        g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
        g.drawText("MONITOR BUS", 12, 8, getWidth() - 24, 18, juce::Justification::centredLeft);

        g.setColour(palette::textSecondary);
        g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        g.drawText("GLOBAL MONITOR FX", fxHeader, juce::Justification::centredLeft);
        g.drawText("STEREO OUTPUT", routingHeader, juce::Justification::centredLeft);
        g.drawText("OUTPUT", outputHeader, juce::Justification::centredLeft);
    }

    void MasterSectionComponent::resized()
    {
        auto r = getLocalBounds().reduced(9, 7);
        const bool compact = getHeight() <= 408;
        r.removeFromTop(22);
        dawStatusLabel.setBounds(r.removeFromTop(compact ? 22 : 32));
        fxHeader = r.removeFromTop(20);
        if (compact)
        {
            for (int i = 0; i < kMaxGlobalMonitorFx; i += 2)
            {
                auto row = r.removeFromTop(17);
                globalFxSlots[static_cast<size_t>(i)].setBounds(row.removeFromLeft((row.getWidth()-4) / 2));
                row.removeFromLeft(4);
                globalFxSlots[static_cast<size_t>(i+1)].setBounds(row);
                r.removeFromTop(3);
            }
        }
        else
        {
            for (auto& slot : globalFxSlots)
            {
                slot.setBounds(r.removeFromTop(21));
                r.removeFromTop(3);
            }
        }
        globalDelayLabel.setBounds(r.removeFromTop(16));
        bypassButton.setBounds(r.removeFromTop(compact ? 20 : 24));
        routingHeader = r.removeFromTop(20);
        routingBox.setBounds(r.removeFromTop(compact ? 18 : 24));
        outputHeader = r.removeFromTop(16);

        auto buttons = r.removeFromBottom(compact ? 21 : 27);
        const int bw = (buttons.getWidth() - 6) / 3;
        monoButton.setBounds(buttons.removeFromLeft(bw));
        buttons.removeFromLeft(3);
        dimButton.setBounds(buttons.removeFromLeft(bw));
        buttons.removeFromLeft(3);
        muteButton.setBounds(buttons);

        r.removeFromBottom(4);
        levelValueLabel.setBounds(r.removeFromBottom(compact ? 17 : 22));
        if (compact)
        {
            auto meter = r.removeFromLeft(26).reduced(0, 3);
            outMeterL.setBounds(meter.removeFromLeft(11));
            meter.removeFromLeft(4);
            outMeterR.setBounds(meter);
            const int knob = juce::jmax(0, juce::jmin(64, r.getHeight()));
            levelKnob.setBounds(r.withSizeKeepingCentre(knob, knob));
        }
        else
        {
            levelKnob.setBounds(r.removeFromBottom(77).withSizeKeepingCentre(71, 71));
            auto meter = r.withSizeKeepingCentre(28, r.getHeight()).reduced(0, 4);
            outMeterL.setBounds(meter.removeFromLeft(12));
            meter.removeFromLeft(4);
            outMeterR.setBounds(meter);
        }
    }

    void MasterSectionComponent::refreshTelemetry()
    {
        outMeterL.setLevelLinear(engine.isAudioRunning() ? engine.getOutputPeakL() : 0.0f);
        outMeterR.setLevelLinear(engine.isAudioRunning() ? engine.getOutputPeakR() : 0.0f);

        if (!engine.isAudioRunning())
        {
            dawStatusLabel.setText("OFF  /  ENABLE IN AUDIO", juce::dontSendNotification);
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
