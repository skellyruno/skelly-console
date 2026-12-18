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
        if (commandLine.startsWith("--ui-smoke-dir="))
        {
            const auto output = juce::File(commandLine.fromFirstOccurrenceOf("=", false, false).unquoted());
            setApplicationReturnValue(renderUiSmoke(output) ? 0 : 1);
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
                props->setValue("studioWindowBoundsV3", mainWindow->getWindowStateAsString());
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
        auto capture = [&](const char* name, int inputs, int width, int height)
        {
            inactiveEngine.setActiveChannelCount(inputs);
            mixer.setSize(width, height);
            mixer.resized(); // Refresh even when the fixture uses the default window size.
            auto stream = output.getChildFile(name).createOutputStream();
            const auto image = mixer.createComponentSnapshot(mixer.getLocalBounds());
            return stream != nullptr && image.isValid() && png.writeImageToStream(image, *stream);
        };
        bool passed = capture("console-wide.png", 4, 1100, 620)
                   && capture("console-compact-eight.png", 8, 680, 410)
                   && capture("console-studio-default.png", 2, 700, 565);
        inactiveEngine.setSimulatedMode(true);
        passed = passed && inactiveEngine.isAudioRunning() && inactiveEngine.isSimulatedMode()
                        && inactiveEngine.getDeviceManager().getCurrentAudioDevice() == nullptr
                        && capture("console-interface-simulated.png", 2, 700, 565);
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
        const COLORREF caption = RGB(15, 16, 18);
        const COLORREF text = RGB(237, 236, 231);
        const COLORREF border = RGB(43, 45, 49);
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
            setUsingNativeTitleBar(true);
            setContentOwned(new skelly::MainComponent(audioEngine), true);
            setResizable(true, true);
            setResizeLimits(640, 380, 3840, 2160);

            bool restored = false;
            if (auto* userProps = props.getUserSettings())
            {
                const auto saved = userProps->getValue("studioWindowBoundsV3");
                if (saved.isNotEmpty())
                    restored = restoreWindowStateFromString(saved);
            }
            if (!restored)
                centreWithSize(700, 565);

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
