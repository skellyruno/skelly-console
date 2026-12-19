#include <JuceHeader.h>
#include "engine/AudioEngine.h"
#include "ui/MainComponent.h"
#include "ui/SkellyLookAndFeel.h"
#if JUCE_WINDOWS
#include <windows.h>
#include <dwmapi.h>
#endif

class SkellyConsoleApplication final : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override    { return "Skelly Console"; }
    const juce::String getApplicationVersion() override { return SKELLY_VERSION_STRING; }
    bool moreThanOneInstanceAllowed() override          { return false; }

    void initialise(const juce::String& commandLine) override
    {
        const auto cleanCli = commandLine.trim().unquoted().trim();
        if (cleanCli.startsWith("--ui-smoke-dir="))
        {
            const auto rawPath = cleanCli.fromFirstOccurrenceOf("=", false, false)
                                         .trim()
                                         .trimCharactersAtStart("\"")
                                         .trimCharactersAtEnd("\"")
                                         .trim();
            setApplicationReturnValue(renderUiSmoke(juce::File(rawPath)) ? 0 : 1);
            quit();
            return;
        }
        juce::PropertiesFile::Options opts;
        opts.applicationName     = "SkellyConsole";
        opts.filenameSuffix      = ".settings";
        opts.folderName          = "Skelly Audio/Skelly Console";
        opts.osxLibrarySubFolder = "Application Support";
        appProperties.setStorageParameters(opts);

        lookAndFeel = std::make_unique<skelly::SkellyLookAndFeel>();
        if (auto* props = appProperties.getUserSettings())
        {
            const int savedTheme = props->getIntValue("consoleTheme", 0);
            lookAndFeel->setTheme(static_cast<skelly::ConsoleTheme>(savedTheme));
        }
        juce::LookAndFeel::setDefaultLookAndFeel(lookAndFeel.get());

        engine = std::make_unique<skelly::AudioEngine>();
        engine->initialise();

        // Load session passed via .skellyconsole double-click, or auto-restore last session
        const auto cliFile = juce::File(commandLine.unquoted().trim());
        const auto lastSession = getAutoSessionFile();
        if (cliFile.existsAsFile() && cliFile.hasFileExtension(".skellyconsole"))
            engine->loadSessionFromFile(cliFile);
        else if (lastSession.existsAsFile() && engine->loadSessionFromFile(lastSession))
        {
            auto& first = engine->getChannel(0);
            auto& second = engine->getChannel(1);
            // Only migrate the old unmodified startup pair, never names in an explicitly opened file.
            if (first.getName() == "Mic 1 (vocal)" && second.getName() == "Mic 2 (bass)")
            {
                first.setName("Mic 1 (Vocal)");
                second.setName("Line 1 (Instrumental)");
            }
        }

        mainWindow = std::make_unique<MainWindow>(getApplicationName(), *engine, appProperties);
    }

    void anotherInstanceStarted(const juce::String& commandLine) override
    {
        if (mainWindow != nullptr)
        {
            mainWindow->setMinimised(false);
            mainWindow->toFront(true);
        }
        const auto cliFile = juce::File(commandLine.unquoted().trim());
        if (engine != nullptr && cliFile.existsAsFile() && cliFile.hasFileExtension(".skellyconsole"))
            engine->loadSessionFromFile(cliFile);
    }

    void unhandledException(const std::exception* e, const juce::String& sourceFilename, int lineNumber) override
    {
        const auto logFile = getAppDataDir().getChildFile("crash.log");
        logFile.getParentDirectory().createDirectory();
        logFile.appendText(juce::Time::getCurrentTime().toISO8601(true)
                           + " | Unhandled exception at " + sourceFilename + ":" + juce::String(lineNumber)
                           + " | " + (e != nullptr ? juce::String(e->what()) : "unknown") + "\n");
    }

    void shutdown() override
    {
        if (mainWindow != nullptr)
        {
            if (auto* props = appProperties.getUserSettings())
            {
                props->setValue("studioWindowBoundsV4", mainWindow->getWindowStateAsString());
                props->saveIfNeeded();
            }
            mainWindow = nullptr;
        }
        if (engine != nullptr)
        {
            const auto autoFile = getAutoSessionFile();
            autoFile.getParentDirectory().createDirectory();
            engine->saveSessionToFile(autoFile);
            engine->shutdown();
            engine = nullptr;
        }
        juce::LookAndFeel::setDefaultLookAndFeel(nullptr);
        lookAndFeel = nullptr;
        appProperties.closeFiles();
    }

    void systemRequestedQuit() override { quit(); }

