#include "SkellyLookAndFeel.h"
#include <BinaryData.h>
#include <cmath>

namespace skelly
{
    namespace palette
    {
        namespace
        {
            const ThemeColors kThemes[static_cast<size_t>(ConsoleTheme::count)] = {
                // 0: Skelly Green — obsidian anodized hardware + iconic phosphor green
                {
                    "Skelly Green",
                    juce::Colour(0xff080b0e), // bgChassis
                    juce::Colour(0xff141c19), // bgChassisLit
                    juce::Colour(0xff13181b), // bgStrip
                    juce::Colour(0xff232b2f), // bgStripTop
                    juce::Colour(0xff070a0d), // bgBay
                    juce::Colour(0xff1c2328), // bgPanel
                    juce::Colour(0xff2c3638), // bgRailTop
                    juce::Colour(0xff101518), // bgRailBottom
                    juce::Colour(0xff252e31), // borderDark
                    juce::Colour(0xff3c484b), // borderLight
                    juce::Colour(0xff39ff1b), // emerald (classic Skelly green)
                    juce::Colour(0xff152e16), // emeraldDim
                    juce::Colour(0xff79c7d8), // iceCyan
                    juce::Colour(0xfff5a623), // amber
                    juce::Colour(0xffff3b5c), // crimson
                    juce::Colour(0xfff2efe8), // textPrimary
                    juce::Colour(0xffc3c8c2), // textSecondary
                    juce::Colour(0xff94a19d), // textMuted
                    juce::Colour(0xff637378), // edge
                    juce::Colour(0xffd7dcd8)  // silver
                },
                // 1: UAD Amber — warm smoked charcoal-bronze + vintage VU tungsten gold
                {
                    "UAD Amber",
                    juce::Colour(0xff0b0908), // bgChassis
                    juce::Colour(0xff1e1813), // bgChassisLit
                    juce::Colour(0xff171412), // bgStrip
                    juce::Colour(0xff2b2521), // bgStripTop
                    juce::Colour(0xff090706), // bgBay
                    juce::Colour(0xff221d19), // bgPanel
                    juce::Colour(0xff362d26), // bgRailTop
                    juce::Colour(0xff14100d), // bgRailBottom
                    juce::Colour(0xff2f2822), // borderDark
                    juce::Colour(0xff4a3f35), // borderLight
                    juce::Colour(0xffffad2e), // emerald -> warm tungsten amber
                    juce::Colour(0xff30220f), // emeraldDim
                    juce::Colour(0xff7fb2d0), // iceCyan -> cool VU steel-blue
                    juce::Colour(0xfff77f2f), // amber -> hot orange warning
                    juce::Colour(0xffff4252), // crimson
                    juce::Colour(0xfff5eee2), // textPrimary
                    juce::Colour(0xffcbc2b4), // textSecondary
                    juce::Colour(0xff9f9384), // textMuted
                    juce::Colour(0xff78695b), // edge
                    juce::Colour(0xffdfd6c8)  // silver
                },
                // 2: Arctic Slate — midnight titanium slate + glacier cyan
                {
                    "Arctic Slate",
                    juce::Colour(0xff070b10), // bgChassis
                    juce::Colour(0xff121e2b), // bgChassisLit
                    juce::Colour(0xff111720), // bgStrip
                    juce::Colour(0xff202b3a), // bgStripTop
                    juce::Colour(0xff05080d), // bgBay
                    juce::Colour(0xff1a2432), // bgPanel
                    juce::Colour(0xff273549), // bgRailTop
                    juce::Colour(0xff0d131c), // bgRailBottom
                    juce::Colour(0xff233041), // borderDark
                    juce::Colour(0xff3b4f67), // borderLight
                    juce::Colour(0xff2fe0ff), // emerald -> glacier cyan
                    juce::Colour(0xff0f2731), // emeraldDim
                    juce::Colour(0xff63e6ab), // iceCyan -> cool studio mint
                    juce::Colour(0xfff5b038), // amber
                    juce::Colour(0xffff4466), // crimson
                    juce::Colour(0xffeef4fa), // textPrimary
                    juce::Colour(0xffbac8d8), // textSecondary
                    juce::Colour(0xff899bb0), // textMuted
                    juce::Colour(0xff5b718a), // edge
                    juce::Colour(0xffd2deec)  // silver
                }
            };

            ConsoleTheme gActiveTheme = ConsoleTheme::skellyGreen;
        } // namespace

        const ThemeColors& theme(ConsoleTheme t) noexcept
        {
            const int idx = juce::jlimit(0, static_cast<int>(ConsoleTheme::count) - 1, static_cast<int>(t));
            return kThemes[static_cast<size_t>(idx)];
        }

        ConsoleTheme currentTheme() noexcept { return gActiveTheme; }
        const char* currentThemeName() noexcept { return theme(gActiveTheme).name; }

        juce::Colour bgChassis     { kThemes[0].bgChassis };
        juce::Colour bgChassisLit  { kThemes[0].bgChassisLit };
        juce::Colour bgStrip       { kThemes[0].bgStrip };
        juce::Colour bgStripTop    { kThemes[0].bgStripTop };
        juce::Colour bgBay         { kThemes[0].bgBay };
        juce::Colour bgPanel       { kThemes[0].bgPanel };
        juce::Colour bgRailTop     { kThemes[0].bgRailTop };
        juce::Colour bgRailBottom  { kThemes[0].bgRailBottom };
        juce::Colour borderDark    { kThemes[0].borderDark };
        juce::Colour borderLight   { kThemes[0].borderLight };
        juce::Colour emerald       { kThemes[0].emerald };
        juce::Colour emeraldDim    { kThemes[0].emeraldDim };
        juce::Colour iceCyan       { kThemes[0].iceCyan };
        juce::Colour amber         { kThemes[0].amber };
        juce::Colour crimson       { kThemes[0].crimson };
        juce::Colour textPrimary   { kThemes[0].textPrimary };
        juce::Colour textSecondary { kThemes[0].textSecondary };
        juce::Colour textMuted     { kThemes[0].textMuted };
        juce::Colour edge          { kThemes[0].edge };
        juce::Colour silver        { kThemes[0].silver };

