#pragma once

#include <JuceHeader.h>
#include "SkellyLookAndFeel.h"

namespace skelly
{
    class LevelMeter final : public juce::Component
    {
    public:
        explicit LevelMeter(bool vertical = true) : isVertical(vertical)
        {
            setOpaque(true);
        }

        void setTint(juce::Colour value)
        {
            if (value != tint) { tint = value; repaint(); }
        }

        void setLevelLinear(float peakLinear) noexcept
        {
            // Fast attack, smooth hardware-style decay
            if (peakLinear >= smoothed)
                smoothed = peakLinear;
            else
                smoothed = smoothed * 0.84f + peakLinear * 0.16f;

            const int newSegments = segmentsFor(smoothed);
            if (newSegments != lastDrawn)
            {
                lastDrawn = newSegments;
                repaint();
            }
        }

        void paint(juce::Graphics& g) override
        {
            const auto r = getLocalBounds().toFloat();
            g.fillAll(palette::bgBay);

            const int numSegs = segmentCount();
            const int litSegs = segmentsFor(smoothed);

            for (int i = 0; i < numSegs; ++i)
            {
                const float ceilingDb = -60.0f + 60.0f * static_cast<float>(i + 1) / static_cast<float>(numSegs);
                juce::Colour col = tint;
                if (ceilingDb >= 0.0f)       col = palette::crimson;
                else if (ceilingDb >= -9.0f) col = palette::amber;

                const bool lit = (i < litSegs);
                g.setColour(lit ? col : palette::borderLight.withAlpha(0.56f));

                if (isVertical)
                {
                    const float segH = r.getHeight() / static_cast<float>(numSegs);
                    const float sy = r.getBottom() - static_cast<float>(i + 1) * segH;
                    g.fillRect(r.getX() + 1.0f, sy + 1.0f, r.getWidth() - 2.0f, juce::jmax(1.5f, segH - 1.8f));
                }
                else
                {
                    const float segW = r.getWidth() / static_cast<float>(numSegs);
                    const float sx = r.getX() + static_cast<float>(i) * segW;
                    g.fillRect(sx + 1.0f, r.getY() + 1.0f, juce::jmax(1.5f, segW - 1.8f), r.getHeight() - 2.0f);
                }
            }
        }

    private:
        bool isVertical = true;
        float smoothed  = 0.0f;
        juce::Colour tint = palette::emerald;
        int lastDrawn = -1;
        int segmentCount() const noexcept { return isVertical ? 28 : 18; }
        int segmentsFor(float value) const noexcept
        {
            const auto db = juce::Decibels::gainToDecibels(value, -60.0f);
            const auto fraction = juce::jlimit(0.0f, 1.0f, (db + 60.0f) / 60.0f);
            const int count = segmentCount();
            // Reserve the final red segment for actual full scale.
            return value >= 1.0f ? count : juce::jmin(count - 1, juce::roundToInt(fraction * count));
        }
    };
} // namespace skelly
