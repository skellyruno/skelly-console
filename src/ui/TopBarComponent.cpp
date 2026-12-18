#include "TopBarComponent.h"
#include "SkellyLookAndFeel.h"

namespace skelly
{
    TopBarComponent::TopBarComponent(AudioEngine& engineRef) : engine(engineRef)
    {
        fileButton.onClick = [this]() { showFileMenu(); };
        addAndMakeVisible(fileButton);

        undoButton.setTooltip("Undo");
        undoButton.onClick = [this]() { engine.undo(); };
        addAndMakeVisible(undoButton);

        redoButton.setTooltip("Redo");
        redoButton.onClick = [this]() { engine.redo(); };
        addAndMakeVisible(redoButton);

        devicePill.onClick = [this]() { showAudioMenu(); };
        devicePill.setTooltip("Audio is off on launch. Choose hardware, simulation or stop.");
        addAndMakeVisible(devicePill);

        dspLabel.setText("DSP 0%", juce::dontSendNotification);
        dspLabel.setJustificationType(juce::Justification::centredRight);
        dspLabel.setFont(juce::FontOptions(11.5f, juce::Font::bold));
        dspLabel.setColour(juce::Label::textColourId, palette::emerald);
        addAndMakeVisible(dspLabel);

        scanButton.onClick = [this]()
        {
            scanButton.setButtonText("SCANNING...");
            auto self = juce::Component::SafePointer<TopBarComponent>(this);
            scanButton.setEnabled(false);
            engine.scanVst3Plugins([self](int count)
            {
                if (self != nullptr)
                {
                    self->scanButton.setButtonText("VST3 (" + juce::String(count) + ")");
                    self->scanButton.setEnabled(true);
                }
            });
        };
        addAndMakeVisible(scanButton);

        audioButton.onClick = [this]() { showAudioMenu(); };
        addAndMakeVisible(audioButton);
    }

    void TopBarComponent::paint(juce::Graphics& g)
    {
        g.fillAll(palette::bgChassis);
        g.setColour(palette::borderDark);
        g.drawHorizontalLine(getHeight() - 1, 0.0f, static_cast<float>(getWidth()));
        g.setColour(palette::iceCyan);
        g.fillRect(10, getHeight() - 2, 30, 2);
        g.drawImage(SkellyLookAndFeel::getEmblem(), juce::Rectangle<float>(11, 4, 40, 40));
        g.setColour(palette::textPrimary);
        g.setFont(juce::FontOptions(17.0f, juce::Font::bold));
        g.drawText("SKELLY", 52, 4, 120, 22, juce::Justification::centredLeft);
        g.setColour(palette::emerald);
        g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
        g.drawText("CONSOLE  /  STUDIO", 53, 24, 124, 13, juce::Justification::centredLeft);
    }

    void TopBarComponent::resized()
    {
        auto r = getLocalBounds().reduced(10, 6);
        r.removeFromLeft(136);
        const auto compact = getWidth() < 820;
        auto row = compact ? r.removeFromTop(21) : r;
        audioButton.setBounds(row.removeFromRight(62));
        row.removeFromRight(6);
        scanButton.setBounds(row.removeFromRight(76));
        row.removeFromRight(6);
        dspLabel.setBounds(row.removeFromRight(61));
        row.removeFromRight(8);
        fileButton.setBounds(row.removeFromLeft(64));
        row.removeFromLeft(5);
        undoButton.setBounds(row.removeFromLeft(24));
        row.removeFromLeft(3);
        redoButton.setBounds(row.removeFromLeft(24));
        row.removeFromLeft(9);
        if (compact)
            devicePill.setBounds(r.withTrimmedTop(3));
        else
            devicePill.setBounds(row.withSizeKeepingCentre(juce::jmin(320, row.getWidth()), row.getHeight()));
    }

    void TopBarComponent::refreshTelemetry()
    {
        devicePill.setButtonText(engine.getActiveDeviceSummary());
        audioButton.setButtonText(engine.isAudioRunning() ? "AUDIO ON" : "AUDIO");
        audioButton.setColour(juce::TextButton::textColourOffId,
                              engine.isAudioRunning() ? palette::emerald : palette::textPrimary);
        const int dsp = engine.isAudioRunning() ? juce::roundToInt(engine.getDspLoadPercent()) : 0;
        dspLabel.setText("DSP " + juce::String(dsp) + "%", juce::dontSendNotification);
        dspLabel.setColour(juce::Label::textColourId,
                           dsp > 75 ? palette::crimson : (dsp > 45 ? palette::amber : palette::emerald));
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

        m.showMenuAsync(juce::PopupMenu::Options(), [this](int res)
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

    void TopBarComponent::showAudioMenu()
    {
        juce::PopupMenu menu;
        menu.addSectionHeader("Audio input");
        menu.addItem(1, "Enable hardware input (WASAPI / ASIO)");
        menu.addItem(2, "Start simulated input (test tone)");
        menu.addItem(3, "Stop audio", engine.isAudioRunning());
        menu.addItem(4, "Hardware device settings", engine.isAudioRunning() && !engine.isSimulatedMode());
        auto self = juce::Component::SafePointer<TopBarComponent>(this);
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(audioButton), [self](int selected)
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
        opts.dialogTitle = "Skelly Console — Hardware Audio Interface (ASIO / WASAPI)";
        opts.dialogBackgroundColour = palette::bgStrip;
        opts.escapeKeyTriggersCloseButton = true;
        opts.useNativeTitleBar = true;
        opts.launchAsync();
    }
} // namespace skelly
