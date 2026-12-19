#include "TopBarComponent.h"
#include "SkellyLookAndFeel.h"

namespace skelly
{
    TopBarComponent::ThemeEmblemButton::ThemeEmblemButton()
        : juce::Button("Switch theme")
    {
        setTitle("Switch console theme");
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
        setWantsKeyboardFocus(true);
        refreshThemeTooltip();
    }

    void TopBarComponent::ThemeEmblemButton::refreshThemeTooltip()
    {
        setTooltip(juce::String("Theme: ") + palette::currentThemeName() + " — Click to switch");
    }

    void TopBarComponent::ThemeEmblemButton::paintButton(juce::Graphics& g, bool hover, bool pressed)
    {
        auto box = getLocalBounds().toFloat();
        auto glass = box.withTrimmedBottom(6.0f).reduced(0.5f);
        if (pressed)
            glass.translate(0.0f, 0.7f);

        SkellyLookAndFeel::drawGlass(g, glass, true);

        if (hover || hasKeyboardFocus(false))
        {
            g.setColour(palette::emerald.withAlpha(hover ? 0.70f : 0.92f));
            g.drawRoundedRectangle(glass.reduced(0.6f), 4.0f, 0.95f);
        }

        const auto imgBox = glass.reduced(3.5f);
        g.setOpacity(1.0f);
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.drawImage(SkellyLookAndFeel::getEmblem(), imgBox);

        // Minimal 3-pip theme indicator underneath the emblem glass
        const int activeIdx = static_cast<int>(palette::currentTheme());
        const float cx = box.getCentreX();
        const float py = box.getBottom() - 2.6f;
        for (int i = 0; i < static_cast<int>(ConsoleTheme::count); ++i)
        {
            const float px = cx + (static_cast<float>(i) - 1.0f) * 7.5f;
            const bool isCurrent = (i == activeIdx);
            const auto pipCol = palette::theme(static_cast<ConsoleTheme>(i)).emerald;
            if (isCurrent)
            {
                g.setColour(pipCol.withAlpha(0.30f));
                g.fillEllipse(px - 3.0f, py - 3.0f, 6.0f, 6.0f);
                g.setColour(pipCol);
                g.fillEllipse(px - 1.7f, py - 1.7f, 3.4f, 3.4f);
            }
            else
            {
                g.setColour(palette::borderLight.withAlpha(0.75f));
                g.fillEllipse(px - 1.3f, py - 1.3f, 2.6f, 2.6f);
            }
        }
    }

    TopBarComponent::HistoryButton::HistoryButton(bool isRedo)
        : juce::Button(isRedo ? "Redo" : "Undo"), redo(isRedo)
    {
        setWantsKeyboardFocus(true);
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
    }

