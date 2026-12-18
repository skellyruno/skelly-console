#include "MainComponent.h"
#include "SkellyLookAndFeel.h"

namespace skelly
{
    MainComponent::MainComponent(AudioEngine& engineRef)
        : engine(engineRef), topBar(engineRef), masterSection(engineRef)
    {
        addAndMakeVisible(topBar);
        rackViewport.setViewedComponent(&rack, false);
        rackViewport.setScrollBarsShown(false, true);
        addAndMakeVisible(rackViewport);
        rackStatus.setFont(juce::FontOptions(11.0f, juce::Font::bold));
        rackStatus.setColour(juce::Label::textColourId, palette::emerald);
        addAndMakeVisible(rackStatus);
        addChannelButton.setTooltip("Show the next physical input channel");
        for (int i = 0; i < kNumConsoleChannels; ++i)
        {
            strips[static_cast<size_t>(i)] = std::make_unique<ChannelStripComponent>(engineRef, i);
            rack.addChildComponent(*strips[static_cast<size_t>(i)]);
        }
        addChannelButton.onClick = [this]()
        {
            const int cur = engine.getActiveChannelCount();
            if (cur < kNumConsoleChannels)
            {
                engine.setActiveChannelCount(cur + 1);
                layoutRack();
                rackViewport.setViewPosition(rack.getWidth(), 0);
            }
        };
        addAndMakeVisible(addChannelButton);
        addAndMakeVisible(masterSection);

        setSize(680, 410);
        startTimerHz(30); // UI telemetry is independent of the audio thread.
    }

    void MainComponent::rebuildChassisCache()
    {
        const int w = getWidth();
        const int h = getHeight();
        if (w <= 0 || h <= 0)
            return;

        cachedChassisBg = juce::Image(juce::Image::RGB, w, h, true);
        juce::Graphics cg(cachedChassisBg);
        cg.setGradientFill(juce::ColourGradient(juce::Colour(0xff182117), 0.0f, 40.0f,
            palette::bgChassis, static_cast<float>(w) * 0.6f, static_cast<float>(h), false));
        cg.fillAll();
        cg.setColour(palette::emerald.withAlpha(0.035f));
        for (int x = 16; x < w; x += 20)
            for (int y = 72; y < h; y += 20)
                cg.fillRect(x, y, 1, 1);
    }

    void MainComponent::paint(juce::Graphics& g)
    {
        if (cachedChassisBg.isValid())
            g.drawImageAt(cachedChassisBg, 0, 0);
        else
            g.fillAll(palette::bgChassis);
    }

    void MainComponent::resized()
    {
        rebuildChassisCache();

        auto r = getLocalBounds();
        const bool compact = getWidth() < 900 || getHeight() < 490;
        topBar.setBounds(r.removeFromTop(compact ? 54 : 48));

        r = r.reduced(compact ? 8 : 14, compact ? 5 : 10);
        masterSection.setBounds(r.removeFromRight(compact ? 177 : 238));
        r.removeFromRight(8);

        auto rackBar = r.removeFromTop(compact ? 25 : 32);
        addChannelButton.setBounds(rackBar.removeFromRight(96).reduced(0, 2));
        rackStatus.setBounds(rackBar.reduced(4, 0));
        rackViewport.setBounds(r.withTrimmedTop(4));
        layoutRack();
    }

    void MainComponent::layoutRack()
    {
        const bool compact = getWidth() < 900 || getHeight() < 490;
        const int minStripWidth = compact ? 104 : 156;
        const int maxStripWidth = compact ? 128 : 186;
        const int active = juce::jlimit(1, kNumConsoleChannels, engine.getActiveChannelCount());
        lastActive = active;
        const int width = rackViewport.getWidth();
        const int stripW = juce::jlimit(minStripWidth, maxStripWidth, width / active);
        const bool scroll = stripW * active > width;
        const int height = juce::jmax(0, rackViewport.getHeight()
                             - (scroll ? rackViewport.getScrollBarThickness() : 0));
        rack.setSize(stripW * active, height);
        for (int i = 0; i < kNumConsoleChannels; ++i)
        {
            auto& strip = *strips[static_cast<size_t>(i)];
            strip.setVisible(i < active);
            if (i < active)
                strip.setBounds(juce::Rectangle<int>(i * stripW, 0, stripW, height).reduced(3, 2));
        }
        addChannelButton.setEnabled(active < kNumConsoleChannels);
        rackStatus.setText("INPUTS   /   " + juce::String(active) + " OF "
                           + juce::String(kNumConsoleChannels) + (scroll ? "   /   SCROLL" : ""),
                           juce::dontSendNotification);
    }

    void MainComponent::timerCallback()
    {
        if (engine.getActiveChannelCount() != lastActive)
            layoutRack();
        topBar.refreshTelemetry();
        for (auto& strip : strips)
            if (strip->isVisible())
                strip->refreshTelemetry();
        masterSection.refreshTelemetry();
    }
} // namespace skelly
