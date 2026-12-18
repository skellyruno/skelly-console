#include "TopBarComponent.h"
#include "SkellyLookAndFeel.h"

namespace skelly
{
    TopBarComponent::HistoryButton::HistoryButton(bool isRedo)
        : juce::Button(isRedo ? "Redo" : "Undo"), redo(isRedo)
    {
        setWantsKeyboardFocus(true);
    }

    void TopBarComponent::HistoryButton::paintButton(juce::Graphics& g, bool hover, bool pressed)
    {
        getLookAndFeel().drawButtonBackground(g, *this, palette::bgPanel, hover, pressed);
        const auto centre = getLocalBounds().toFloat().getCentre();
        juce::Path glyph;
        glyph.startNewSubPath(-5.0f, -1.0f);
        glyph.cubicTo(-2.0f, -4.3f, 5.0f, -4.1f, 5.0f, 2.4f);
        glyph.startNewSubPath(-1.3f, -4.5f);
        glyph.lineTo(-5.0f, -1.0f);
        glyph.lineTo(-0.7f, 0.6f);
        glyph.applyTransform(juce::AffineTransform::scale(redo ? -1.0f : 1.0f, 1.0f)
                            .translated(centre.x, centre.y + (pressed ? 0.7f : 0.0f)));
        g.setColour(hover ? palette::textPrimary : palette::textSecondary);
        g.strokePath(glyph, juce::PathStrokeType(1.25f, juce::PathStrokeType::curved,
                                                juce::PathStrokeType::rounded));
    }

    TopBarComponent::InterfaceDisplay::InterfaceDisplay() : juce::Button("Audio interface")
    {
        setTitle("Audio interface selector");
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
        setWantsKeyboardFocus(true);
    }

    void TopBarComponent::InterfaceDisplay::setStatus(const juce::String& name, const juce::String& rate, int status)
    {
        if (device == name && timing == rate && mode == status) return;
        device = name;
        timing = rate;
        mode = status;
        setTitle("Audio interface: " + device);
        setTooltip(device + " | " + timing.replaceCharacter('\n', ' ') + " | Click for audio setup");
        repaint();
    }