    void TopBarComponent::HistoryButton::paintButton(juce::Graphics& g, bool hover, bool pressed)
    {
        const bool enabled = isEnabled();
        const auto bounds = getLocalBounds().toFloat().reduced(1.0f, 1.5f);

        // Seamless half-capsule highlight inside the shared TopBar history bezel
        if (enabled && (hover || pressed))
        {
            juce::Path pill;
            pill.addRoundedRectangle(bounds.getX(), bounds.getY(), bounds.getWidth(), bounds.getHeight(),
                                     3.0f, 3.0f, !redo, redo, !redo, redo);
            g.setColour(pressed ? palette::bgBay.darker(0.25f)
                                : palette::emerald.withAlpha(0.11f));
            g.fillPath(pill);
        }

        if (hasKeyboardFocus(false))
        {
            g.setColour(palette::emerald.withAlpha(0.85f));
            g.drawRoundedRectangle(bounds.reduced(0.5f), 2.8f, 0.9f);
        }

        // Crisp, optically centered classic horizontal flat-back Undo/Redo return arrow
        const auto c = getLocalBounds().toFloat().getCentre();
        const float dy = (pressed && enabled) ? 0.6f : 0.0f;

        juce::Path shaft;
        // Clean horizontal top arm -> smooth 180° rounded bend -> matching horizontal lower tail
        shaft.startNewSubPath(-3.2f, -2.5f);
        shaft.lineTo(1.8f, -2.5f);
        shaft.addCentredArc(1.8f, 1.0f, 3.5f, 3.5f, 0.0f, 0.0f, juce::MathConstants<float>::pi, false);
        shaft.lineTo(-3.4f, 4.5f);

        // Crisp filled symmetric chevron pointing straight left
        juce::Path head;
        head.startNewSubPath(-6.6f, -2.5f);
        head.lineTo(-2.4f, -5.8f);
        head.lineTo(-2.4f, 0.8f);
        head.closeSubPath();

        const auto xf = juce::AffineTransform::scale(redo ? -1.0f : 1.0f, 1.0f)
                            .translated(c.x + (redo ? -0.5f : 0.5f), c.y - 0.8f + dy);
        shaft.applyTransform(xf);
        head.applyTransform(xf);

        const auto col = !enabled ? palette::textMuted.withAlpha(0.46f)
                                  : hover ? palette::emerald.brighter(0.28f)
                                          : palette::textPrimary.withAlpha(0.94f);
        g.setColour(col);
        g.strokePath(shaft, juce::PathStrokeType(1.55f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.fillPath(head);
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
        setTooltip(device + " | " + timing.replaceCharacter('\n', ' ') + " | Click to select audio interface");
        repaint();
    }

    void TopBarComponent::InterfaceDisplay::paintButton(juce::Graphics& g, bool hover, bool pressed)
    {
        auto bezel = getLocalBounds().toFloat().reduced(0.5f);
        SkellyLookAndFeel::drawGlass(g, bezel, true);
        if (hover || pressed || hasKeyboardFocus(false))
        {
            g.setColour(palette::emerald.withAlpha(hover ? 0.62f : 0.88f));
            g.drawRoundedRectangle(bezel.reduced(0.7f), 4.0f, 0.9f);
        }
        auto well = bezel.reduced(2.5f);
        g.setColour(juce::Colours::white.withAlpha(0.11f));
        g.drawHorizontalLine(static_cast<int>(bezel.getY()) + 1, bezel.getX() + 5.0f, bezel.getRight() - 5.0f);

        const auto led = mode == 2 ? palette::emerald : mode == 1 ? palette::iceCyan : palette::textMuted.withAlpha(0.65f);
        const float ledX = well.getX() + 10.5f;
        const float ledY = well.getCentreY();
        if (mode != 0)
        {
            g.setColour(led.withAlpha(0.26f));
            g.fillEllipse(ledX - 6.5f, ledY - 6.5f, 13.0f, 13.0f);
        }
        g.setColour(led);
        g.fillEllipse(ledX - 2.8f, ledY - 2.8f, 5.6f, 5.6f);

        auto row = well.toNearestInt().withTrimmedLeft(22).withTrimmedRight(15);
        auto right = row.removeFromRight(juce::jmin(68, row.getWidth() / 3));
        g.setColour(palette::borderDark);
        g.drawVerticalLine(right.getX(), well.getY() + 6.0f, well.getBottom() - 6.0f);

        const auto info = right.toFloat().reduced(3.0f, 2.5f);
        g.setColour(led.withAlpha(mode == 0 ? 0.03f : 0.09f));
        g.fillRoundedRectangle(info, 2.5f);
        g.setFont(palette::digits(11.0f, juce::Font::bold));
        g.setColour(mode == 0 ? palette::textMuted : led);
        g.drawFittedText(timing, right.reduced(4, 2), juce::Justification::centred, 2);

        g.setColour(palette::textMuted);
        g.setFont(palette::print(8.8f, juce::Font::bold));
        g.drawText("AUDIO INTERFACE", row.removeFromTop(14).withTrimmedTop(2), juce::Justification::centredLeft);
        if (mode == 0)
        {
            g.setColour(palette::textSecondary);
            g.setFont(palette::print(12.0f, juce::Font::bold));
            g.drawFittedText("Select interface", row.withTrimmedBottom(2).withTrimmedRight(4), juce::Justification::centredLeft, 1);
        }
        else
        {
            g.setColour(palette::textPrimary);
            g.setFont(palette::print(12.5f, juce::Font::bold));
            g.drawFittedText(device, row.withTrimmedBottom(2).withTrimmedRight(4), juce::Justification::centredLeft, 1);
        }

        // Crisp dropdown chevron
        juce::Path caret;
        const auto cx = well.getRight() - 8.0f;
        caret.startNewSubPath(cx - 2.6f, ledY - 1.2f);
        caret.lineTo(cx, ledY + 1.5f);
        caret.lineTo(cx + 2.6f, ledY - 1.2f);
        g.setColour(hover ? palette::emerald : palette::textSecondary);
        g.strokePath(caret, juce::PathStrokeType(1.1f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    TopBarComponent::TopBarComponent(AudioEngine& engineRef) : engine(engineRef)
    {
        emblemButton.onClick = [this]()
        {
            if (onThemeCycle) onThemeCycle();
            emblemButton.refreshThemeTooltip();
            emblemButton.repaint();
        };
        addAndMakeVisible(emblemButton);

        fileButton.onClick = [this]() { showFileMenu(); };
        addAndMakeVisible(fileButton);

        undoButton.setTooltip("Undo (Ctrl+Z)");
        undoButton.setTitle("Undo");
        undoButton.onClick = [this]() { engine.undo(); refreshTelemetry(); };
        addAndMakeVisible(undoButton);

        redoButton.setTooltip("Redo (Ctrl+Y)");
        redoButton.setTitle("Redo");
        redoButton.onClick = [this]() { engine.redo(); refreshTelemetry(); };
        addAndMakeVisible(redoButton);

        devicePill.onClick = [this]() { showAudioMenu(&devicePill); };
        devicePill.setTooltip("Audio is off on launch. Click to select an audio interface.");
        addAndMakeVisible(devicePill);

        dspLabel.setText("DSP OFF", juce::dontSendNotification);
        dspLabel.setFont(palette::digits(10.5f, juce::Font::bold));
        dspLabel.setColour(juce::Label::textColourId, palette::textMuted);
        dspLabel.setColour(juce::Label::backgroundColourId, juce::Colours::transparentBlack);
        dspLabel.setJustificationType(juce::Justification::centred);
        dspLabel.setTooltip("Audio callback load. Shows OFF when no audio device is active.");
        addAndMakeVisible(dspLabel);

        scanButton.setButtonText("Scan");
        scanButton.onClick = [this]()
        {
            if (engine.isScanningPlugins()) return;
            scanButton.setButtonText("Scan...");
            scanButton.setTooltip("Scanning installed plugins");
            auto self = juce::Component::SafePointer<TopBarComponent>(this);
            scanButton.setEnabled(false);
            engine.scanVst3Plugins([self](int count)
            {
                if (self != nullptr)
                {
                    self->scanButton.setButtonText("Scan");
                    self->scanButton.setEnabled(true);
                    self->scanButton.setTooltip(juce::String(count) + " plugin" + (count == 1 ? "" : "s") + " found. Click to rescan.");
                }
            });
        };
        scanButton.setTooltip("Scan installed plugins (VST3 and enabled formats)");
        addAndMakeVisible(scanButton);

        audioButton.onClick = [this]() { showAudioMenu(&audioButton); };
        audioButton.setTooltip("Select audio interface or open settings");
        addAndMakeVisible(audioButton);
    }

    void TopBarComponent::paint(juce::Graphics& g)
    {
        const auto r = getLocalBounds().toFloat();
        juce::ColourGradient rail(palette::bgRailTop, r.getWidth() * 0.24f, 0.0f,
                                  palette::bgRailBottom, r.getWidth() * 0.48f, r.getBottom(), false);
        rail.addColour(0.46, palette::bgStripTop.darker(0.18f));
        g.setGradientFill(rail);
        g.fillAll();

        // Satin brushed-aluminum grain across the top rail
        SkellyLookAndFeel::drawBrushedGrain(g, r, 0.95f);

        // Top brushed bevel + subtle theme edge + bottom groove
        g.setColour(palette::silver.withAlpha(0.24f));
        g.drawHorizontalLine(0, 0.0f, r.getRight());
        g.setColour(palette::silver.withAlpha(0.08f));
        g.drawHorizontalLine(1, 0.0f, r.getRight());
        g.setColour(palette::emerald.withAlpha(0.18f));
        g.drawHorizontalLine(getHeight() - 2, 0.0f, r.getRight());
        g.setColour(juce::Colour(0xff040608));
        g.drawHorizontalLine(getHeight() - 1, 0.0f, r.getRight());

        // Divider beside brand block
        g.setColour(palette::borderDark);
        g.drawVerticalLine(128, 11.0f, r.getBottom() - 11.0f);

        // Brand wordmark
        g.setColour(palette::textPrimary);
        g.setFont(palette::print(19.0f, juce::Font::bold));
        g.drawText("SKELLY", 55, 8, 70, 24, juce::Justification::centredLeft);
        g.setColour(palette::emerald.withAlpha(0.88f));
        g.setFont(palette::print(9.5f, juce::Font::bold));
        g.drawText("C O N S O L E", 56, 32, 68, 12, juce::Justification::centredLeft);

        // Subtle corner framing matching Session/Setup button radius (no overly heavy rim)
        if (!historyCapsule.isEmpty())
        {
            const auto cap = historyCapsule.toFloat().reduced(0.5f);
            g.setColour(juce::Colours::black.withAlpha(0.52f));
            g.fillRoundedRectangle(cap.translated(0.0f, 1.0f), 3.6f);
            juce::ColourGradient cg(palette::bgPanel.brighter(0.03f), cap.getX(), cap.getY(),
                                    palette::bgBay.interpolatedWith(palette::bgPanel, 0.34f), cap.getX(), cap.getBottom(), false);
            g.setGradientFill(cg);
            g.fillRoundedRectangle(cap, 3.5f);
            g.setColour(palette::borderLight.withAlpha(0.76f));
            g.drawRoundedRectangle(cap, 3.4f, 0.7f);
            g.setColour(palette::silver.withAlpha(0.09f));
            g.drawHorizontalLine(juce::roundToInt(cap.getY()) + 1, cap.getX() + 4.0f, cap.getRight() - 4.0f);
            g.setColour(palette::borderDark.brighter(0.18f));
            g.drawVerticalLine(historyCapsule.getCentreX(), cap.getY() + 6.0f, cap.getBottom() - 6.0f);
        }

        // Borderless dark telemetry inset for DSP readout (quiet instrument look, not a button!)
        if (!dspWell.isEmpty())
        {
            const auto dw = dspWell.toFloat().reduced(0.5f);
            g.setColour(palette::bgBay.darker(0.28f));
            g.fillRoundedRectangle(dw, 3.5f);
            g.setColour(palette::borderDark.withAlpha(0.75f));
            g.drawRoundedRectangle(dw, 3.5f, 0.65f);
        }
    }

    void TopBarComponent::resized()
    {
        auto r = getLocalBounds().reduced(10, 6);
        emblemButton.setBounds(10, (getHeight() - 43) / 2 + 1, 39, 43);
        r.removeFromLeft(126);

        auto leftGroup = r.removeFromLeft(132);
        fileButton.setBounds(leftGroup.removeFromLeft(64).withSizeKeepingCentre(64, 27));
        leftGroup.removeFromLeft(8);
        historyCapsule = leftGroup.removeFromLeft(60).withSizeKeepingCentre(60, 27);
        undoButton.setBounds(historyCapsule.getX(), historyCapsule.getY(), historyCapsule.getWidth() / 2, historyCapsule.getHeight());
        redoButton.setBounds(historyCapsule.getCentreX(), historyCapsule.getY(), historyCapsule.getWidth() - historyCapsule.getWidth() / 2, historyCapsule.getHeight());

        auto rightGroup = r.removeFromRight(202);
        audioButton.setBounds(rightGroup.removeFromRight(58).withSizeKeepingCentre(58, 27));
        rightGroup.removeFromRight(6);
        scanButton.setBounds(rightGroup.removeFromRight(62).withSizeKeepingCentre(62, 27));
        rightGroup.removeFromRight(8);
        dspWell = rightGroup.removeFromRight(66).withSizeKeepingCentre(66, 27);
        dspLabel.setBounds(dspWell.reduced(2, 1));

        // Center the Audio Interface display optically with tighter proportions (no giant dead gap).
        const int availLeft = leftGroup.getRight() + 10;
        const int availRight = rightGroup.getX() - 10;
        const int availW = juce::jmax(120, availRight - availLeft);
        const int pillW = juce::jmin(296, availW);
        const int pillH = juce::jmin(39, r.getHeight());
        const int idealX = (getWidth() - pillW) / 2;
        const int clampedX = juce::jlimit(availLeft, juce::jmax(availLeft, availRight - pillW), idealX);
        devicePill.setBounds(clampedX, (getHeight() - pillH) / 2, pillW, pillH);

        refreshTelemetry();
    }

    void TopBarComponent::refreshTelemetry()
    {
        const bool canU = engine.canUndo();
        const bool canR = engine.canRedo();
        if (undoButton.isEnabled() != canU) undoButton.setEnabled(canU);
        if (redoButton.isEnabled() != canR) redoButton.setEnabled(canR);

        juce::String device = "Select interface", timing = "OFF";
        int mode = 0;
        const bool running = engine.isAudioRunning();
        if (running)
        {
            if (engine.isSimulatedMode())
            {
                device = "Internal fixture";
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

        const auto setupCol = running ? palette::emerald : palette::textPrimary;
        if (audioButton.findColour(juce::TextButton::textColourOffId) != setupCol)
            audioButton.setColour(juce::TextButton::textColourOffId, setupCol);

        const int dsp = running ? juce::roundToInt(engine.getDspLoadPercent()) : 0;
        const auto nextDsp = running ? ("DSP " + juce::String(dsp) + "%") : juce::String("DSP OFF");
        const auto dspCol = !running ? palette::textMuted.withAlpha(0.85f)
                          : (dsp > 75 ? palette::crimson : (dsp > 45 ? palette::amber : palette::emerald));
        if (dspLabel.getText() != nextDsp)
            dspLabel.setText(nextDsp, juce::dontSendNotification);
        if (dspLabel.findColour(juce::Label::textColourId) != dspCol)
            dspLabel.setColour(juce::Label::textColourId, dspCol);
    }

    void TopBarComponent::showFileMenu()
    {
        juce::PopupMenu m;
        m.addItem(1, "Save Session...");
        m.addItem(2, "Load Session...");
        m.addSeparator();
        m.addItem(3, "Audio interfaces...");
        m.addItem(4, "Scan Plugins", !engine.isScanningPlugins());
        m.addItem(5, "Check for Updates");

        auto self = juce::Component::SafePointer<TopBarComponent>(this);
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(fileButton), [self](int res)
        {
            if (self == nullptr) return;
            if (res == 1)
            {
                self->fileChooser = std::make_unique<juce::FileChooser>("Save Skelly Console Session", juce::File(), "*.skellyconsole");
                self->fileChooser->launchAsync(juce::FileBrowserComponent::saveMode, [self](const juce::FileChooser& fc)
                {
                    if (self != nullptr)
                        if (auto f = fc.getResult(); f != juce::File())
                            self->engine.saveSessionToFile(f);
                });
            }
            else if (res == 2)
            {
                self->fileChooser = std::make_unique<juce::FileChooser>("Open Skelly Console Session", juce::File(), "*.skellyconsole");
                self->fileChooser->launchAsync(juce::FileBrowserComponent::openMode, [self](const juce::FileChooser& fc)
                {
                    if (self != nullptr)
                        if (auto f = fc.getResult(); f.existsAsFile())
                            self->engine.loadSessionFromFile(f);
                });
            }
            else if (res == 3)
            {
                self->showAudioMenu(&self->devicePill);
            }
            else if (res == 4)
            {
                self->engine.scanVst3Plugins();
            }
            else if (res == 5)
            {
                AutoUpdater::checkForUpdatesAsync("skellyruno/skelly-console", [](UpdateInfo info)
                {
                    if (info.latestVersion.isEmpty())
                        juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,
                            "Update Check Failed", "Could not reach GitHub Releases. Check your connection and try again.");
                    else if (info.updateAvailable)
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

        const auto devices = engine.getAvailableAudioDevices();
        int nextId = 100;
        struct Choice { int id; AudioEngine::AudioDeviceEntry entry; };
        std::vector<Choice> choices;

        bool hasInputs = false, hasOutputs = false;
        for (const auto& d : devices)
        {
            if (d.isInput) hasInputs = true;
            else hasOutputs = true;
        }

        if (hasInputs)
        {
            menu.addSectionHeader("Input interfaces");
            for (const auto& d : devices)
            {
                if (!d.isInput) continue;
                const int id = nextId++;
                choices.push_back({ id, d });
                menu.addItem(id, d.name, true, d.isActive);
            }
        }

        if (hasOutputs)
        {
            if (hasInputs) menu.addSeparator();
            menu.addSectionHeader("Output interfaces");
            for (const auto& d : devices)
            {
                if (d.isInput) continue;
                const int id = nextId++;
                choices.push_back({ id, d });
                menu.addItem(id, d.name, true, d.isActive);
            }
        }

        if (!hasInputs && !hasOutputs)
        {
            menu.addSectionHeader("Audio interfaces");
            menu.addItem(90, "No audio interfaces found", false);
        }

        menu.addSeparator();
        menu.addItem(2, "Audio device settings...");
        menu.addItem(3, "Stop audio", engine.isAudioRunning());

        auto self = juce::Component::SafePointer<TopBarComponent>(this);
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(anchor),
                           [self, choices = std::move(choices)](int selected)
        {
            if (self == nullptr || selected == 0) return;
            if (selected == 2)
            {
                self->openAudioSettingsModal();
            }
            else if (selected == 3)
            {
                self->engine.stopAudio();
            }
            else
            {
                for (const auto& c : choices)
                {
                    if (c.id == selected)
                    {
                        if (!self->engine.selectAudioDevice(c.entry.typeName, c.entry.name, c.entry.isInput))
                        {
                            juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,
                                "Could not open interface",
                                c.entry.name + "\n\n" + self->engine.getLastAudioError());
                        }
                        break;
                    }
                }
            }
            self->refreshTelemetry();
        });
    }

    void TopBarComponent::openAudioSettingsModal()
    {
        auto selector = std::make_unique<juce::AudioDeviceSelectorComponent>(
            engine.getDeviceManager(), 0, kNumConsoleChannels, 0, 2, false, false, true, false);
        selector->setSize(560, 450);

        juce::DialogWindow::LaunchOptions opts;
        opts.content.setOwned(selector.release());
        opts.dialogTitle = "Skelly Console | Audio Device Settings";
        opts.dialogBackgroundColour = palette::bgStrip;
        opts.escapeKeyTriggersCloseButton = true;
        opts.useNativeTitleBar = true;
        opts.launchAsync();
    }
} // namespace skelly
