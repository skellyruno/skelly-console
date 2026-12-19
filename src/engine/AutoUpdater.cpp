#include "AutoUpdater.h"

namespace skelly
{
    void AutoUpdater::checkForUpdatesAsync(const juce::String& githubOwnerRepo,
                                           std::function<void(UpdateInfo)> callback)
    {
        juce::Thread::launch([githubOwnerRepo, cb = std::move(callback)]()
        {
            UpdateInfo info;
            const juce::URL url("https://api.github.com/repos/" + githubOwnerRepo + "/releases/latest");
            auto options = juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress)
                               .withConnectionTimeoutMs(4000)
                               .withExtraHeaders("User-Agent: SkellyConsole/" SKELLY_VERSION_STRING "\r\n");

            if (auto stream = url.createInputStream(options))
            {
                const auto body = stream->readEntireStreamAsString();
                const auto json = juce::JSON::parse(body);
                if (auto* obj = json.getDynamicObject())
                {
                    const auto tag = obj->getProperty("tag_name").toString().trimCharactersAtStart("vV");
                    info.latestVersion = tag;
                    info.downloadUrl   = obj->getProperty("html_url").toString();
                    info.releaseNotes  = obj->getProperty("body").toString();
                    info.updateAvailable = tag.isNotEmpty() && (tag != juce::String(SKELLY_VERSION_STRING));
                }
            }

            if (cb)
                juce::MessageManager::callAsync([cb, info]() { cb(info); });
        });
    }
} // namespace skelly