private:
    static bool renderUiSmoke(const juce::File& output)
    {
        if (output.createDirectory().failed())
            return false;
        skelly::SkellyLookAndFeel theme;
        skelly::AudioEngine inactiveEngine;
        inactiveEngine.initialise();
        if (inactiveEngine.isAudioRunning() || inactiveEngine.isSimulatedMode()
            || inactiveEngine.getDeviceManager().getCurrentAudioDevice() != nullptr
            || !inactiveEngine.getActiveDeviceSummary().startsWith("INPUT OFF")
            || inactiveEngine.getChannel(0).getName() != "Mic 1 (Vocal)"
            || inactiveEngine.getChannel(1).getName() != "Line 1 (Instrumental)")
            return false;
        skelly::MainComponent mixer(inactiveEngine);
        mixer.setLookAndFeel(&theme);
        juce::PNGImageFormat png;
        auto capture = [&](const char* name, int inputs, int width, int height, float scale = 1.0f)
        {
            inactiveEngine.setActiveChannelCount(inputs);
            mixer.setSize(width, height);
            mixer.resized(); // Refresh even when the fixture uses the default window size.
            auto stream = output.getChildFile(name).createOutputStream();
            const auto image = mixer.createComponentSnapshot(mixer.getLocalBounds(), true, scale);
            return stream != nullptr && image.isValid() && image.getWidth() == juce::roundToInt(width * scale)
                && image.getHeight() == juce::roundToInt(height * scale) && png.writeImageToStream(image, *stream);
        };
        using Strip = skelly::ChannelStripComponent;
        static_assert(!Strip::useCondensedFxBank(400, 8) && !Strip::useCondensedFxBank(330, 2)
                       && Strip::useCondensedFxBank(330, 3) && Strip::useCondensedFxBank(330, 8));
        bool passed = capture("console-wide.png", 4, 1221, 688)
                   && capture("console-compact-eight.png", 8, 755, 455)
                   && capture("console-minimum.png", 8, 710, 422);
        auto* next = dynamic_cast<juce::Button*>(mixer.findChildWithID("rack-right"));
        auto* previous = dynamic_cast<juce::Button*>(mixer.findChildWithID("rack-left"));
        const auto* range = dynamic_cast<const juce::Label*>(mixer.findChildWithID("rack-range"));
        passed = passed && next != nullptr && previous != nullptr && range != nullptr;
        if (passed)
        {
            const auto before = range->getText();
            passed = next->isEnabled() && !previous->isEnabled() && before.contains("View 01-");
            next->onClick();
            passed = passed && previous->isEnabled() && range->getText().contains("View 02-")
                     && capture("console-rack-paged.png", 8, 710, 422);
            previous->onClick();
            passed = passed && range->getText() == before;
        }
        passed = passed && capture("console-studio-default.png", 2, 777, 627)
                        && capture("console-studio-125.png", 2, 777, 627, 1.25f)
                        && capture("console-studio-150.png", 2, 777, 627, 1.50f);
        // Verify click-to-cycle themes render cleanly
        theme.cycleTheme();
        mixer.applyTheme();
        passed = passed && theme.getTheme() == skelly::ConsoleTheme::uadAmber
                        && capture("console-theme-amber.png", 2, 777, 627);
        theme.cycleTheme();
        mixer.applyTheme();
        passed = passed && theme.getTheme() == skelly::ConsoleTheme::arcticSlate
                        && capture("console-theme-slate.png", 2, 777, 627);
        theme.cycleTheme();
        mixer.applyTheme();
        passed = passed && theme.getTheme() == skelly::ConsoleTheme::skellyGreen;
        inactiveEngine.getChannel(0).setInputGainDb(5.5f);
        inactiveEngine.getChannel(0).setFaderDb(-8.0f);
        inactiveEngine.getChannel(0).setMonitorEnabled(false);
        inactiveEngine.getChannel(1).setPan(0.36f);
        inactiveEngine.setOutputLevelDb(-6.0f);
        inactiveEngine.setMute(true);
        passed = passed && capture("console-restored-controls.png", 2, 777, 627);
        const auto find = [](auto&& self, const juce::Component& root, const char* id) -> const juce::Component*
        {
            if (root.getComponentID() == id) return &root;
            for (auto* child : root.getChildren())
                if (const auto* found = self(self, *child, id)) return found;
            return nullptr;
        };
        const auto labelIs = [&](const char* id, const char* expected)
        {
            const auto* label = dynamic_cast<const juce::Label*>(find(find, mixer, id));
            return label != nullptr && label->getText() == expected;
        };
        const auto buttonIs = [&](const char* id, bool expected)
        {
            const auto* button = dynamic_cast<const juce::Button*>(find(find, mixer, id));
            return button != nullptr && button->getToggleState() == expected;
        };
        passed = passed && labelIs("input-gain-0", "5.5 dB") && labelIs("cue-fader-0", "-8.0 dB")
                        && labelIs("monitor-level", "-6.0 dB") && buttonIs("cue-monitor-0", false)
                        && buttonIs("monitor-mute", true);
        inactiveEngine.getChannel(0).setInputGainDb(0.0f);
        inactiveEngine.getChannel(0).setFaderDb(0.0f);
        inactiveEngine.getChannel(0).setMonitorEnabled(true);
        inactiveEngine.getChannel(1).setPan(0.0f);
        inactiveEngine.setOutputLevelDb(0.0f);
        inactiveEngine.setMute(false);
        inactiveEngine.setSimulatedMode(true);
        // The simulation worker starts asynchronously. Capture observed audio, not its initial zero state.
        const auto simulationDeadline = juce::Time::getMillisecondCounterHiRes() + 1200.0;
        while (juce::jmax(inactiveEngine.getOutputPeakL(), inactiveEngine.getOutputPeakR()) <= 0.001f
               && juce::Time::getMillisecondCounterHiRes() < simulationDeadline)
            juce::Thread::sleep(5);
        passed = passed && juce::jmax(inactiveEngine.getOutputPeakL(), inactiveEngine.getOutputPeakR()) > 0.001f
                        && inactiveEngine.isAudioRunning() && inactiveEngine.isSimulatedMode()
                        && inactiveEngine.getDeviceManager().getCurrentAudioDevice() == nullptr
                        && capture("console-interface-simulated.png", 2, 777, 627);
        inactiveEngine.stopAudio();
        passed = passed && !inactiveEngine.isAudioRunning();
        mixer.setLookAndFeel(nullptr);
        return passed;
    }

    static void darkWindowFrame(juce::ComponentPeer* peer)
    {
       #if JUCE_WINDOWS
        if (peer == nullptr) return;
        HIGHCONTRASTW contrast {};
        contrast.cbSize = sizeof(contrast);
        if (::SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(contrast), &contrast, 0)
            && (contrast.dwFlags & HCF_HIGHCONTRASTON) != 0)
            return;
        const auto hwnd = static_cast<HWND>(peer->getNativeHandle());
        if (hwnd == nullptr) return;
        const BOOL dark = TRUE;
        const auto cap = skelly::palette::bgRailBottom;
        const auto txt = skelly::palette::textPrimary;
        const auto brd = skelly::palette::borderLight;
        const COLORREF caption = RGB(cap.getRed(), cap.getGreen(), cap.getBlue());
        const COLORREF text = RGB(txt.getRed(), txt.getGreen(), txt.getBlue());
        const COLORREF border = RGB(brd.getRed(), brd.getGreen(), brd.getBlue());
        ::DwmSetWindowAttribute(hwnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &dark, sizeof(dark));
        ::DwmSetWindowAttribute(hwnd, DWMWA_CAPTION_COLOR, &caption, sizeof(caption));
        ::DwmSetWindowAttribute(hwnd, DWMWA_TEXT_COLOR, &text, sizeof(text));
        ::DwmSetWindowAttribute(hwnd, DWMWA_BORDER_COLOR, &border, sizeof(border));
       #else
        juce::ignoreUnused(peer);
       #endif
    }

    static juce::File getAppDataDir()
    {
        return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
            .getChildFile("Skelly Audio")
            .getChildFile("Skelly Console");
    }

    static juce::File getAutoSessionFile()
    {
        return getAppDataDir().getChildFile("last_session.skellyconsole");
    }

    class MainWindow final : public juce::DocumentWindow
    {
    public:
        MainWindow(const juce::String& name, skelly::AudioEngine& audioEngine, juce::ApplicationProperties& props)
            : DocumentWindow(name + " v" + juce::String(SKELLY_VERSION_STRING),
                             juce::Colour(0xff06080a),
                             DocumentWindow::allButtons)
        {
            auto* content = new skelly::MainComponent(audioEngine);
            content->onThemeChanged = [this, &props](skelly::ConsoleTheme t)
            {
                if (auto* userProps = props.getUserSettings())
                {
                    userProps->setValue("consoleTheme", static_cast<int>(t));
                    userProps->saveIfNeeded();
                }
                setBackgroundColour(skelly::palette::bgChassis);
                if (auto* peer = getPeer())
                    darkWindowFrame(peer);
            };
            setUsingNativeTitleBar(true);
            setContentOwned(content, true);
            setResizable(true, true);
            setResizeLimits(710, 422, 3840, 2160);

            bool restored = false;
            if (auto* userProps = props.getUserSettings())
            {
                const auto saved = userProps->getValue("studioWindowBoundsV4");
                if (saved.isNotEmpty())
                    restored = restoreWindowStateFromString(saved);
            }
            if (!restored)
                centreWithSize(777, 627);

            setVisible(true);
            if (auto* peer = getPeer())
            {
                peer->setIcon(skelly::SkellyLookAndFeel::getEmblem());
                darkWindowFrame(peer);
            }
        }

        void closeButtonPressed() override
        {
            juce::JUCEApplication::getInstance()->systemRequestedQuit();
        }
    };

    juce::ApplicationProperties appProperties;
    std::unique_ptr<skelly::SkellyLookAndFeel> lookAndFeel;
    std::unique_ptr<skelly::AudioEngine> engine;
    std::unique_ptr<MainWindow> mainWindow;
};

START_JUCE_APPLICATION(SkellyConsoleApplication)
