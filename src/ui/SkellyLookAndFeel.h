#pragma once

#include <JuceHeader.h>

namespace skelly
{
    enum class ConsoleTheme : int
    {
        skellyGreen = 0, // Classic dark anodized + Skelly phosphor green
        uadAmber    = 1, // Warm charcoal-bronze + vintage VU amber
        arcticSlate = 2, // Midnight slate-blue + glacier cyan
        count       = 3
    };

    namespace palette
    {
        struct ThemeColors
        {
            const char* name;
            juce::Colour bgChassis;
            juce::Colour bgChassisLit;
            juce::Colour bgStrip;
            juce::Colour bgStripTop;
            juce::Colour bgBay;
            juce::Colour bgPanel;
            juce::Colour bgRailTop;
            juce::Colour bgRailBottom;
            juce::Colour borderDark;
            juce::Colour borderLight;
            juce::Colour emerald;       // Primary console accent (Print / Mic / Active)
            juce::Colour emeraldDim;
            juce::Colour iceCyan;       // Secondary accent (Cue / Monitor FX / Line)
            juce::Colour amber;         // Latency warning / Dim / Meter hot
            juce::Colour crimson;       // Clip / Mute
            juce::Colour textPrimary;
            juce::Colour textSecondary;
            juce::Colour textMuted;
            juce::Colour edge;
            juce::Colour silver;
        };

        const ThemeColors& theme(ConsoleTheme t) noexcept;
        ConsoleTheme currentTheme() noexcept;
        void setCurrentTheme(ConsoleTheme t) noexcept;
        const char* currentThemeName() noexcept;

        // Mutable runtime palette kept in sync with the active theme.
        extern juce::Colour bgChassis;
        extern juce::Colour bgChassisLit;
        extern juce::Colour bgStrip;
        extern juce::Colour bgStripTop;
        extern juce::Colour bgBay;
        extern juce::Colour bgPanel;
        extern juce::Colour bgRailTop;
        extern juce::Colour bgRailBottom;
        extern juce::Colour borderDark;
        extern juce::Colour borderLight;

        extern juce::Colour emerald;
        extern juce::Colour emeraldDim;
        extern juce::Colour iceCyan;
        extern juce::Colour amber;
        extern juce::Colour crimson;

        extern juce::Colour textPrimary;
        extern juce::Colour textSecondary;
        extern juce::Colour textMuted;
        extern juce::Colour edge;
        extern juce::Colour silver;

        inline juce::FontOptions print(float size, int style = juce::Font::plain)
        {
           #if JUCE_WINDOWS
            return juce::FontOptions("Segoe UI", size, style);
           #else
            return juce::FontOptions(size, style);
           #endif
        }

        inline juce::FontOptions digits(float size, int style = juce::Font::plain)
        {
           #if JUCE_WINDOWS
            return juce::FontOptions("Consolas", size, style);
           #else
            return juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), size, style);
           #endif
        }
    } // namespace palette

    class SkellyLookAndFeel final : public juce::LookAndFeel_V4
    {
    public:
        SkellyLookAndFeel();

        void setTheme(ConsoleTheme theme);
        ConsoleTheme getTheme() const noexcept { return activeTheme; }
        ConsoleTheme cycleTheme();

        void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                              float sliderPosProportional, float rotaryStartAngle,
                              float rotaryEndAngle, juce::Slider& slider) override;

        void drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                              float sliderPos, float minSliderPos, float maxSliderPos,
                              const juce::Slider::SliderStyle style, juce::Slider& slider) override;

        void drawButtonBackground(juce::Graphics& g, juce::Button& button,
                                  const juce::Colour& backgroundColour,
                                  bool shouldDrawButtonAsHighlighted,
                                  bool shouldDrawButtonAsDown) override;

        juce::Font getTextButtonFont(juce::TextButton&, int buttonHeight) override;
        juce::Font getPopupMenuFont() override;
        void drawPopupMenuBackground(juce::Graphics&, int width, int height) override;
        void drawPopupMenuItem(juce::Graphics&, const juce::Rectangle<int>& area,
                               bool isSeparator, bool isActive, bool isHighlighted,
                               bool isTicked, bool hasSubMenu,
                               const juce::String& text, const juce::String& shortcutKeyText,
                               const juce::Drawable* icon, const juce::Colour* textColour) override;
        void drawPopupMenuSectionHeader(juce::Graphics&, const juce::Rectangle<int>& area,
                                        const juce::String& sectionName) override;
        void getIdealPopupMenuItemSize(const juce::String& text, bool isSeparator,
                                       int standardMenuItemHeight, int& idealWidth, int& idealHeight) override;
        void drawScrollbar(juce::Graphics&, juce::ScrollBar&, int x, int y, int width, int height,
                           bool isScrollbarVertical, int thumbStartPosition, int thumbSize,
                           bool isMouseOver, bool isMouseDown) override;
        static void drawGlass(juce::Graphics&, juce::Rectangle<float>, bool subtleHighlight = true, bool diagonalSheen = false);
        static void drawRackPanel(juce::Graphics&, juce::Rectangle<float>, bool inset = false);
        static void drawOledWell(juce::Graphics&, juce::Rectangle<float>, juce::Colour tint);
        static void drawBrushedGrain(juce::Graphics&, juce::Rectangle<float>, float strength = 1.0f);
        void drawHexScrew(juce::Graphics& g, float cx, float cy, float diameter) const;
        void drawBrushedChassis(juce::Graphics& g, juce::Rectangle<int> bounds) const;
        static juce::Image getEmblem();
        static void drawSkellyCrest(juce::Graphics& g, juce::Rectangle<float> bounds, juce::Colour accent);
        static void drawSkellyCrestOutline(juce::Graphics& g, juce::Rectangle<float> bounds, juce::Colour strokeCol);

    private:
        void applyPaletteColours();
        void loadBlenderHardwareAssets();
        static juce::Image getAnodizedGrainTile();

        ConsoleTheme activeTheme = ConsoleTheme::skellyGreen;
        juce::Image preampKnobStrip;
        juce::Image masterKnobStrip;
        juce::Image faderCapImage;
        juce::Image chassisGrainTile;
        juce::Image hexScrewImage;
        int knobStripFrames = 128;
    };
} // namespace skelly
