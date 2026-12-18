#include "MainComponent.h"
#include "SkellyLookAndFeel.h"

namespace skelly
{
    MainComponent::AddInputPanel::AddInputPanel()
    {
        mic.setTooltip("Show the next input strip and name it Mic; this does not change the interface mode");
        line.setTooltip("Show the next input strip and name it Line; this does not change the interface mode");
        mic.setColour(juce::TextButton::textColourOffId, palette::textPrimary);
        mic.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff19211d));
        line.setColour(juce::TextButton::textColourOffId, palette::iceCyan.brighter(0.25f));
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
        g.setColour(palette::edge.withAlpha(0.23f));
        g.drawHorizontalLine(33, 13.0f, box.getRight() - 13.0f);
        g.setColour(palette::textMuted);
        g.setFont(palette::print(8.5f, juce::Font::bold));
        g.drawText("INPUT EXPANSION", 9, 14, getWidth() - 18, 14, juce::Justification::centred);
        for (int i = 0; i < kNumConsoleChannels; ++i)
        {
            const float mid = static_cast<float>(getWidth()) / 2.0f;
            g.setColour(i < kNumConsoleChannels - remaining ? palette::iceCyan.withAlpha(0.57f)
                                                          : palette::borderLight);
            g.fillRoundedRectangle(mid - 31.0f + 8.0f * static_cast<float>(i),
                                   static_cast<float>(getHeight() - 25), 5.0f, 2.5f, 0.6f);
        }
        const auto cy = getHeight() / 2 - 35;
        const auto cx = static_cast<float>(getWidth()) * 0.5f;
        juce::Path jack;
        jack.addEllipse(cx - 8.5f, static_cast<float>(cy - 22), 17.0f, 17.0f);
        g.setColour(palette::bgBay);
        g.fillPath(jack);
        g.setColour(palette::edge.withAlpha(0.60f));
        g.strokePath(jack, juce::PathStrokeType(1.2f));
        g.fillEllipse(cx - 2.25f, static_cast<float>(cy) - 15.5f, 4.5f, 4.5f);
        g.setColour(palette::textPrimary);
        g.setFont(palette::print(14.0f, juce::Font::bold));
        g.drawText("Add a strip", 8, cy + 7, getWidth() - 16, 20, juce::Justification::centred);
        g.setColour(palette::textMuted);
        g.setFont(palette::digits(10.0f));
        g.drawText(juce::String(remaining) + (remaining == 1 ? " free slot" : " free slots"),
                   8, getHeight() - 43, getWidth() - 16, 15, juce::Justification::centred);
    }

    void MainComponent::AddInputPanel::resized()
    {
        const int y = getHeight() / 2 + 1;
        const int w = juce::jmin(114, getWidth() - 25);
        const int x = (getWidth() - w) / 2;
        mic.setBounds(x, y, w, 25);
        line.setBounds(x, y + 30, w, 25);
    }

    MainComponent::MainComponent(AudioEngine& engineRef)
        : engine(engineRef), topBar(engineRef), masterSection(engineRef)
    {
        addAndMakeVisible(topBar);
        rackViewport.setViewedComponent(&rack, false);
        rackViewport.setScrollBarsShown(false, true);
        rackViewport.setScrollBarThickness(9);
        addAndMakeVisible(rackViewport);
        rackStatus.setFont(palette::print(10.0f, juce::Font::bold));
        rackStatus.setComponentID("rack-range");
        rackStatus.setTooltip("Shows which input strips are in view");
        rackLeft.setComponentID("rack-left");
        rackRight.setComponentID("rack-right");
        rackLeft.setTitle("Previous input strip");
        rackRight.setTitle("Next input strip");
        rackLeft.setTooltip("Scroll left one input strip");
        rackRight.setTooltip("Scroll right one input strip");
        rackLeft.onClick = [this]() { moveRack(-1); };
        rackRight.onClick = [this]() { moveRack(1); };
        addChildComponent(rackLeft);
        addChildComponent(rackRight);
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
        const auto strip = strips[static_cast<size_t>(next)]->getBounds();
        const int visible = rackViewport.getMaximumVisibleWidth();
        rackViewport.setViewPosition(juce::jmax(0, strip.getRight() + 3 - visible), 0);
        updateRackStatus();
    }

    void MainComponent::rebuildChassisCache()
    {
        const int w = getWidth();
        const int h = getHeight();
        if (w <= 0 || h <= 0)
            return;

        cachedChassisBg = juce::Image(juce::Image::RGB, w, h, true);
        juce::Graphics cg(cachedChassisBg);
        cg.setGradientFill(juce::ColourGradient(juce::Colour(0xff141a1e), 0.0f, 40.0f,
            palette::bgChassis, static_cast<float>(w) * 0.6f, static_cast<float>(h), false));
        cg.fillAll();
        cg.setColour(juce::Colours::black.withAlpha(0.45f));
        cg.drawHorizontalLine(h - 1, 0.0f, static_cast<float>(w));
        // Cache a restrained anodized brush pattern. No per-frame texture work.
        for (int y = 52; y < h; ++y)
        {
            const float alpha = (y * 17 % 19 == 0) ? 0.009f : (y % 4 == 0 ? 0.003f : 0.0f);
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
        g.setColour(palette::edge.withAlpha(0.21f));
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
        rackRight.setBounds(rackBar.removeFromRight(26).reduced(1, 0));
        rackLeft.setBounds(rackBar.removeFromRight(26).reduced(1, 0));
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
        rackLeft.setVisible(scroll);
        rackRight.setVisible(scroll);
        updateRackStatus();
    }

    void MainComponent::moveRack(int direction)
    {
        const int width = juce::jmax(1, strips[0]->getWidth() + 6);
        const int x = rackViewport.getViewPositionX();
        const int target = direction > 0 ? ((x / width) + 1) * width : ((juce::jmax(0, x - 1)) / width) * width;
        rackViewport.setViewPosition(target, 0);
        updateRackStatus();
    }

    void MainComponent::updateRackStatus()
    {
        const auto current = rackViewport.getViewArea();
        const int active = engine.getActiveChannelCount();
        int first = active, last = -1;
        for (int i = 0; i < active; ++i)
        {
            const auto box = strips[static_cast<size_t>(i)]->getBounds();
            const auto exposed = box.getIntersection(current).getWidth();
            if (exposed * 2 >= box.getWidth() && exposed > 0) { first = juce::jmin(first, i); last = i; }
        }
        const bool overflow = rack.getWidth() > rackViewport.getWidth();
        rackLeft.setEnabled(current.getX() > 0);
        rackRight.setEnabled(current.getRight() < rack.getWidth());
        auto label = juce::String("Input rack   ") + juce::String(active) + "/" + juce::String(kNumConsoleChannels);
        if (overflow && last >= first)
            label += "    |    View " + juce::String(first + 1).paddedLeft('0', 2)
                   + "-" + juce::String(last + 1).paddedLeft('0', 2);
        rackStatus.setText(label, juce::dontSendNotification);
    }

    void MainComponent::timerCallback()
    {
        if (engine.getActiveChannelCount() != lastActive)
            layoutRack();
        else if (rackRight.isVisible()) updateRackStatus();
        topBar.refreshTelemetry();
        for (auto& strip : strips)
            if (strip->isVisible())
                strip->refreshTelemetry();
        masterSection.refreshTelemetry();
    }
} // namespace skelly
