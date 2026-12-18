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

        void setLevelLinear(float peakLinear) noexcept
        {
            // Fast attack, smooth hardware-style decay
            if (peakLinear >= smoothed)
                smoothed = peakLinear;
            else
                smoothed = smoothed * 0.84f + peakLinear * 0.16f;

            if (std::abs(smoothed - lastDrawn) > 0.004f)
            {
                lastDrawn = smoothed;
                repaint();
            }
        }

        void paint(juce::Graphics& g) override
        {
            const auto r = getLocalBounds().toFloat();
            g.fillAll(palette::bgBay);

            const float db = juce::Decibels::gainToDecibels(smoothed, -60.0f);
            const float norm = juce::jlimit(0.0f, 1.0f, (db + 60.0f) / 60.0f);

            const int numSegs = isVertical ? 28 : 18;
            const int litSegs = static_cast<int>(norm * static_cast<float>(numSegs) + 0.5f);

            for (int i = 0; i < numSegs; ++i)
            {
                const float frac = static_cast<float>(i) / static_cast<float>(numSegs);
                juce::Colour col = palette::emerald;
                if (frac > 0.90f)      col = palette::crimson;
                else if (frac > 0.78f) col = palette::amber;

                const bool lit = (i < litSegs);
                g.setColour(lit ? col : palette::borderLight.withAlpha(0.46f));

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
        float lastDrawn = -1.0f;
    };
} // namespace skelly