    void TopBarComponent::InterfaceDisplay::paintButton(juce::Graphics& g, bool hover, bool pressed)
    {
        auto bezel = getLocalBounds().toFloat().reduced(0.5f);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff3c3f45), 0.0f, bezel.getY(),
            juce::Colour(0xff121416), 0.0f, bezel.getBottom(), false));
        g.fillRoundedRectangle(bezel, 5.0f);
        g.setColour(hover || hasKeyboardFocus(false) ? palette::iceCyan.withAlpha(0.75f) : palette::borderLight);
        g.drawRoundedRectangle(bezel, 5.0f, 0.9f);
        auto well = bezel.reduced(2.7f);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff080a0b), 0.0f, well.getY(),
            pressed ? juce::Colour(0xff081017) : juce::Colour(0xff15191c), 0.0f, well.getBottom(), false));
        g.fillRoundedRectangle(well, 3.0f);
        g.setColour(juce::Colours::white.withAlpha(0.14f));
        g.drawHorizontalLine(static_cast<int>(bezel.getY()) + 1, bezel.getX() + 4.0f, bezel.getRight() - 4.0f);

        const auto led = mode == 2 ? palette::emerald : mode == 1 ? palette::iceCyan : palette::textMuted;
        const float ledY = well.getCentreY();
        g.setColour(led.withAlpha(0.17f));
        g.fillEllipse(well.getX() + 4.0f, ledY - 5.5f, 11.0f, 11.0f);
        g.setColour(led);
        g.fillEllipse(well.getX() + 7.0f, ledY - 2.5f, 5.0f, 5.0f);

        auto row = well.toNearestInt().withTrimmedLeft(18).withTrimmedRight(10);
        auto right = row.removeFromRight(juce::jmin(59, row.getWidth() / 3));
        g.setColour(palette::borderDark);
        g.drawVerticalLine(right.getX(), well.getY() + 6.0f, well.getBottom() - 6.0f);
        g.setColour(mode == 0 ? palette::textMuted : led);
        g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        const auto info = right.toFloat().reduced(2.0f, 2.0f);
        g.setColour(led.withAlpha(mode == 0 ? 0.06f : 0.10f));
        g.fillRoundedRectangle(info, 2.0f);
        g.setColour(mode == 0 ? palette::textSecondary : led);
        g.drawFittedText(timing, right.reduced(3, 2), juce::Justification::centred, 2);
        g.setColour(palette::textSecondary);
        g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
        g.drawText("INTERFACE", row.removeFromTop(13).withTrimmedTop(2), juce::Justification::centredLeft);
        g.setColour(palette::textPrimary);
        g.setFont(juce::FontOptions(11.5f, juce::Font::bold));
        g.drawFittedText(device, row.withTrimmedBottom(3).withTrimmedRight(3), juce::Justification::centredLeft, 1);
        juce::Path caret;
        const auto cx = well.getRight() - 6.0f;
        caret.startNewSubPath(cx - 2.2f, ledY - 1.0f);
        caret.lineTo(cx, ledY + 1.2f);
        caret.lineTo(cx + 2.2f, ledY - 1.0f);
        g.setColour(palette::textSecondary);
        g.strokePath(caret, juce::PathStrokeType(0.8f));
    }

    TopBarComponent::TopBarComponent(AudioEngine& engineRef) : engine(engineRef)
    {
        fileButton.onClick = [this]() { showFileMenu(); };
        addAndMakeVisible(fileButton);

        undoButton.setTooltip("Undo");
        undoButton.setTitle("Undo");
        undoButton.onClick = [this]() { engine.undo(); };
        addAndMakeVisible(undoButton);

        redoButton.setTooltip("Redo");
        redoButton.setTitle("Redo");
        redoButton.onClick = [this]() { engine.redo(); };
        addAndMakeVisible(redoButton);

        devicePill.onClick = [this]() { showAudioMenu(&devicePill); };
        devicePill.setTooltip("Audio is off on launch. Choose hardware, simulation or stop.");
        addAndMakeVisible(devicePill);

        dspLabel.setText("DSP OFF", juce::dontSendNotification);
        dspLabel.setJustificationType(juce::Justification::centredRight);
        dspLabel.setFont(juce::FontOptions(11.5f, juce::Font::bold));
        dspLabel.setColour(juce::Label::textColourId, palette::emerald);
        dspLabel.setColour(juce::Label::backgroundColourId, palette::bgBay);
        dspLabel.setJustificationType(juce::Justification::centred);
        dspLabel.setTooltip("Audio callback load. Shows OFF when no audio is running.");
        addAndMakeVisible(dspLabel);

        scanButton.onClick = [this]()
        {
            scanButton.setButtonText("SCANNING");
            scanButton.setTooltip("Searching installed VST3 effects");
            auto self = juce::Component::SafePointer<TopBarComponent>(this);
            scanButton.setEnabled(false);
            engine.scanVst3Plugins([self](int count)
            {
                if (self != nullptr)
                {
                    self->scanButton.setButtonText("VST3 (" + juce::String(count) + ")");
                    self->scanButton.setEnabled(true);
                    self->scanButton.setTooltip(juce::String(count) + " effects found. Click to rescan.");
                }
            });
        };
        scanButton.setTooltip("Scan installed VST3 effects");
        addAndMakeVisible(scanButton);

        audioButton.onClick = [this]() { showAudioMenu(&audioButton); };
        audioButton.setTooltip("Select hardware, simulation or stop");
        addAndMakeVisible(audioButton);
    }

    void TopBarComponent::paint(juce::Graphics& g)
    {
        const auto r = getLocalBounds().toFloat();
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff232529), 0.0f, 0.0f,
            juce::Colour(0xff101113), 0.0f, r.getBottom(), false));
        g.fillAll();
        g.setColour(juce::Colours::white.withAlpha(0.12f));
        g.drawHorizontalLine(1, 0.0f, r.getRight());
        g.setColour(juce::Colour(0xff06090b));
        g.drawHorizontalLine(getHeight() - 1, 0.0f, r.getRight());
        g.setColour(palette::borderDark);
        g.drawVerticalLine(113, 9.0f, r.getBottom() - 9.0f);
        g.setColour(palette::bgBay);
        g.fillRoundedRectangle(10.0f, 8.0f, 34.0f, 34.0f, 5.0f);
        g.setColour(palette::borderLight);
        g.drawRoundedRectangle(10.5f, 8.5f, 33.0f, 33.0f, 5.0f, 0.75f);
        g.drawImage(SkellyLookAndFeel::getEmblem(), juce::Rectangle<float>(13, 11, 28, 28));
        g.setColour(palette::textPrimary);
        g.setFont(juce::FontOptions(15.0f, juce::Font::bold));
        g.drawText("SKELLY", 47, 8, 66, 20, juce::Justification::centredLeft);
        g.setColour(palette::textSecondary);
        g.setFont(juce::FontOptions(8.5f, juce::Font::bold));
        g.drawText("CONSOLE", 48, 27, 63, 11, juce::Justification::centredLeft);
    }

    void TopBarComponent::resized()
    {
        auto r = getLocalBounds().reduced(8, 6);
        r.removeFromLeft(112);
        auto session = r.removeFromLeft(112);
        fileButton.setBounds(session.removeFromLeft(58).withSizeKeepingCentre(58, 24));
        session.removeFromLeft(4);
        undoButton.setBounds(session.removeFromLeft(22).withSizeKeepingCentre(22, 24));
        session.removeFromLeft(4);
        redoButton.setBounds(session.removeFromLeft(22).withSizeKeepingCentre(22, 24));
        r.removeFromLeft(10);

        audioButton.setBounds(r.removeFromRight(54).withSizeKeepingCentre(54, 24));
        r.removeFromRight(5);
        scanButton.setBounds(r.removeFromRight(70).withSizeKeepingCentre(70, 24));
        r.removeFromRight(7);
        dspLabel.setBounds(r.removeFromRight(62).withSizeKeepingCentre(62, 21));
        r.removeFromRight(10);
        devicePill.setBounds(r.withSizeKeepingCentre(juce::jmin(318, r.getWidth()), juce::jmin(36, r.getHeight())));
        refreshTelemetry();
    }

    void TopBarComponent::refreshTelemetry()
    {
        juce::String device = "No audio device", timing = "OFF";
        int mode = 0;
        if (engine.isAudioRunning())
        {
            if (engine.isSimulatedMode())
            {
                device = "Simulated 8 x 8";
                mode = 1;
            }
            else if (auto* current = engine.getDeviceManager().getCurrentAudioDevice())
            {
                device = current->getName();
                mode = 2;
            }
            if (mode != 0)
                timing = juce::String(engine.getSampleRate() / 1000.0, 1).trimCharactersAtEnd("0").trimCharactersAtEnd(".")
                       + " kHz\n" + juce::String(engine.getBufferSize()) + " smp";
        }
        devicePill.setStatus(device, timing, mode);
        audioButton.setButtonText("SETUP");
        audioButton.setColour(juce::TextButton::textColourOffId,
                              engine.isAudioRunning() ? palette::emerald : palette::textPrimary);
        const int dsp = engine.isAudioRunning() ? juce::roundToInt(engine.getDspLoadPercent()) : 0;
        dspLabel.setText(engine.isAudioRunning() ? "DSP " + juce::String(dsp) + "%" : "DSP OFF",
                         juce::dontSendNotification);
        dspLabel.setColour(juce::Label::textColourId,
                           !engine.isAudioRunning() ? palette::textMuted :
                           (dsp > 75 ? palette::crimson : (dsp > 45 ? palette::amber : palette::emerald)));
    }

    void TopBarComponent::showFileMenu()
    {
        juce::PopupMenu m;
        m.addItem(1, "Save Session...");
        m.addItem(2, "Load Session...");
        m.addSeparator();
        m.addItem(3, "Audio input and simulation...");
        m.addItem(4, "Scan VST3 Plugins");
        m.addItem(5, "Check for Updates");

        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(fileButton), [this](int res)
        {
            if (res == 1)
            {
                fileChooser = std::make_unique<juce::FileChooser>("Save Skelly Console Session", juce::File(), "*.skellyconsole");
                fileChooser->launchAsync(juce::FileBrowserComponent::saveMode, [this](const juce::FileChooser& fc)
                {
                    if (auto f = fc.getResult(); f != juce::File())
                        engine.saveSessionToFile(f);
                });
            }
            else if (res == 2)
            {
                fileChooser = std::make_unique<juce::FileChooser>("Open Skelly Console Session", juce::File(), "*.skellyconsole");
                fileChooser->launchAsync(juce::FileBrowserComponent::openMode, [this](const juce::FileChooser& fc)
                {
                    if (auto f = fc.getResult(); f.existsAsFile())
                        engine.loadSessionFromFile(f);
                });
            }
            else if (res == 3)
            {
                showAudioMenu();
            }
            else if (res == 4)
            {
                engine.scanVst3Plugins();
            }
            else if (res == 5)
            {
                AutoUpdater::checkForUpdatesAsync("skellyruno/skelly-console", [](UpdateInfo info)
                {
                    if (info.updateAvailable)
                        juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::InfoIcon,
                            "Update Available", "Skelly Console v" + info.latestVersion + " is available:\n" + info.downloadUrl);
                    else
                        juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::InfoIcon,
                            "Up to Date", "Skelly Console v" SKELLY_VERSION_STRING " is the latest version.");
                });
            }
        });
    }

    void TopBarComponent::showAudioMenu(juce::Component* anchor)
    {
        juce::PopupMenu menu;
        if (anchor == nullptr) anchor = &devicePill;
        menu.addSectionHeader("Audio input");
       #if JUCE_ASIO
        menu.addItem(1, "Enable hardware input (WASAPI / ASIO)");
       #else
        menu.addItem(1, "Enable hardware input (WASAPI)");
       #endif
        menu.addItem(2, "Start simulated input (test tone)");
        menu.addItem(3, "Stop audio", engine.isAudioRunning());
        menu.addItem(4, "Hardware device settings", engine.isAudioRunning() && !engine.isSimulatedMode());
        auto self = juce::Component::SafePointer<TopBarComponent>(this);
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(anchor), [self](int selected)
        {
            if (self == nullptr) return;
            if (selected == 1)
            {
                self->engine.setSimulatedMode(false);
                if (self->engine.isAudioRunning())
                    self->openAudioSettingsModal();
                else
                    juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,
                        "Input is off", "Could not open a hardware device. " + self->engine.getLastAudioError());
            }
            else if (selected == 2) self->engine.setSimulatedMode(true);
            else if (selected == 3) self->engine.stopAudio();
            else if (selected == 4) self->openAudioSettingsModal();
            self->refreshTelemetry();
        });
    }

    void TopBarComponent::openAudioSettingsModal()
    {
        auto selector = std::make_unique<juce::AudioDeviceSelectorComponent>(
            engine.getDeviceManager(), 0, kNumConsoleChannels, 0, 2, false, false, true, false);
        selector->setSize(520, 420);

        juce::DialogWindow::LaunchOptions opts;
        opts.content.setOwned(selector.release());
        opts.dialogTitle = "Skelly Console | Hardware Audio Interface";
        opts.dialogBackgroundColour = palette::bgStrip;
        opts.escapeKeyTriggersCloseButton = true;
        opts.useNativeTitleBar = true;
        opts.launchAsync();
    }
} // namespace skelly
