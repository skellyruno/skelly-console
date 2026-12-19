#include "MainComponent.h"
#include "SkellyLookAndFeel.h"

namespace skelly
{
    MainComponent::ChevronButton::ChevronButton(bool right)
        : juce::Button(right ? "Next strip" : "Previous strip"), isRight(right)
    {
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
        setWantsKeyboardFocus(true);
    }

    void MainComponent::ChevronButton::paintButton(juce::Graphics& g, bool hover, bool pressed)
    {
        const bool enabled = isEnabled();
        getLookAndFeel().drawButtonBackground(g, *this, palette::bgPanel, hover && enabled, pressed && enabled);
        const auto c = getLocalBounds().toFloat().getCentre();
        const float dy = (pressed && enabled) ? 0.6f : 0.0f;
        juce::Path p;
        p.startNewSubPath(isRight ? -2.2f : 2.2f, -4.0f);
        p.lineTo(isRight ? 2.4f : -2.4f, 0.0f);
        p.lineTo(isRight ? -2.2f : 2.2f, 4.0f);
        p.applyTransform(juce::AffineTransform::translation(c.x, c.y + dy));
        g.setColour(!enabled ? palette::textMuted.withAlpha(0.35f)
                             : hover ? palette::emerald : palette::textPrimary);
        g.strokePath(p, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    MainComponent::AddStripButton::AddStripButton(const juce::String& label, bool isLine)
        : juce::Button(label), text(label), line(isLine)
    {
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
        setWantsKeyboardFocus(true);
    }

    void MainComponent::AddStripButton::paintButton(juce::Graphics& g, bool hover, bool pressed)
    {
        const auto accent = line ? palette::iceCyan : palette::emerald;
        auto outer = getLocalBounds().toFloat().reduced(0.5f);
        auto body = outer.translated(0.0f, pressed ? 0.8f : 0.0f).reduced(0.5f);

        g.setColour(juce::Colours::black.withAlpha(0.60f));
        g.fillRoundedRectangle(outer.withTrimmedTop(1.5f), 3.6f);

        juce::ColourGradient fill(palette::bgPanel.brighter(hover ? 0.14f : 0.04f), body.getX(), body.getY(),
                                  palette::bgBay.interpolatedWith(palette::bgPanel, 0.35f), body.getX(), body.getBottom(), false);
        g.setGradientFill(fill);
        g.fillRoundedRectangle(body, 3.5f);

        // Clean uniform button face with NO stray vertical left accent bar.
        g.setColour(hover ? accent.withAlpha(0.11f) : palette::bgPanel.darker(0.10f));
        g.fillRoundedRectangle(body, 3.5f);
        g.setGradientFill(juce::ColourGradient(
            palette::bgPanel.brighter(hover ? 0.14f : 0.04f).interpolatedWith(accent, hover ? 0.08f : 0.0f),
            body.getX(), body.getY(),
            palette::bgBay.interpolatedWith(palette::bgPanel, 0.32f),
            body.getX(), body.getBottom(), false));
        g.fillRoundedRectangle(body, 3.5f);

        const bool focus = hasKeyboardFocus(false);
        g.setColour(focus ? accent : hover ? accent.withAlpha(0.72f) : palette::borderLight.withAlpha(0.84f));
        g.drawRoundedRectangle(body, 3.3f, focus ? 1.0f : 0.78f);

        g.setColour(palette::silver.withAlpha(pressed ? 0.03f : 0.11f));
        g.drawHorizontalLine(juce::roundToInt(body.getY()) + 1, body.getX() + 4.0f, body.getRight() - 4.0f);

        // Centered crisp vector plus sign + role label (zero clutter)
        const juce::Font f(palette::print(11.5f, juce::Font::bold));
        const float textW = juce::GlyphArrangement::getStringWidth(f, text);
        const float totalW = 14.0f + textW;
        const float startX = body.getCentreX() - totalW * 0.5f;
        const float py = body.getCentreY();
        const float px = startX + 4.0f;

        g.setColour(accent.withAlpha(hover ? 1.0f : 0.90f));
        g.drawLine(px - 3.8f, py, px + 3.8f, py, 1.45f);
        g.drawLine(px, py - 3.8f, px, py + 3.8f, 1.45f);

        g.setColour(hover ? palette::textPrimary : palette::textPrimary.withAlpha(0.92f));
        g.setFont(f);
        g.drawText(text, juce::roundToInt(startX + 14.0f), juce::roundToInt(body.getY()),
                   juce::roundToInt(textW + 6.0f), juce::roundToInt(body.getHeight()),
                   juce::Justification::centredLeft);
    }

    MainComponent::AddInputPanel::AddInputPanel()
    {
        mic.setTooltip("Show the next input strip and name it Mic; this does not change the interface mode");
        line.setTooltip("Show the next input strip and name it Line; this does not change the interface mode");
        addAndMakeVisible(mic);
        addAndMakeVisible(line);
    }

    void MainComponent::AddInputPanel::paint(juce::Graphics& g)
    {
        auto box = getLocalBounds().toFloat().reduced(0.5f);
        SkellyLookAndFeel::drawRackPanel(g, box, true);
        // Consistent top-rail hex screws matching every strip & Monitor panel
        if (auto* lf = dynamic_cast<SkellyLookAndFeel*>(&getLookAndFeel()))
        {
            lf->drawHexScrew(g, box.getX() + 11.0f, box.getY() + 11.0f, 6.0f);
            lf->drawHexScrew(g, box.getRight() - 11.0f, box.getY() + 11.0f, 6.0f);
        }
        g.setColour(palette::edge.withAlpha(0.24f));
        g.drawHorizontalLine(36, 14.0f, box.getRight() - 14.0f);
        g.setColour(palette::textMuted);
        g.setFont(palette::print(9.5f, juce::Font::bold));
        g.drawText("INPUT EXPANSION", 10, 15, getWidth() - 20, 16, juce::Justification::centred);

        // Recessed bottom divider grouping slot occupancy cleanly
        g.setColour(palette::edge.withAlpha(0.20f));
        g.drawHorizontalLine(getHeight() - 56, 18.0f, box.getRight() - 18.0f);

        for (int i = 0; i < kNumConsoleChannels; ++i)
        {
            const float mid = static_cast<float>(getWidth()) / 2.0f;
            const bool occupied = i < (kNumConsoleChannels - remaining);
            const float px = mid - 35.0f + 9.0f * static_cast<float>(i);
            const float py = static_cast<float>(getHeight() - 25);
            if (occupied)
            {
                g.setColour(palette::emerald.withAlpha(0.25f));
                g.fillRoundedRectangle(px - 1.0f, py - 1.0f, 7.5f, 5.0f, 1.5f);
            }
            g.setColour(occupied ? palette::emerald.withAlpha(0.90f) : palette::borderLight.withAlpha(0.55f));
            g.fillRoundedRectangle(px, py, 5.5f, 3.0f, 0.9f);
        }

        // Sleek inline/outline Skelly skull emblem above "Add a strip" (no cogwheel/hex nut)
        const float cy = static_cast<float>(getHeight() / 2 - 42);
        const float cx = static_cast<float>(getWidth()) * 0.5f;
        const juce::Rectangle<float> crestBox(cx - 20.0f, cy - 36.0f, 40.0f, 38.0f);
        SkellyLookAndFeel::drawSkellyCrestOutline(g, crestBox, palette::silver.interpolatedWith(palette::emerald, 0.22f));

        g.setColour(palette::textPrimary);
        g.setFont(palette::print(14.5f, juce::Font::bold));
        g.drawText("Add a strip", 8, juce::roundToInt(cy) + 6, getWidth() - 16, 22, juce::Justification::centred);
        g.setColour(palette::textMuted);
        g.setFont(palette::digits(10.5f));
        g.drawText(juce::String(remaining) + (remaining == 1 ? " free slot" : " free slots"),
                   8, getHeight() - 48, getWidth() - 16, 16, juce::Justification::centred);
    }

    void MainComponent::AddInputPanel::resized()
    {
        const int y = getHeight() / 2 + 2;
        const int w = juce::jmin(124, getWidth() - 28);
        const int x = (getWidth() - w) / 2;
        mic.setBounds(x, y, w, 26);
        line.setBounds(x, y + 32, w, 26);
    }

    MainComponent::MainComponent(AudioEngine& engineRef)
        : engine(engineRef), topBar(engineRef), masterSection(engineRef)
    {
        setWantsKeyboardFocus(true);

        topBar.onThemeCycle = [this]()
        {
            if (auto* lf = dynamic_cast<SkellyLookAndFeel*>(&getLookAndFeel()))
            {
                const auto next = lf->cycleTheme();
                applyTheme();
                if (onThemeChanged) onThemeChanged(next);
            }
        };
        addAndMakeVisible(topBar);

        rackViewport.setViewedComponent(&rack, false);
        rackViewport.setScrollBarsShown(false, true);
        rackViewport.setScrollBarThickness(10);
        addAndMakeVisible(rackViewport);

        rackStatus.setFont(palette::print(10.5f, juce::Font::bold));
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
        addAndMakeVisible(rackStatus);
        monitorBarLabel.setText("MONITOR BUS", juce::dontSendNotification);
        monitorBarLabel.setFont(palette::print(9.0f, juce::Font::bold));
        monitorBarLabel.setJustificationType(juce::Justification::centredRight);
        addAndMakeVisible(monitorBarLabel);

        for (int i = 0; i < kNumConsoleChannels; ++i)
        {
            strips[static_cast<size_t>(i)] = std::make_unique<ChannelStripComponent>(engineRef, i);
            rack.addChildComponent(*strips[static_cast<size_t>(i)]);
        }
        rack.addChildComponent(addPanel);
        addPanel.mic.onClick = [this]() { addInput(false); };
        addPanel.line.onClick = [this]() { addInput(true); };
        addAndMakeVisible(masterSection);

        applyTheme();
        setSize(777, 627);
        startTimerHz(30);
    }

    bool MainComponent::keyPressed(const juce::KeyPress& key)
    {
        if (key == juce::KeyPress('z', juce::ModifierKeys::commandModifier, 0))
        {
            if (engine.undo()) { topBar.refreshTelemetry(); return true; }
        }
        if (key == juce::KeyPress('y', juce::ModifierKeys::commandModifier, 0)
            || key == juce::KeyPress('z', juce::ModifierKeys::commandModifier | juce::ModifierKeys::shiftModifier, 0))
        {
            if (engine.redo()) { topBar.refreshTelemetry(); return true; }
        }
        return false;
    }

    void MainComponent::applyTheme()
    {
        rackStatus.setColour(juce::Label::textColourId, palette::textSecondary);
        monitorBarLabel.setColour(juce::Label::textColourId, palette::textMuted);
        addPanel.mic.repaint();
        addPanel.line.repaint();
        addPanel.repaint();
        for (auto& strip : strips)
            strip->applyTheme();
        masterSection.applyTheme();
        topBar.refreshTelemetry();
        topBar.repaint();
        rebuildChassisCache();
        repaint();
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
        engine.pushUndoSnapshot();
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
        cg.setGradientFill(juce::ColourGradient(palette::bgChassisLit, 0.0f, 44.0f,
            palette::bgChassis, static_cast<float>(w) * 0.62f, static_cast<float>(h), false));
        cg.fillAll();

        // Subtle machined vertical rack-ear edge bevels framing the console shell
        cg.setColour(palette::silver.withAlpha(0.08f));
        cg.drawVerticalLine(0, 57.0f, static_cast<float>(h));
        cg.setColour(juce::Colours::black.withAlpha(0.55f));
        cg.drawVerticalLine(w - 1, 57.0f, static_cast<float>(h));
        cg.drawHorizontalLine(h - 1, 0.0f, static_cast<float>(w));

        // Cached fine satin brushed-aluminum grain (zero per-frame overhead)
        SkellyLookAndFeel::drawBrushedGrain(cg, juce::Rectangle<float>(1.0f, 57.0f, static_cast<float>(w - 2), static_cast<float>(h - 58)), 1.0f);
        // Subtle ambient shadow directly beneath the TopBar rail
        juce::ColourGradient railShadow(juce::Colours::black.withAlpha(0.45f), 0.0f, 57.0f,
                                        juce::Colours::transparentBlack, 0.0f, 70.0f, false);
        cg.setGradientFill(railShadow);
        cg.fillRect(0, 57, w, 14);
    }

    void MainComponent::paint(juce::Graphics& g)
    {
        if (cachedChassisBg.isValid())
            g.drawImageAt(cachedChassisBg, 0, 0);
        else
            g.fillAll(palette::bgChassis);
        // Subtle scroll-edge vignette over overflowing strips so cut-off text signals scroll affordance
        const auto seam = rackViewport.getBounds().getRight() + 4;
        g.setColour(palette::edge.withAlpha(0.24f));
        g.drawVerticalLine(seam, static_cast<float>(rackViewport.getY() + 2), static_cast<float>(getHeight() - 9));
    }

    void MainComponent::paintOverChildren(juce::Graphics& g)
    {
        if (rack.getWidth() <= rackViewport.getWidth())
            return;

        const auto vp = rackViewport.getBounds().toFloat().withTrimmedBottom(
            static_cast<float>(rackViewport.getScrollBarThickness()));
        const auto view = rackViewport.getViewArea();

        if (view.getRight() < rack.getWidth())
        {
            juce::ColourGradient rightFade(juce::Colours::transparentBlack, vp.getRight() - 26.0f, vp.getY(),
                                           palette::bgChassis.withAlpha(0.72f), vp.getRight(), vp.getY(), false);
            g.setGradientFill(rightFade);
            g.fillRect(vp.getRight() - 26.0f, vp.getY(), 26.0f, vp.getHeight());
        }
        if (view.getX() > 0)
        {
            juce::ColourGradient leftFade(palette::bgChassis.withAlpha(0.65f), vp.getX(), vp.getY(),
                                          juce::Colours::transparentBlack, vp.getX() + 18.0f, vp.getY(), false);
            g.setGradientFill(leftFade);
            g.fillRect(vp.getX(), vp.getY(), 18.0f, vp.getHeight());
        }
    }

    void MainComponent::resized()
    {
        rebuildChassisCache();

        auto r = getLocalBounds();
        const bool compact = getWidth() < 999 || getHeight() < 544;
        topBar.setBounds(r.removeFromTop(57));

        r = r.reduced(compact ? 9 : 14, compact ? 5 : 9);

        // Full-width slim rail bar ABOVE both the strips and Monitor so EVERY module aligns at the exact same Y!
        const int masterW = compact ? 211 : 269;
        auto headerBar = r.removeFromTop(compact ? 20 : 24);
        monitorBarLabel.setBounds(headerBar.removeFromRight(masterW).reduced(4, 0));
        headerBar.removeFromRight(9);
        rackRight.setBounds(headerBar.removeFromRight(29).reduced(1, 0));
        rackLeft.setBounds(headerBar.removeFromRight(29).reduced(1, 0));
        rackStatus.setBounds(headerBar.reduced(3, 0));

        r.removeFromTop(compact ? 4 : 6);
        masterSection.setBounds(r.removeFromRight(masterW).reduced(0, 2));
        r.removeFromRight(9);
        rackViewport.setBounds(r);

        layoutRack();
        topBar.refreshTelemetry();
        masterSection.refreshTelemetry();
    }

    void MainComponent::layoutRack()
    {
        const bool compact = getWidth() < 999 || getHeight() < 544;
        const int minStripWidth = compact ? 138 : 167;
        const int maxStripWidth = compact ? 199 : 236;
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
        const bool canL = current.getX() > 0;
        const bool canR = current.getRight() < rack.getWidth();
        if (rackLeft.isEnabled() != canL) rackLeft.setEnabled(canL);
        if (rackRight.isEnabled() != canR) rackRight.setEnabled(canR);
        auto label = juce::String("Input rack   ") + juce::String(active) + "/" + juce::String(kNumConsoleChannels);
        if (overflow && last >= first)
            label += "    |    View " + juce::String(first + 1).paddedLeft('0', 2)
                   + "-" + juce::String(last + 1).paddedLeft('0', 2);
        if (lastRackLabel != label)
        {
            lastRackLabel = label;
            rackStatus.setText(label, juce::dontSendNotification);
        }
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
