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

        void clear() noexcept
        {
            const bool changed = lastDrawn > 0 || marker >= 0;
            lastDrawn = 0;
            smoothed = 0.0f;
            marker = -1;
            heldUntil = 0.0;
            if (changed) repaint();
        }

        void setLevelLinear(float peakLinear) noexcept
        {
            // Fast attack, smooth studio-ballistic decay
            if (peakLinear >= smoothed)
                smoothed = peakLinear;
            else
                smoothed = smoothed * 0.84f + peakLinear * 0.16f;

            const int newSegments = segmentsFor(smoothed);
            const auto now = juce::Time::getMillisecondCounterHiRes();
            const int instantaneous = segmentsFor(peakLinear) - 1;
            const auto oldMarker = marker;
            if (instantaneous >= 0 && instantaneous >= marker)
            {
                marker = instantaneous;
                heldUntil = now + 760.0;
            }
            else if (now >= heldUntil)
                marker = -1;
            if (newSegments != lastDrawn || oldMarker != marker)
            {
                lastDrawn = newSegments;
                repaint();
            }
        }

        void paint(juce::Graphics& g) override
        {
            const auto r = getLocalBounds().toFloat();
            g.fillAll(palette::bgBay.darker(0.35f));

            const int numSegs = segmentCount();
            const int litSegs = segmentsFor(smoothed);

            for (int i = 0; i < numSegs; ++i)
            {
                const float norm = static_cast<float>(i + 1) / static_cast<float>(numSegs);
                const float ceilingDb = -60.0f + 60.0f * norm;

                // Studio-grade smooth multi-stop LED gradient (cool tint -> luminous accent -> amber -> crimson)
                juce::Colour col = tint;
                if (ceilingDb >= 0.0f)
                    col = palette::crimson;
                else if (ceilingDb >= -10.0f)
                    col = palette::amber.interpolatedWith(palette::crimson, juce::jlimit(0.0f, 1.0f, (ceilingDb + 10.0f) / 10.0f) * 0.45f);
                else if (ceilingDb >= -20.0f)
                    col = tint.interpolatedWith(palette::amber, (ceilingDb + 20.0f) / 10.0f * 0.55f);
                else
                    col = tint.interpolatedWith(palette::iceCyan, (1.0f - norm) * 0.36f);

                const bool lit = (i < litSegs);
                const bool isPeak = (!lit && i == marker);

                juce::Rectangle<float> cell;
                if (isVertical)
                {
                    const float segH = r.getHeight() / static_cast<float>(numSegs);
                    const float sy = r.getBottom() - static_cast<float>(i + 1) * segH;
                    const auto gap = juce::jmin(1.6f, segH * 0.30f);
                    cell = { r.getX() + 1.2f, sy + gap * 0.5f, r.getWidth() - 2.4f, segH - gap };
                }
                else
                {
                    const float segW = r.getWidth() / static_cast<float>(numSegs);
                    const float sx = r.getX() + static_cast<float>(i) * segW;
                    const auto gap = juce::jmin(1.6f, segW * 0.30f);
                    cell = { sx + gap * 0.5f, r.getY() + 1.2f, segW - gap, r.getHeight() - 2.4f };
                }

                if (lit)
                {
                    g.setColour(col.withAlpha(0.24f));
                    g.fillRoundedRectangle(cell.expanded(0.8f, 0.5f), 0.9f);
                    g.setColour(col.brighter(0.06f));
                    g.fillRoundedRectangle(cell, 0.65f);
                    if (cell.getHeight() >= 3.0f)
                    {
                        g.setColour(juce::Colours::white.withAlpha(0.28f));
                        g.fillRect(cell.withHeight(0.75f).reduced(1.0f, 0.0f));
                    }
                }
                else if (isPeak)
                {
                    g.setColour(col.withAlpha(0.36f));
                    g.fillRoundedRectangle(cell.expanded(0.6f, 0.5f), 0.85f);
                    g.setColour(col.interpolatedWith(palette::textPrimary, 0.45f));
                    g.fillRoundedRectangle(cell, 0.65f);
                }
                else
                {
                    g.setColour(palette::borderLight.withAlpha(ceilingDb >= 0.0f ? 0.36f : 0.25f));
                    g.fillRoundedRectangle(cell, 0.6f);
                }
            }

            // Crisp recessed glass bezel edge
            g.setColour(palette::edge.withAlpha(0.25f));
            g.drawRect(r, 0.6f);
        }

    private:
        bool isVertical = true;
        float smoothed  = 0.0f;
        juce::Colour tint = palette::emerald;
        int lastDrawn = -1;
        int marker = -1;
        double heldUntil = 0.0;
        int segmentCount() const noexcept { return isVertical ? 30 : 20; }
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