        void setCurrentTheme(ConsoleTheme t) noexcept
        {
            const int idx = juce::jlimit(0, static_cast<int>(ConsoleTheme::count) - 1, static_cast<int>(t));
            gActiveTheme = static_cast<ConsoleTheme>(idx);
            const auto& c = kThemes[static_cast<size_t>(idx)];
            bgChassis     = c.bgChassis;
            bgChassisLit  = c.bgChassisLit;
            bgStrip       = c.bgStrip;
            bgStripTop    = c.bgStripTop;
            bgBay         = c.bgBay;
            bgPanel       = c.bgPanel;
            bgRailTop     = c.bgRailTop;
            bgRailBottom  = c.bgRailBottom;
            borderDark    = c.borderDark;
            borderLight   = c.borderLight;
            emerald       = c.emerald;
            emeraldDim    = c.emeraldDim;
            iceCyan       = c.iceCyan;
            amber         = c.amber;
            crimson       = c.crimson;
            textPrimary   = c.textPrimary;
            textSecondary = c.textSecondary;
            textMuted     = c.textMuted;
            edge          = c.edge;
            silver        = c.silver;
        }
    } // namespace palette

    SkellyLookAndFeel::SkellyLookAndFeel()
    {
        applyPaletteColours();
        loadBlenderHardwareAssets();
    }

    void SkellyLookAndFeel::setTheme(ConsoleTheme theme)
    {
        activeTheme = theme;
        palette::setCurrentTheme(theme);
        applyPaletteColours();
    }

    ConsoleTheme SkellyLookAndFeel::cycleTheme()
    {
        const int next = (static_cast<int>(activeTheme) + 1) % static_cast<int>(ConsoleTheme::count);
        setTheme(static_cast<ConsoleTheme>(next));
        return activeTheme;
    }

    void SkellyLookAndFeel::applyPaletteColours()
    {
        setColour(juce::ResizableWindow::backgroundColourId, palette::bgChassis);
        setColour(juce::TextButton::buttonColourId, palette::bgPanel);
        setColour(juce::TextButton::buttonOnColourId, palette::emeraldDim);
        setColour(juce::TextButton::textColourOffId, palette::textPrimary);
        setColour(juce::TextButton::textColourOnId, palette::emerald);
        setColour(juce::ComboBox::backgroundColourId, palette::bgBay);
        setColour(juce::ComboBox::outlineColourId, palette::borderLight);
        setColour(juce::ComboBox::textColourId, palette::textPrimary);
        setColour(juce::PopupMenu::backgroundColourId, palette::bgPanel.darker(0.18f));
        setColour(juce::PopupMenu::highlightedBackgroundColourId, palette::emeraldDim);
        setColour(juce::PopupMenu::textColourId, palette::textPrimary);
        setColour(juce::PopupMenu::highlightedTextColourId, palette::emerald.brighter(0.25f));
        setColour(juce::PopupMenu::headerTextColourId, palette::textMuted);
        setColour(juce::TooltipWindow::backgroundColourId, palette::bgPanel);
        setColour(juce::TooltipWindow::textColourId, palette::textPrimary);
        setColour(juce::TooltipWindow::outlineColourId, palette::borderLight);
        setColour(juce::ScrollBar::thumbColourId, palette::edge.withAlpha(0.72f));
        setColour(juce::ScrollBar::trackColourId, palette::bgBay);

        setColour(juce::TextEditor::backgroundColourId, palette::bgBay);
        setColour(juce::TextEditor::textColourId, palette::textPrimary);
        setColour(juce::TextEditor::outlineColourId, palette::borderDark);
        setColour(juce::TextEditor::focusedOutlineColourId, palette::emerald);
        setColour(juce::TextEditor::highlightColourId, palette::emerald.withAlpha(0.25f));
    }

    juce::Font SkellyLookAndFeel::getTextButtonFont(juce::TextButton&, int height)
    {
        // Keep font weight consistent across active/inactive states so labels never shift.
        const auto fontHeight = juce::jlimit(9.5f, 13.0f, static_cast<float>(height) * 0.49f);
        return juce::Font(palette::print(fontHeight, juce::Font::bold));
    }

    juce::Font SkellyLookAndFeel::getPopupMenuFont()
    {
        return juce::Font(palette::print(12.0f, juce::Font::plain));
    }

    void SkellyLookAndFeel::getIdealPopupMenuItemSize(const juce::String& text, bool isSeparator,
                                                      int, int& idealWidth, int& idealHeight)
    {
        if (isSeparator)
        {
            idealWidth = 50;
            idealHeight = 9;
            return;
        }
        const juce::Font f(palette::print(12.0f, juce::Font::bold));
        idealWidth = juce::jmax(156, juce::roundToInt(juce::GlyphArrangement::getStringWidth(f, text)) + 52);
        idealHeight = 27;
    }

