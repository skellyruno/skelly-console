#include "MasterSectionComponent.h"

namespace skelly
{
    MasterSectionComponent::MasterSectionComponent(AudioEngine& engineRef) : engine(engineRef)
    {
        dawStatusLabel.setText("Pick Skelly Console in your DAW's audio settings", juce::dontSendNotification);
        dawStatusLabel.setJustificationType(juce::Justification::centredLeft);
        dawStatusLabel.setFont(juce::FontOptions(11.0f));
        dawStatusLabel.setColour(juce::Label::backgroundColourId, palette::bgBay);
        dawStatusLabel.setColour(juce::Label::textColourId, palette::textSecondary);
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
        g.fillAll(palette::bgStrip);
        g.setColour(palette::borderDark);
        g.drawRect(getLocalBounds(), 1);

        g.setColour(palette::emerald);
        g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
        g.drawText("MONITOR   /   MASTER", 12, 8, getWidth() - 24, 18, juce::Justification::centredLeft);

        g.setColour(palette::textSecondary);
        g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        g.drawText("GLOBAL MONITOR FX", 12, 92, getWidth() - 24, 16, juce::Justification::centredLeft);
        g.drawText("MONITOR ROUTING", 12, 248, getWidth() - 24, 16, juce::Justification::centredLeft);
        g.drawText("OUTPUT", 12, 304, getWidth() - 24, 16, juce::Justification::centredLeft);
    }

    void MasterSectionComponent::resized()
    {
        auto r = getLocalBounds().reduced(12);
        r.removeFromTop(26);

        dawStatusLabel.setBounds(r.removeFromTop(48));
        r.removeFromTop(26); // "GLOBAL MONITOR FX"

        for (int i = 0; i < kMaxGlobalMonitorFx; ++i)
        {
            globalFxSlots[static_cast<size_t>(i)].setBounds(r.removeFromTop(22));
            r.removeFromTop(4);
        }

        globalDelayLabel.setBounds(r.removeFromTop(16));
        r.removeFromTop(4);
        bypassButton.setBounds(r.removeFromTop(26));
        r.removeFromTop(28); // "MONITOR ROUTING"

        routingBox.setBounds(r.removeFromTop(26));
        r.removeFromTop(26); // "OUTPUT"

        // Bottom controls pinned
        auto btnRow = r.removeFromBottom(28);
        const int bw = (btnRow.getWidth() - 8) / 3;
        monoButton.setBounds(btnRow.removeFromLeft(bw));
        btnRow.removeFromLeft(4);
        dimButton.setBounds(btnRow.removeFromLeft(bw));
        btnRow.removeFromLeft(4);
        muteButton.setBounds(btnRow);

        r.removeFromBottom(8);
        levelValueLabel.setBounds(r.removeFromBottom(24));
        r.removeFromBottom(6);
        levelKnob.setBounds(r.removeFromBottom(86).withSizeKeepingCentre(82, 82));
        r.removeFromBottom(10);

        // Centered stereo L/R output meters
        auto meterBox = r.withSizeKeepingCentre(30, juce::jmax(60, r.getHeight()));
        outMeterL.setBounds(meterBox.removeFromLeft(13));
        meterBox.removeFromLeft(4);
        outMeterR.setBounds(meterBox);
    }

    void MasterSectionComponent::refreshTelemetry()
    {
        outMeterL.setLevelLinear(engine.getOutputPeakL());
        outMeterR.setLevelLinear(engine.getOutputPeakR());

        if (engine.isDawConnected())
        {
            dawStatusLabel.setText("DAW CONNECTED  —  Skelly Console ASIO active", juce::dontSendNotification);
            dawStatusLabel.setColour(juce::Label::textColourId, palette::emerald);
        }
        else
        {
            dawStatusLabel.setText("Pick Skelly Console in your DAW's audio settings", juce::dontSendNotification);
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
