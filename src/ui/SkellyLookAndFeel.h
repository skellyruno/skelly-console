#pragma once

#include <JuceHeader.h>

namespace skelly
{
    namespace palette
    {
        static const juce::Colour bgChassis     { 0xff0b1116 };
        static const juce::Colour bgStrip       { 0xff131d25 };
        static const juce::Colour bgBay         { 0xff0a1117 };
        static const juce::Colour bgPanel       { 0xff19262f };
        static const juce::Colour borderDark    { 0xff25323d };
        static const juce::Colour borderLight   { 0xff394b56 };

        static const juce::Colour emerald       { 0xff39ff1b }; // Print inserts & active hardware LED
        static const juce::Colour emeraldDim    { 0xff133723 };
        static const juce::Colour iceCyan       { 0xff5ce1ff }; // Monitor-only FX (heard, not recorded)
        static const juce::Colour amber         { 0xfff5a623 }; // Latency warning & meter hot zone
        static const juce::Colour crimson       { 0xffff3b5c }; // Clip / Mute

        static const juce::Colour textPrimary   { 0xffeff5f9 };
        static const juce::Colour textSecondary { 0xffadbbc7 };
        static const juce::Colour textMuted     { 0xff8196a5 };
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