    void SkellyLookAndFeel::drawPopupMenuBackground(juce::Graphics& g, int width, int height)
    {
        const auto r = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height));
        juce::ColourGradient bg(palette::bgPanel.brighter(0.02f), 0.0f, 0.0f,
                                palette::bgBay.interpolatedWith(palette::bgStrip, 0.55f), 0.0f, r.getBottom(), false);
        g.setGradientFill(bg);
        g.fillRoundedRectangle(r, 6.0f);
        drawBrushedGrain(g, r.reduced(1.5f), 0.35f);
        g.setColour(palette::borderLight.withAlpha(0.88f));
        g.drawRoundedRectangle(r.reduced(0.5f), 5.8f, 1.0f);
        g.setColour(palette::silver.withAlpha(0.12f));
        g.drawHorizontalLine(1, 6.0f, r.getRight() - 6.0f);
    }

    void SkellyLookAndFeel::drawPopupMenuSectionHeader(juce::Graphics& g, const juce::Rectangle<int>& area,
                                                       const juce::String& sectionName)
    {
        g.setFont(palette::print(9.5f, juce::Font::bold));
        g.setColour(palette::emerald.withAlpha(0.85f));
        g.drawFittedText(sectionName.toUpperCase(), area.reduced(12, 2), juce::Justification::centredLeft, 1);
    }

    void SkellyLookAndFeel::drawPopupMenuItem(juce::Graphics& g, const juce::Rectangle<int>& area,
                                              bool isSeparator, bool isActive, bool isHighlighted,
                                              bool isTicked, bool hasSubMenu,
                                              const juce::String& text, const juce::String& shortcutKeyText,
                                              const juce::Drawable* icon, const juce::Colour* textColourToUse)
    {
        juce::ignoreUnused(icon);
        if (isSeparator)
        {
            const int y = area.getCentreY();
            g.setColour(palette::borderLight.withAlpha(0.45f));
            g.drawHorizontalLine(y, static_cast<float>(area.getX() + 10), static_cast<float>(area.getRight() - 10));
            return;
        }

        const auto row = area.reduced(5, 2).toFloat();
        if (isHighlighted && isActive)
        {
            g.setColour(palette::emerald.withAlpha(0.14f));
            g.fillRoundedRectangle(row, 4.0f);
            g.setColour(palette::emerald.withAlpha(0.45f));
            g.drawRoundedRectangle(row, 4.0f, 0.75f);
        }

        const auto baseText = textColourToUse != nullptr ? *textColourToUse
                            : !isActive ? palette::textMuted.withAlpha(0.55f)
                            : isHighlighted ? palette::textPrimary
                            : isTicked ? palette::emerald.brighter(0.25f)
                            : palette::textPrimary.withAlpha(0.92f);

        auto textArea = area.reduced(12, 0);
        auto checkArea = textArea.removeFromLeft(18);
        if (isTicked)
        {
            const auto c = checkArea.toFloat().getCentre();
            juce::Path tick;
            tick.startNewSubPath(c.x - 4.0f, c.y + 0.2f);
            tick.lineTo(c.x - 1.2f, c.y + 3.2f);
            tick.lineTo(c.x + 4.4f, c.y - 3.0f);
            g.setColour(palette::emerald);
            g.strokePath(tick, juce::PathStrokeType(1.65f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        else if (isActive && isHighlighted)
        {
            const auto c = checkArea.toFloat().getCentre();
            g.setColour(palette::emerald.withAlpha(0.55f));
            g.fillEllipse(c.x - 1.8f, c.y - 1.8f, 3.6f, 3.6f);
        }

        if (hasSubMenu)
        {
            auto subArea = textArea.removeFromRight(14);
            const auto c = subArea.toFloat().getCentre();
            juce::Path arrow;
            arrow.startNewSubPath(c.x - 2.0f, c.y - 3.6f);
            arrow.lineTo(c.x + 2.2f, c.y);
            arrow.lineTo(c.x - 2.0f, c.y + 3.6f);
            g.setColour(isHighlighted ? palette::emerald : palette::textSecondary);
            g.strokePath(arrow, juce::PathStrokeType(1.35f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        g.setFont(palette::print(12.0f, isTicked || isHighlighted ? juce::Font::bold : juce::Font::plain));
        g.setColour(baseText);
        g.drawFittedText(text, textArea, juce::Justification::centredLeft, 1);

        if (shortcutKeyText.isNotEmpty())
        {
            g.setFont(palette::digits(10.0f));
            g.setColour(palette::textMuted);
            g.drawText(shortcutKeyText, textArea, juce::Justification::centredRight);
        }
    }

    void SkellyLookAndFeel::drawScrollbar(juce::Graphics& g, juce::ScrollBar&, int x, int y, int width, int height,
                                          bool isScrollbarVertical, int thumbStartPosition, int thumbSize,
                                          bool isMouseOver, bool isMouseDown)
    {
        g.setColour(palette::bgBay.darker(0.25f));
        g.fillRoundedRectangle(static_cast<float>(x), static_cast<float>(y) + 1.0f,
                               static_cast<float>(width), static_cast<float>(height) - 2.0f, 3.5f);

        juce::Rectangle<float> thumb;
        if (isScrollbarVertical)
            thumb = { static_cast<float>(x) + 1.5f, static_cast<float>(thumbStartPosition),
                      static_cast<float>(width) - 3.0f, static_cast<float>(thumbSize) };
        else
            thumb = { static_cast<float>(thumbStartPosition), static_cast<float>(y) + 2.0f,
                      static_cast<float>(thumbSize), static_cast<float>(height) - 4.0f };

        const auto col = (isMouseOver || isMouseDown) ? palette::emerald.withAlpha(0.62f)
                                                      : palette::borderLight.withAlpha(0.88f);
        g.setColour(col);
        g.fillRoundedRectangle(thumb, 3.0f);
    }

    void SkellyLookAndFeel::loadBlenderHardwareAssets()
    {
        const auto exeDir = juce::File::getSpecialLocation(juce::File::currentExecutableFile).getParentDirectory();
        const juce::File searchDirs[] = {
            exeDir.getChildFile("assets").getChildFile("hardware"),
            exeDir.getParentDirectory().getChildFile("assets").getChildFile("hardware"),
            juce::File::getCurrentWorkingDirectory().getChildFile("assets").getChildFile("hardware")
        };

        for (const auto& dir : searchDirs)
        {
            if (!dir.isDirectory())
                continue;

            auto tryLoad = [&](const char* name, juce::Image& target)
            {
                if (target.isValid()) return;
                const auto f = dir.getChildFile(name);
                if (f.existsAsFile())
                    target = juce::ImageFileFormat::loadFrom(f);
            };

            tryLoad("knob_preamp_128.png", preampKnobStrip);
            tryLoad("knob_master_128.png", masterKnobStrip);
            tryLoad("fader_cap.png", faderCapImage);
            tryLoad("chassis_grain_tile.png", chassisGrainTile);
            tryLoad("screw_hex.png", hexScrewImage);
        }
    }

    juce::Image SkellyLookAndFeel::getAnodizedGrainTile()
    {
        static juce::Image tile;
        if (tile.isValid()) return tile;

        // Procedural fine horizontal brushed-aluminum micro-grain (generated once, zero per-frame allocation).
        constexpr int W = 256, H = 128;
        tile = juce::Image(juce::Image::ARGB, W, H, true);
        juce::Random rng(0x534B454Cu);
        for (int y = 0; y < H; ++y)
        {
            const float rowBias = (rng.nextFloat() - 0.5f) * 2.0f;
            const int streakLen = 28 + rng.nextInt(96);
            int x = 0;
            while (x < W)
            {
                const int seg = juce::jmin(W - x, streakLen + rng.nextInt(40));
                const float v = rowBias * 0.55f + (rng.nextFloat() - 0.5f) * 1.1f;
                const auto col = v >= 0.0f
                    ? juce::Colours::white.withAlpha(juce::jlimit(0.0f, 0.036f, v * 0.024f))
                    : juce::Colours::black.withAlpha(juce::jlimit(0.0f, 0.048f, -v * 0.032f));
                for (int dx = 0; dx < seg; ++dx)
                    tile.setPixelAt(x + dx, y, col);
                x += seg;
            }
        }
        return tile;
    }

    void SkellyLookAndFeel::drawBrushedGrain(juce::Graphics& g, juce::Rectangle<float> area, float strength)
    {
        const auto& tile = getAnodizedGrainTile();
        if (!tile.isValid() || area.isEmpty()) return;
        juce::Graphics::ScopedSaveState state(g);
        g.reduceClipRegion(area.toNearestInt());
        g.setTiledImageFill(tile, 0, 0, juce::jlimit(0.0f, 1.0f, strength));
        g.fillRect(area);
    }

    void SkellyLookAndFeel::drawOledWell(juce::Graphics& g, juce::Rectangle<float> area, juce::Colour tint)
    {
        if (area.isEmpty()) return;
        g.setColour(palette::bgBay.darker(0.38f));
        g.fillRoundedRectangle(area, 2.8f);
        juce::ColourGradient glow(tint.withAlpha(0.11f), area.getCentreX(), area.getCentreY(),
                                  juce::Colours::transparentBlack, area.getX(), area.getY(), true);
        g.setGradientFill(glow);
        g.fillRoundedRectangle(area.reduced(0.6f), 2.4f);
        g.setColour(juce::Colours::black.withAlpha(0.55f));
        g.drawHorizontalLine(juce::roundToInt(area.getY()) + 1, area.getX() + 2.0f, area.getRight() - 2.0f);
        g.setColour(palette::borderDark.brighter(0.12f));
        g.drawRoundedRectangle(area, 2.8f, 0.75f);
        g.setColour(tint.withAlpha(0.16f));
        g.drawRoundedRectangle(area.reduced(0.6f), 2.2f, 0.55f);
    }

    void SkellyLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                             float sliderPos, float rotaryStartAngle,
                                             float rotaryEndAngle, juce::Slider& slider)
    {
        const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                                   static_cast<float>(width), static_cast<float>(height)).reduced(1.5f);
        const float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const auto centre = bounds.getCentre();
        if (radius < 6.0f) return;

        const auto tint = slider.findColour(juce::Slider::rotarySliderFillColourId);
        const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
        const bool isMaster = (width >= 72 || static_cast<bool>(slider.getProperties().getWithDefault("skellyMasterWheel", false)));
        const bool isBipolar = static_cast<bool>(slider.getProperties().getWithDefault("skellyBipolar", false));
        const float reference = isBipolar
            ? rotaryStartAngle + static_cast<float>(slider.valueToProportionOfLength(0.0))
                                 * (rotaryEndAngle - rotaryStartAngle)
            : rotaryStartAngle;

        // 1. Milled recessed outer bezel ring
        g.setColour(palette::bgBay.darker(0.45f));
        g.fillEllipse(centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);
        g.setColour(juce::Colours::white.withAlpha(0.08f));
        g.drawEllipse(centre.x - radius + 0.5f, centre.y - radius + 0.5f, (radius - 0.5f) * 2.0f, (radius - 0.5f) * 2.0f, 0.7f);

        // 2. Segmented hardware LED halo ring (like Apollo / UAD monitor & preamp collars)
        const int numLeds = isMaster ? 31 : 21;
        const float ledOuter = radius - 1.0f;
        const float ledInner = radius - (isMaster ? 4.8f : 3.6f);
        const float loA = juce::jmin(reference, angle);
        const float hiA = juce::jmax(reference, angle);

        for (int i = 0; i < numLeds; ++i)
        {
            const float norm = static_cast<float>(i) / static_cast<float>(numLeds - 1);
            const float rawA = rotaryStartAngle + norm * (rotaryEndAngle - rotaryStartAngle);
            const float a = rawA - juce::MathConstants<float>::halfPi;
            const bool isCenter = isBipolar && (i == numLeds / 2);
            const bool lit = (std::abs(angle - reference) > 0.018f && rawA >= loA - 0.02f && rawA <= hiA + 0.02f)
                          || isCenter;

            const float ux = std::cos(a), vy = std::sin(a);
            const float x0 = centre.x + ux * ledInner, y0 = centre.y + vy * ledInner;
            const float x1 = centre.x + ux * ledOuter, y1 = centre.y + vy * ledOuter;
            if (lit)
            {
                const auto segCol = (isMaster && norm > 0.86f) ? palette::amber : tint;
                g.setColour(segCol.withAlpha(0.28f));
                g.drawLine(x0, y0, x1, y1, isMaster ? 3.8f : 2.8f);
                g.setColour(segCol.brighter(0.10f));
                g.drawLine(x0, y0, x1, y1, isMaster ? 2.0f : 1.5f);
            }
            else
            {
                g.setColour(palette::borderLight.withAlpha(0.32f));
                g.drawLine(x0, y0, x1, y1, isMaster ? 1.45f : 1.1f);
            }
        }

        // Subtle continuous inner phosphor arc echoing the LED collar when displaced
        const float arcR = radius - (isMaster ? 6.0f : 4.7f);
        if (std::abs(angle - reference) > 0.018f)
        {
            juce::Path valArc;
            valArc.addCentredArc(centre.x, centre.y, arcR, arcR, 0.0f, loA, hiA, true);
            g.setColour(tint.withAlpha(0.18f));
            g.strokePath(valArc, juce::PathStrokeType(2.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(tint.withAlpha(0.88f));
            g.strokePath(valArc, juce::PathStrokeType(1.1f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // 3. Optional Blender Cycles filmstrip override
        const auto& strip = (isMaster && masterKnobStrip.isValid()) ? masterKnobStrip : preampKnobStrip;
        if (strip.isValid() && strip.getHeight() >= strip.getWidth())
        {
            const int fw = strip.getWidth();
            const int totalFrames = juce::jmax(1, strip.getHeight() / fw);
            const int frameIdx = juce::jlimit(0, totalFrames - 1, static_cast<int>(std::round(sliderPos * static_cast<float>(totalFrames - 1))));
            const float drawSize = radius * 1.62f;
            g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
            g.drawImage(strip,
                        static_cast<int>(centre.x - drawSize * 0.5f),
                        static_cast<int>(centre.y - drawSize * 0.5f),
                        static_cast<int>(drawSize), static_cast<int>(drawSize),
                        0, frameIdx * fw, fw, fw);
            return;
        }

        // Uniform single-color matte anodized knob drum (smooth dome, no checkered/bow-tie pattern).
        const float capR = radius * (isMaster ? 0.70f : 0.69f);
        const juce::Rectangle<float> cap(centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f);

        // Deep grounded drop shadow
        g.setColour(juce::Colours::black.withAlpha(0.55f));
        g.fillEllipse(cap.translated(0.6f, capR * 0.20f).expanded(1.6f));
        g.setColour(juce::Colours::black.withAlpha(0.86f));
        g.fillEllipse(cap.translated(0.1f, capR * 0.09f).expanded(0.3f));

        // Smooth uniform outer skirt bezel
        const auto skirtTop = palette::bgPanel.brighter(0.24f);
        const auto skirtBot = palette::bgBay.darker(0.35f);
        juce::ColourGradient outerBevel(skirtTop, cap.getCentreX(), cap.getY(),
                                        skirtBot, cap.getCentreX(), cap.getBottom(), false);
        outerBevel.addColour(0.42, palette::bgPanel.brighter(0.05f));
        outerBevel.addColour(0.78, palette::bgStrip.darker(0.18f));
        g.setGradientFill(outerBevel);
        g.fillEllipse(cap);

        // Very subtle uniform outer grip edge (clean tactile rim, not loud stripes)
        const int numFlutes = isMaster ? 44 : 28;
        for (int flute = 0; flute < numFlutes; ++flute)
        {
            const float a = juce::MathConstants<float>::twoPi * static_cast<float>(flute) / static_cast<float>(numFlutes) + angle;
            g.setColour(juce::Colours::black.withAlpha(0.16f));
            const float u = std::cos(a), v = std::sin(a);
            g.drawLine(centre.x + u * capR * 0.87f, centre.y + v * capR * 0.87f,
                       centre.x + u * capR * 0.96f, centre.y + v * capR * 0.96f, isMaster ? 0.75f : 0.65f);
        }

        // Recessed uniform single-color top cap (clean matte graphite/obsidian dome)
        const auto face = cap.reduced(capR * 0.14f);
        g.setColour(juce::Colour(0xff050709));
        g.drawEllipse(face.expanded(0.5f), 0.95f);

        juce::ColourGradient dome(palette::bgPanel.brighter(0.14f), face.getCentreX(), face.getY(),
                                  palette::bgStrip.darker(0.24f), face.getCentreX(), face.getBottom(), false);
        dome.addColour(0.48, palette::bgPanel.darker(0.06f));
        g.setGradientFill(dome);
        g.fillEllipse(face);

        // Subtle fine rim highlight at top edge of the cap
        g.setColour(palette::silver.withAlpha(0.16f));
        g.drawEllipse(face, 0.7f);
        juce::Path topArc;
        topArc.addCentredArc(centre.x, centre.y, face.getWidth() * 0.44f, face.getHeight() * 0.44f, 0.0f, -0.85f, 0.85f, true);
        g.setColour(palette::silver.withAlpha(0.14f));
        g.strokePath(topArc, juce::PathStrokeType(0.65f));

        // Crisp etched pointer line + luminous indicator pip
        const float pW = isMaster ? 2.4f : 2.0f;
        const float pLen = capR * (isMaster ? 0.44f : 0.48f);
        juce::Path pointer;
        pointer.addRoundedRectangle(-pW * 0.5f, -capR * 0.80f, pW, pLen, pW * 0.38f);
        const auto rot = juce::AffineTransform::rotation(angle).translated(centre.x, centre.y);
        g.setColour(juce::Colours::black.withAlpha(0.70f));
        g.fillPath(pointer, juce::AffineTransform::rotation(angle).translated(centre.x, centre.y + 0.7f));
        g.setColour(palette::textPrimary.withAlpha(0.96f));
        g.fillPath(pointer, rot);

        juce::Path pip;
        pip.addEllipse(-1.25f, -capR * 0.80f, 2.5f, 2.5f);
        g.setColour(tint.withAlpha(0.38f));
        g.fillPath(pip, juce::AffineTransform::scale(1.8f, 1.8f, 0.0f, -capR * 0.80f + 1.25f).followedBy(rot));
        g.setColour(tint.brighter(0.22f));
        g.fillPath(pip, rot);

        if (slider.hasKeyboardFocus(true))
        {
            g.setColour(tint.withAlpha(0.78f));
            g.drawEllipse(bounds.withSizeKeepingCentre(radius * 2.0f, radius * 2.0f), 1.0f);
        }
    }

    void SkellyLookAndFeel::drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                                             float sliderPos, float, float,
                                             const juce::Slider::SliderStyle style, juce::Slider& slider)
    {
        const auto accent = slider.findColour(juce::Slider::trackColourId);

        if (style == juce::Slider::LinearHorizontal)
        {
            const float cy = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
            const float trackY = cy - 3.2f;
            const float tx = static_cast<float>(x) + 4.0f;
            const float tw = static_cast<float>(width) - 8.0f;

            // Milled pan trough with subtle top catchlight
            g.setColour(palette::bgBay.darker(0.30f));
            g.fillRoundedRectangle(tx, trackY, tw, 6.4f, 3.2f);
            g.setColour(palette::borderLight.withAlpha(0.65f));
            g.drawRoundedRectangle(tx, trackY, tw, 6.4f, 3.2f, 0.8f);

            const auto centreTick = slider.getPositionOfValue(0.0);
            // Subtle quarter-scale pan ticks (L50, C, R50)
            for (float q : { -0.5f, 0.5f })
            {
                const int qx = juce::roundToInt(slider.getPositionOfValue(q));
                g.setColour(palette::textMuted.withAlpha(0.28f));
                g.drawVerticalLine(qx, cy - 4.0f, cy + 4.0f);
            }
            g.setColour(palette::textSecondary.withAlpha(0.65f));
            g.drawVerticalLine(juce::roundToInt(centreTick), cy - 6.5f, cy + 6.5f);

            // Bipolar luminous fill from center to thumb
            const float fillW = std::abs(sliderPos - centreTick);
            if (fillW > 0.5f)
            {
                g.setColour(accent.withAlpha(0.24f));
                g.fillRect(juce::jmin(centreTick, sliderPos), cy - 2.4f, fillW, 4.8f);
                g.setColour(accent.withAlpha(0.90f));
                g.fillRect(juce::jmin(centreTick, sliderPos), cy - 0.9f, fillW, 1.8f);
            }

            // Sculpted brushed pan thumb
            juce::Rectangle<float> thumb(sliderPos - 7.5f, cy - 8.5f, 15.0f, 17.0f);
            g.setColour(juce::Colours::black.withAlpha(0.75f));
            g.fillRoundedRectangle(thumb.translated(0.0f, 2.0f), 3.2f);
            juce::ColourGradient tg(juce::Colour(0xff47525a), thumb.getX(), thumb.getY(),
                                    juce::Colour(0xff101418), thumb.getX(), thumb.getBottom(), false);
            tg.addColour(0.45, juce::Colour(0xff1f262c));
            g.setGradientFill(tg);
            g.fillRoundedRectangle(thumb, 3.0f);
            g.setColour(juce::Colour(0xff050709));
            g.drawRoundedRectangle(thumb, 3.0f, 1.0f);
            g.setColour(juce::Colours::white.withAlpha(0.22f));
            g.drawHorizontalLine(static_cast<int>(thumb.getY()) + 1, thumb.getX() + 2.5f, thumb.getRight() - 2.5f);
            g.setColour(accent);
            g.fillRect(thumb.getCentreX() - 0.9f, thumb.getY() + 3.0f, 1.8f, thumb.getHeight() - 6.0f);
            return;
        }

        if (style != juce::Slider::LinearVertical)
            return;

        const float cx = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
        const float slotTop = static_cast<float>(y) + 6.0f;
        const float slotH = static_cast<float>(height) - 12.0f;

        // Recessed milled fader rail with dual-edge bevel
        g.setColour(palette::bgBay.darker(0.35f));
        g.fillRoundedRectangle(cx - 3.0f, slotTop, 6.0f, slotH, 3.0f);
        g.setColour(juce::Colours::black.withAlpha(0.75f));
        g.fillRoundedRectangle(cx - 1.6f, slotTop + 1.0f, 3.2f, juce::jmax(1.0f, slotH - 2.0f), 1.6f);
        g.setColour(juce::Colours::white.withAlpha(0.06f));
        g.drawRoundedRectangle(cx - 3.0f, slotTop, 6.0f, slotH, 3.0f, 0.8f);

        // Live glowing vertical LED strip inside the milled fader slot below the cap
        const float fillTop = juce::jlimit(slotTop, slotTop + slotH, sliderPos);
        const float fillH = (slotTop + slotH) - fillTop;
        if (fillH > 1.0f)
        {
            g.setColour(accent.withAlpha(0.24f));
            g.fillRoundedRectangle(cx - 3.6f, fillTop, 7.2f, fillH, 3.0f);
            g.setColour(accent.withAlpha(0.55f));
            g.fillRoundedRectangle(cx - 1.6f, fillTop, 3.2f, fillH, 1.6f);
            g.setColour(accent.brighter(0.35f).withAlpha(0.92f));
            g.fillRect(cx - 0.7f, fillTop, 1.4f, fillH);
        }

        // Precision unity 0 dB index + end stops (symmetric wings aligned to fader cap width)
        const float zeroY = slider.getPositionOfValue(0.0);
        const float capW = juce::jmin(34.0f, static_cast<float>(width) - 2.0f);
        const float wing = capW * 0.5f + 4.5f;
        g.setColour(accent.withAlpha(0.72f));
        g.drawHorizontalLine(juce::roundToInt(zeroY), cx - wing, cx + wing);
        g.setColour(palette::textMuted.withAlpha(0.32f));
        g.drawHorizontalLine(juce::roundToInt(slotTop), cx - 4.0f, cx + 4.0f);
        g.drawHorizontalLine(y + height - 6, cx - 4.0f, cx + 4.0f);

        // Slimmer cap when vertical travel is compact so rail travel stays legible at minimum height.
        const float capH = static_cast<float>(height) < 76.0f
            ? juce::jlimit(11.0f, 16.0f, static_cast<float>(height) * 0.28f)
            : juce::jlimit(16.0f, 30.0f, static_cast<float>(height) * 0.30f);
        juce::Rectangle<float> cap(cx - capW * 0.5f, sliderPos - capH * 0.5f, capW, capH);

        if (faderCapImage.isValid())
        {
            g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
            g.drawImage(faderCapImage, cap.expanded(4.0f, 4.0f));
            return;
        }

        // Sculpted Penny & Giles / UAD studio fader cap with deep cast shadow
        g.setColour(juce::Colours::black.withAlpha(0.55f));
        g.fillRoundedRectangle(cap.translated(0.0f, 4.2f).expanded(1.0f, 0.5f), 4.0f);
        g.setColour(juce::Colours::black.withAlpha(0.84f));
        g.fillRoundedRectangle(cap.translated(0.0f, 2.2f), 3.6f);

        juce::ColourGradient capGrad(juce::Colour(0xff5b656c), cap.getX(), cap.getY(),
                                     juce::Colour(0xff2a2f34), cap.getX(), cap.getBottom(), false);
        capGrad.addColour(0.18, juce::Colour(0xff30383f));
        capGrad.addColour(0.46, juce::Colour(0xff0b0e11));
        capGrad.addColour(0.54, juce::Colour(0xff06080a));
        capGrad.addColour(0.82, juce::Colour(0xff222a30));
        g.setGradientFill(capGrad);
        g.fillRoundedRectangle(cap, 3.5f);

        g.setColour(juce::Colour(0xff040608));
        g.drawRoundedRectangle(cap, 3.5f, 1.0f);
        g.setColour(juce::Colours::white.withAlpha(0.26f));
        g.drawHorizontalLine(static_cast<int>(cap.getY()) + 1, cap.getX() + 2.5f, cap.getRight() - 2.5f);
        g.setColour(juce::Colours::black.withAlpha(0.45f));
        g.drawHorizontalLine(static_cast<int>(cap.getBottom()) - 2, cap.getX() + 2.5f, cap.getRight() - 2.5f);

        // Tactile grip grooves
        if (capH >= 20.0f)
        {
            for (float ridge : { -7.5f, -5.0f, 5.0f, 7.5f })
            {
                g.setColour(juce::Colours::white.withAlpha(0.14f));
                g.drawHorizontalLine(static_cast<int>(cap.getCentreY() + ridge), cap.getX() + 4.5f, cap.getRight() - 4.5f);
            }
        }
        else
        {
            for (float ridge : { -4.5f, 4.5f })
            {
                g.setColour(juce::Colours::white.withAlpha(0.14f));
                g.drawHorizontalLine(static_cast<int>(cap.getCentreY() + ridge), cap.getX() + 4.0f, cap.getRight() - 4.0f);
            }
        }

        // Concave center valley + luminous inlaid index line
        g.setColour(palette::bgBay);
        g.fillRect(cap.getX() + 2.0f, cap.getCentreY() - 2.8f, cap.getWidth() - 4.0f, 5.6f);
        g.setColour(accent.withAlpha(0.28f));
        g.fillRect(cap.getX() + 3.0f, cap.getCentreY() - 2.0f, cap.getWidth() - 6.0f, 4.0f);
        g.setColour(accent);
        g.fillRect(cap.getX() + 4.0f, cap.getCentreY() - 0.9f, cap.getWidth() - 8.0f, 1.8f);

        if (slider.hasKeyboardFocus(true))
        {
            g.setColour(accent.withAlpha(0.75f));
            g.drawRoundedRectangle(cap.expanded(1.2f), 4.2f, 1.0f);
        }
    }

    void SkellyLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button,
                                                 const juce::Colour& colour,
                                                 bool isHovered, bool isDown)
    {
        auto outer = button.getLocalBounds().toFloat().reduced(0.5f);
        if (outer.isEmpty()) return;
        const bool on = button.getToggleState();
        const bool enabled = button.isEnabled();
        // Clean hardware keycap without bottom underline bar (lit state uses soft full-cap wash + tinted border).
        const auto lampTint = button.findColour(juce::TextButton::textColourOnId);
        const auto baseFace = on ? palette::bgPanel.interpolatedWith(lampTint, 0.14f)
                                 : colour.interpolatedWith(palette::bgPanel, 0.72f);
        const auto top = baseFace.brighter(isHovered && enabled ? 0.16f : 0.05f);
        auto body = outer.translated(0.0f, isDown ? 0.9f : 0.0f).reduced(0.6f);

        // Recessed keycap well shadow
        g.setColour(juce::Colours::black.withAlpha(0.68f));
        g.fillRoundedRectangle(outer.withTrimmedTop(1.5f), 3.6f);

        // Subtle tactile keycap body
        g.setGradientFill(juce::ColourGradient(top, body.getX(), body.getY(),
            palette::bgBay.interpolatedWith(baseFace, on ? 0.50f : 0.34f), body.getX(), body.getBottom(), false));
        g.fillRoundedRectangle(body, 3.5f);

        const bool focus = button.hasKeyboardFocus(false);
        g.setColour(focus ? palette::emerald
                          : on ? lampTint.withAlpha(0.66f)
                               : palette::borderLight.withAlpha(enabled ? 0.86f : 0.40f));
        g.drawRoundedRectangle(body, 3.2f, focus ? 1.05f : on ? 0.95f : 0.7f);

        // Machined top specular catchlight
        g.setColour(palette::silver.withAlpha(isDown ? 0.03f : (on ? 0.16f : 0.11f)));
        g.drawHorizontalLine(juce::roundToInt(body.getY()) + 1, body.getX() + 3.5f, body.getRight() - 3.5f);

        if (isHovered && enabled && !focus && !on)
        {
            g.setColour(palette::emerald.withAlpha(0.32f));
            g.drawRoundedRectangle(body.reduced(0.8f), 2.6f, 0.75f);
        }

        if (!enabled)
        {
            g.setColour(palette::bgBay.withAlpha(0.38f));
            g.fillRoundedRectangle(body, 3.5f);
        }
    }

    void SkellyLookAndFeel::drawGlass(juce::Graphics& g, juce::Rectangle<float> bounds, bool subtleHighlight, bool diagonalSheen)
    {
        if (bounds.isEmpty()) return;
        const auto r = bounds.reduced(0.5f);
        g.setColour(palette::bgBay.darker(0.36f));
        g.fillRoundedRectangle(r, 4.5f);
        juce::ColourGradient glass(palette::bgPanel.darker(0.24f), r.getX(), r.getY(),
                                   palette::bgBay.darker(0.32f), r.getX(), r.getBottom(), false);
        glass.addColour(0.28, palette::bgBay.brighter(0.03f));
        g.setGradientFill(glass);
        g.fillRoundedRectangle(r.reduced(0.8f), 3.6f);
        if (subtleHighlight)
        {
            juce::Graphics::ScopedSaveState state(g);
            juce::Path clip;
            clip.addRoundedRectangle(r.reduced(1.0f), 3.3f);
            g.reduceClipRegion(clip);

            if (diagonalSheen)
            {
                // Studio curved-instrument-glass diagonal reflection across the Sample Peak OLED
                juce::ColourGradient sheen(juce::Colours::white.withAlpha(0.095f), r.getX(), r.getY(),
                                           juce::Colours::white.withAlpha(0.0f), r.getX() + r.getWidth() * 0.68f, r.getY() + r.getHeight() * 0.62f, false);
                sheen.addColour(0.45, juce::Colours::white.withAlpha(0.03f));
                g.setGradientFill(sheen);
                g.fillRect(r);
            }
            else
            {
                auto sheen = r.reduced(1.1f);
                juce::ColourGradient glassSheen(juce::Colours::white.withAlpha(0.060f), sheen.getX(), sheen.getY(),
                                                juce::Colours::white.withAlpha(0.0f), sheen.getX() + sheen.getWidth() * 0.18f, sheen.getY() + sheen.getHeight() * 0.44f, false);
                g.setGradientFill(glassSheen);
                g.fillRoundedRectangle(sheen, 3.2f);
            }
            g.setColour(juce::Colours::black.withAlpha(0.50f));
            g.drawHorizontalLine(juce::roundToInt(r.getY()) + 1, r.getX() + 3.0f, r.getRight() - 3.0f);
        }
        g.setColour(palette::edge.withAlpha(0.42f));
        g.drawRoundedRectangle(r, 4.5f, 0.85f);
    }

    void SkellyLookAndFeel::drawRackPanel(juce::Graphics& g, juce::Rectangle<float> body, bool inset)
    {
        if (body.isEmpty()) return;
        g.setColour(juce::Colours::black.withAlpha(0.70f));
        g.fillRoundedRectangle(body.withTrimmedTop(1.8f), 6.8f);
        auto face = body.reduced(0.7f);
        const auto top = inset ? palette::bgBay.brighter(0.07f) : palette::bgStripTop.brighter(0.06f);
        const auto base = inset ? palette::bgBay.darker(0.10f) : palette::bgStrip;
        juce::ColourGradient finish(top, face.getX() + face.getWidth() * 0.22f, face.getY(),
                                    base, face.getRight(), face.getBottom(), false);
        finish.addColour(0.22, inset ? palette::bgBay.brighter(0.03f) : palette::bgPanel.darker(0.03f));
        g.setGradientFill(finish);
        g.fillRoundedRectangle(face, 6.2f);

        // Cached satin brushed-aluminum grain across machined faceplates
        drawBrushedGrain(g, face.reduced(1.5f), inset ? 0.55f : 0.90f);

        g.setColour(palette::borderLight.withAlpha(inset ? 0.65f : 0.96f));
        g.drawRoundedRectangle(face, 5.8f, 0.85f);
        g.setColour(palette::silver.withAlpha(inset ? 0.055f : 0.16f));
        g.drawHorizontalLine(juce::roundToInt(face.getY()) + 1, face.getX() + 7.0f, face.getRight() - 7.0f);
        g.setColour(juce::Colours::black.withAlpha(0.42f));
        g.drawHorizontalLine(juce::roundToInt(face.getBottom()) - 1, face.getX() + 6.0f, face.getRight() - 6.0f);
    }

    void SkellyLookAndFeel::drawHexScrew(juce::Graphics& g, float cx, float cy, float d) const
    {
        if (hexScrewImage.isValid())
        {
            g.drawImage(hexScrewImage, juce::Rectangle<float>(cx - d * 0.5f, cy - d * 0.5f, d, d));
            return;
        }
        const float r = d * 0.5f;
        g.setColour(juce::Colour(0xff020304));
        g.fillEllipse(cx - r - 0.9f, cy - r - 0.9f, d + 1.8f, d + 1.8f);
        juce::ColourGradient sg(palette::silver.withAlpha(0.45f), cx - r, cy - r,
                                juce::Colour(0xff0a0d10), cx + r, cy + r, false);
        g.setGradientFill(sg);
        g.fillEllipse(cx - r, cy - r, d, d);
        g.setColour(juce::Colour(0xff050709));
        juce::Path socket;
        socket.addPolygon({ cx, cy }, 6, r * 0.54f, juce::MathConstants<float>::pi / 6.0f);
        g.fillPath(socket);
        g.setColour(juce::Colours::white.withAlpha(0.16f));
        g.strokePath(socket, juce::PathStrokeType(0.55f));
    }

    void SkellyLookAndFeel::drawBrushedChassis(juce::Graphics& g, juce::Rectangle<int> bounds) const
    {
        if (chassisGrainTile.isValid())
        {
            g.setTiledImageFill(chassisGrainTile, 0, 0, 1.0f);
            g.fillRect(bounds);
        }
        else
        {
            juce::ColourGradient bg(palette::bgChassisLit, static_cast<float>(bounds.getWidth()) * 0.35f, 0.0f,
                                    palette::bgChassis, static_cast<float>(bounds.getWidth()) * 0.5f, static_cast<float>(bounds.getHeight()), true);
            g.setGradientFill(bg);
            g.fillRect(bounds);

            g.setColour(juce::Colours::white.withAlpha(0.012f));
            for (int y = 0; y < bounds.getHeight(); y += 3)
                g.drawHorizontalLine(y, 0.0f, static_cast<float>(bounds.getWidth()));
        }

        const float m = 12.0f;
        drawHexScrew(g, m, m, 9.5f);
        drawHexScrew(g, static_cast<float>(bounds.getWidth()) - m, m, 9.5f);
        drawHexScrew(g, m, static_cast<float>(bounds.getHeight()) - m, 9.5f);
        drawHexScrew(g, static_cast<float>(bounds.getWidth()) - m, static_cast<float>(bounds.getHeight()) - m, 9.5f);
    }

    juce::Image SkellyLookAndFeel::getEmblem()
    {
        return juce::ImageCache::getFromMemory(BinaryData::skelly_emblem_png,
                                               BinaryData::skelly_emblem_pngSize);
    }

    void SkellyLookAndFeel::drawSkellyCrest(juce::Graphics& g, juce::Rectangle<float> b, juce::Colour accent)
    {
        const float cx = b.getCentreX();
        const float cy = b.getCentreY();
        const float s  = juce::jmin(b.getWidth(), b.getHeight()) * 0.45f;

        juce::Path skull;
        skull.addEllipse(cx - s, cy - s * 0.95f, s * 2.0f, s * 1.55f);
        skull.addRoundedRectangle(cx - s * 0.58f, cy + s * 0.2f, s * 1.16f, s * 0.75f, 2.5f);
        g.setColour(accent);
        g.fillPath(skull);

        g.setColour(palette::bgChassis);
        g.fillEllipse(cx - s * 0.55f, cy - s * 0.25f, s * 0.42f, s * 0.44f);
        g.fillEllipse(cx + s * 0.13f, cy - s * 0.25f, s * 0.42f, s * 0.44f);

        juce::Path nose;
        nose.addTriangle(cx, cy + s * 0.12f, cx - s * 0.14f, cy + s * 0.38f, cx + s * 0.14f, cy + s * 0.38f);
        g.fillPath(nose);
    }

    void SkellyLookAndFeel::drawSkellyCrestOutline(juce::Graphics& g, juce::Rectangle<float> b, juce::Colour strokeCol)
    {
        const float cx = b.getCentreX();
        const float cy = b.getCentreY();
        const float s  = juce::jmin(b.getWidth(), b.getHeight()) * 0.44f;

        // Clean inline/outline skull emblem (smooth dome + sculpted jaw + subtle eye/nose cutouts)
        juce::Path outline;
        outline.startNewSubPath(cx - s * 0.46f, cy + s * 0.34f);
        outline.cubicTo(cx - s * 0.92f, cy + s * 0.18f, cx - s * 0.98f, cy - s * 0.76f, cx, cy - s * 0.80f);
        outline.cubicTo(cx + s * 0.98f, cy - s * 0.76f, cx + s * 0.92f, cy + s * 0.18f, cx + s * 0.46f, cy + s * 0.34f);
        outline.lineTo(cx + s * 0.46f, cy + s * 0.64f);
        outline.cubicTo(cx + s * 0.46f, cy + s * 0.78f, cx + s * 0.32f, cy + s * 0.82f, cx + s * 0.22f, cy + s * 0.82f);
        outline.lineTo(cx - s * 0.22f, cy + s * 0.82f);
        outline.cubicTo(cx - s * 0.32f, cy + s * 0.82f, cx - s * 0.46f, cy + s * 0.78f, cx - s * 0.46f, cy + s * 0.64f);
        outline.closeSubPath();

        // Faint recessed tint fill + crisp outline stroke
        g.setColour(strokeCol.withAlpha(0.06f));
        g.fillPath(outline);
        g.setColour(strokeCol.withAlpha(0.76f));
        g.strokePath(outline, juce::PathStrokeType(1.35f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Hollow outline eyes
        g.drawEllipse(cx - s * 0.56f, cy - s * 0.22f, s * 0.38f, s * 0.36f, 1.15f);
        g.drawEllipse(cx + s * 0.18f, cy - s * 0.22f, s * 0.38f, s * 0.36f, 1.15f);

        // Inverted triangle nose outline
        juce::Path nose;
        nose.startNewSubPath(cx, cy + s * 0.14f);
        nose.lineTo(cx - s * 0.11f, cy + s * 0.34f);
        nose.lineTo(cx + s * 0.11f, cy + s * 0.34f);
        nose.closeSubPath();
        g.strokePath(nose, juce::PathStrokeType(1.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Two subtle teeth divider lines
        g.setColour(strokeCol.withAlpha(0.55f));
        g.drawLine(cx - s * 0.15f, cy + s * 0.58f, cx - s * 0.15f, cy + s * 0.81f, 1.0f);
        g.drawLine(cx + s * 0.15f, cy + s * 0.58f, cx + s * 0.15f, cy + s * 0.81f, 1.0f);
    }
} // namespace skelly
