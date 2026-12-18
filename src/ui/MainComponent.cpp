#include "MainComponent.h"
#include "SkellyLookAndFeel.h"

namespace skelly
{
    MainComponent::AddInputPanel::AddInputPanel()
    {
        mic.setTooltip("Show the next input strip and name it Mic; this does not change the interface mode");
        line.setTooltip("Show the next input strip and name it Line; this does not change the interface mode");
        mic.setColour(juce::TextButton::textColourOffId, palette::emerald);
        mic.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff19211d));
        line.setColour(juce::TextButton::textColourOffId, palette::iceCyan);
        line.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff171e22));
        addAndMakeVisible(mic);
        addAndMakeVisible(line);
    }

    void MainComponent::AddInputPanel::paint(juce::Graphics& g)
    {
        auto box = getLocalBounds().toFloat().reduced(0.5f);
        SkellyLookAndFeel::drawRackPanel(g, box, true);
        if (auto* lf = dynamic_cast<SkellyLookAndFeel*>(&getLookAndFeel()))
        {
            lf->drawHexScrew(g, box.getX() + 10.0f, box.getY() + 10.0f, 5.5f);
            lf->drawHexScrew(g, box.getRight() - 10.0f, box.getBottom() - 10.0f, 5.5f);
        }
        g.setColour(palette::borderLight.withAlpha(0.68f));
        g.drawRoundedRectangle(box.reduced(7.0f), 3.0f, 0.75f);
        const auto cy = getHeight() / 2 - 32;
        const auto cx = getWidth() / 2;
        g.setColour(palette::bgPanel);
        g.fillEllipse(static_cast<float>(cx - 15), static_cast<float>(cy - 30), 30.0f, 30.0f);
        g.setColour(palette::borderLight);
        g.drawEllipse(static_cast<float>(cx - 15), static_cast<float>(cy - 30), 30.0f, 30.0f, 1.0f);
        g.setColour(palette::iceCyan);
        g.setFont(juce::FontOptions(18.0f));
        g.drawText("+", cx - 15, cy - 30, 30, 28, juce::Justification::centred);
        g.setColour(palette::textPrimary);
        g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
        g.drawText("ADD INPUT", 6, cy + 9, getWidth() - 12, 17, juce::Justification::centred);
        g.setColour(palette::textMuted);
        g.setFont(juce::FontOptions(10.0f));
        g.drawText(juce::String(remaining) + (remaining == 1 ? " SLOT FREE" : " SLOTS FREE"),
                   8, cy + 29, getWidth() - 16, 15, juce::Justification::centred);
    }

    void MainComponent::AddInputPanel::resized()
    {
        const int y = getHeight() / 2 + 24;
        mic.setBounds(15, y, getWidth() - 30, 24);
        line.setBounds(15, y + 29, getWidth() - 30, 24);
    }

    MainComponent::MainComponent(AudioEngine& engineRef)
        : engine(engineRef), topBar(engineRef), masterSection(engineRef)
    {
        addAndMakeVisible(topBar);
        rackViewport.setViewedComponent(&rack, false);
        rackViewport.setScrollBarsShown(false, true);
        rackViewport.setScrollBarThickness(9);
        addAndMakeVisible(rackViewport);
        rackStatus.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        rackStatus.setColour(juce::Label::textColourId, palette::textSecondary);
        addAndMakeVisible(rackStatus);
        for (int i = 0; i < kNumConsoleChannels; ++i)
        {
            strips[static_cast<size_t>(i)] = std::make_unique<ChannelStripComponent>(engineRef, i);
            rack.addChildComponent(*strips[static_cast<size_t>(i)]);
        }
        rack.addChildComponent(addPanel);
        addPanel.mic.onClick = [this]() { addInput(false); };
        addPanel.line.onClick = [this]() { addInput(true); };
        addAndMakeVisible(masterSection);
        setSize(700, 565);
        startTimerHz(30);
    }

    void MainComponent::addInput(bool line)
    {
        const int next = engine.getActiveChannelCount();
        if (next >= kNumConsoleChannels) return;
        const juce::String prefix = line ? "Line " : "Mic ";
        int highest = 0;
        for (int i = 0; i < next; ++i)
        {
            const auto name = engine.getChannel(i).getName();
            if (name.startsWithIgnoreCase(prefix))
                highest = juce::jmax(highest, name.substring(prefix.length()).getIntValue());
        }
        engine.getChannel(next).setName(prefix + juce::String(highest + 1));
        engine.setActiveChannelCount(next + 1);
        layoutRack();
        rackViewport.setViewPosition(rack.getWidth(), 0);
    }

    void MainComponent::rebuildChassisCache()
    {
        const int w = getWidth();
        const int h = getHeight();
        if (w <= 0 || h <= 0)
            return;

        cachedChassisBg = juce::Image(juce::Image::RGB, w, h, true);
        juce::Graphics cg(cachedChassisBg);
        cg.setGradientFill(juce::ColourGradient(juce::Colour(0xff16171a), 0.0f, 40.0f,
            palette::bgChassis, static_cast<float>(w) * 0.6f, static_cast<float>(h), false));
        cg.fillAll();
        // Cache a restrained anodized brush pattern. No per-frame texture work.
        for (int y = 52; y < h; ++y)
        {
            const float alpha = (y * 17 % 11 == 0) ? 0.010f : (y % 3 == 0 ? 0.004f : 0.0f);
            if (alpha <= 0.0f) continue;
            cg.setColour(juce::Colours::white.withAlpha(alpha));
            cg.drawHorizontalLine(y, 0.0f, static_cast<float>(w));
        }
    }

    void MainComponent::paint(juce::Graphics& g)
    {
        if (cachedChassisBg.isValid())
            g.drawImageAt(cachedChassisBg, 0, 0);
        else
            g.fillAll(palette::bgChassis);
        const auto seam = rackViewport.getBounds().getRight() + 4;
        g.setColour(palette::borderDark);
        g.drawVerticalLine(seam, 57.0f, static_cast<float>(getHeight() - 8));
    }

    void MainComponent::resized()
    {
        rebuildChassisCache();

        auto r = getLocalBounds();
        const bool compact = getWidth() < 900 || getHeight() < 490;
        topBar.setBounds(r.removeFromTop(51));

        r = r.reduced(compact ? 8 : 14, compact ? 5 : 10);
        masterSection.setBounds(r.removeFromRight(compact ? 190 : 242));
        r.removeFromRight(8);

        auto rackBar = r.removeFromTop(compact ? 19 : 25);
        rackStatus.setBounds(rackBar.reduced(4, 0));
        rackViewport.setBounds(r.withTrimmedTop(4));
        layoutRack();
        topBar.refreshTelemetry();
        masterSection.refreshTelemetry();
    }

    void MainComponent::layoutRack()
    {
        const bool compact = getWidth() < 900 || getHeight() < 490;
        const int minStripWidth = compact ? 124 : 150;
        const int maxStripWidth = compact ? 179 : 213;
        const int active = juce::jlimit(1, kNumConsoleChannels, engine.getActiveChannelCount());
        lastActive = active;
        const int width = rackViewport.getWidth();
        const int columns = active + (active < kNumConsoleChannels ? 1 : 0);
        const int stripW = juce::jlimit(minStripWidth, maxStripWidth, width / columns);
        const bool scroll = stripW * columns > width;
        const int height = juce::jmax(0, rackViewport.getHeight()
                             - (scroll ? rackViewport.getScrollBarThickness() : 0));
        rack.setSize(stripW * columns, height);
        for (int i = 0; i < kNumConsoleChannels; ++i)
        {
            auto& strip = *strips[static_cast<size_t>(i)];
            strip.setVisible(i < active);
            if (i < active)
            {
                strip.setBounds(juce::Rectangle<int>(i * stripW, 0, stripW, height).reduced(3, 2));
                strip.refreshTelemetry();
            }
        }
        addPanel.setVisible(active < kNumConsoleChannels);
        if (addPanel.isVisible())
        {
            addPanel.remaining = kNumConsoleChannels - active;
            addPanel.setBounds(juce::Rectangle<int>(active * stripW, 0, stripW, height).reduced(3, 2));
            addPanel.repaint();
        }
        rackStatus.setText("INPUTS   /   " + juce::String(active) + " OF "
                           + juce::String(kNumConsoleChannels) + (scroll ? "   /   SCROLL FOR MORE" : ""),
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
