#pragma once

#include <JuceHeader.h>
#include <functional>

namespace skelly
{
    struct UpdateInfo
    {
        bool updateAvailable = false;
        juce::String latestVersion;
        juce::String downloadUrl;
        juce::String releaseNotes;
    };

    class AutoUpdater
    {
    public:
        // Queries GitHub Releases JSON API asynchronously (no account/token required)
        static void checkForUpdatesAsync(const juce::String& githubOwnerRepo,
                                         std::function<void(UpdateInfo)> callback);
    };
} // namespace skelly
