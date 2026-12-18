#pragma once

#include <JuceHeader.h>

namespace skelly
{
    namespace palette
    {
        static const juce::Colour bgChassis     { 0xff090c0f };
        static const juce::Colour bgStrip       { 0xff13171a };
        static const juce::Colour bgBay         { 0xff080b0e };
        static const juce::Colour bgPanel       { 0xff1d2328 };
        static const juce::Colour borderDark    { 0xff262d32 };
        static const juce::Colour borderLight   { 0xff3c454c };

        static const juce::Colour emerald       { 0xff39ff1b }; // Print inserts & active hardware LED
        static const juce::Colour emeraldDim    { 0xff1b2620 };
        static const juce::Colour iceCyan       { 0xff8cbdc8 }; // Monitor-only FX (heard, not recorded)
        static const juce::Colour amber         { 0xfff5a623 }; // Latency warning & meter hot zone
        static const juce::Colour crimson       { 0xffff3b5c }; // Clip / Mute

        static const juce::Colour textPrimary   { 0xfff1eee8 };
        static const juce::Colour textSecondary { 0xffc3c4be };
        static const juce::Colour textMuted     { 0xffa0a8a9 };
        static const juce::Colour edge     { 0xff62717c };
        static const juce::Colour silver   { 0xffd3d7d5 };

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
        static void drawGlass(juce::Graphics&, juce::Rectangle<float>);
        static void drawRackPanel(juce::Graphics&, juce::Rectangle<float>, bool inset = false);
        void drawHexScrew(juce::Graphics& g, float cx, float cy, float diameter) const;
        void drawBrushedChassis(juce::Graphics& g, juce::Rectangle<int> bounds) const;
        static juce::Image getEmblem();
        static void drawSkellyCrest(juce::Graphics& g, juce::Rectangle<float> bounds, juce::Colour accent);

    private:
        void loadBlenderHardwareAssets();

        juce::Image preampKnobStrip;
        juce::Image masterKnobStrip;
        juce::Image faderCapImage;
        juce::Image chassisGrainTile;
        juce::Image hexScrewImage;
        int knobStripFrames = 128;
    };
} // namespace skelly
