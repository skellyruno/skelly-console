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

        devicePill.onClick = [this]() { openAudioSettingsModal(); };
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

        audioButton.onClick = [this]() { openAudioSettingsModal(); };
        addAndMakeVisible(audioButton);
    }

    void TopBarComponent::paint(juce::Graphics& g)
    {
        g.fillAll(palette::bgChassis);
        g.setColour(palette::borderDark);
        g.drawHorizontalLine(getHeight() - 1, 0.0f, static_cast<float>(getWidth()));

        SkellyLookAndFeel::drawSkellyCrest(g, { 12.0f, 10.0f, 26.0f, 26.0f }, palette::emerald);

        g.setColour(palette::textPrimary);
        g.setFont(juce::FontOptions(16.0f, juce::Font::bold));
        g.drawText("SKELLY", 44, 0, 74, getHeight(), juce::Justification::centredLeft);

        g.setColour(palette::borderLight);
        g.drawVerticalLine(120, 12.0f, static_cast<float>(getHeight() - 12));

        g.setColour(palette::emerald);
        g.setFont(juce::FontOptions(12.5f, juce::Font::bold));
        g.drawText("CONSOLE", 128, 0, 78, getHeight(), juce::Justification::centredLeft);
    }

    void TopBarComponent::resized()
    {
        auto r = getLocalBounds().reduced(8, 9);
        r.removeFromLeft(208); // Brand header

        fileButton.setBounds(r.removeFromLeft(58));
        r.removeFromLeft(6);
        undoButton.setBounds(r.removeFromLeft(28));
        r.removeFromLeft(4);
        redoButton.setBounds(r.removeFromLeft(28));

        audioButton.setBounds(r.removeFromRight(68));
        r.removeFromRight(6);
        scanButton.setBounds(r.removeFromRight(92));
        r.removeFromRight(10);
        dspLabel.setBounds(r.removeFromRight(76));
        r.removeFromRight(12);

        devicePill.setBounds(r.withSizeKeepingCentre(juce::jmin(420, r.getWidth()), r.getHeight()));
    }

    void TopBarComponent::refreshTelemetry()
    {
        devicePill.setButtonText(engine.getActiveDeviceSummary());
        const int dsp = juce::roundToInt(engine.getDspLoadPercent());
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
        m.addItem(3, engine.isSimulatedMode() ? "Switch to Hardware ASIO / WASAPI" : "Switch to Simulated 8x8 Interface");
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
                engine.setSimulatedMode(!engine.isSimulatedMode());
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
