#pragma once

#include <JuceHeader.h>
#include "SkellyLookAndFeel.h"

namespace skelly
{
    class PluginSlotComponent final : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        std::function<void()> onLeftClick;
        std::function<void()> onRightClick;
        juce::String emptyCaption { "+  VST3" };
        int slotNumber = 0;

        explicit PluginSlotComponent(bool isMonitorSlot = false)
            : monitorStyle(isMonitorSlot)
        {
            setWantsKeyboardFocus(true);
            setMouseCursor(juce::MouseCursor::PointingHandCursor);
            setTooltip("Add a VST3 effect");
        }

        bool keyPressed(const juce::KeyPress& key) override
        {
            if (key == juce::KeyPress::returnKey || key == juce::KeyPress::spaceKey)
            {
                if (onLeftClick) onLeftClick();
                return true;
            }
            if (key == juce::KeyPress(juce::KeyPress::F10Key, juce::ModifierKeys(juce::ModifierKeys::shiftModifier), 0))
            {
                if (onRightClick) onRightClick();
                return true;
            }
            return false;
        }

        void focusGained(FocusChangeType) override { repaint(); }
        void focusLost(FocusChangeType) override { repaint(); }

        void updateState(const juce::String& name, bool loaded, bool bypassed)
        {
            if (pluginName != name || isLoaded != loaded || isBypassed != bypassed)
            {
                pluginName = name;
                const auto description = loaded ? name + (bypassed ? " (bypassed)" : " (active)") : "Empty VST3 slot";
                setDescription(description);
                setTooltip(loaded ? description + " | Right-click for options" : "Add a VST3 effect");
                isLoaded   = loaded;
                isBypassed = bypassed;
                repaint();
            }
        }

        void paint(juce::Graphics& g) override
        {
            auto r = getLocalBounds().toFloat().reduced(0.5f);
            const auto accent = monitorStyle ? palette::iceCyan : palette::emerald;
            const bool activeHover = isMouseOver();

            if (isLoaded)
            {
                g.setGradientFill(juce::ColourGradient(
                    palette::bgPanel.brighter(activeHover ? 0.16f : 0.08f), 0.0f, r.getY(),
                    palette::bgBay.brighter(0.05f), 0.0f, r.getBottom(), false));
                g.fillRoundedRectangle(r, 3.0f);

                // UAD-style left accent power rail on loaded FX cartridges
                auto rail = r.withWidth(3.0f).reduced(0.0f, 2.0f).translated(1.5f, 0.0f);
                g.setColour(isBypassed ? palette::textMuted.withAlpha(0.35f) : accent.withAlpha(0.92f));
                g.fillRoundedRectangle(rail, 1.2f);
            }
            else
            {
                g.setColour(activeHover ? palette::bgPanel.interpolatedWith(accent, 0.06f) : palette::bgBay.darker(0.18f));
                g.fillRoundedRectangle(r, 3.0f);
            }

            g.setColour(isLoaded ? (isBypassed ? palette::borderLight.withAlpha(0.75f) : accent.withAlpha(0.38f))
                                 : palette::borderDark.withAlpha(0.88f));
            if (hasKeyboardFocus(false) || activeHover)
                g.setColour(accent.withAlpha(0.88f));
            g.drawRoundedRectangle(r, 3.0f, hasKeyboardFocus(false) ? 1.1f : 0.85f);

            if (!isLoaded)
            {
                g.setColour(activeHover ? palette::textPrimary : palette::textSecondary);
                g.setFont(palette::print(10.5f, juce::Font::bold));
                g.drawFittedText(emptyCaption, getLocalBounds().reduced(8, 0),
                                 juce::Justification::centredLeft, 1, 0.75f);
                return;
            }

            // Status LED dot (hollow ring when bypassed)
            const juce::Rectangle<float> lamp(r.getX() + 8.5f, r.getCentreY() - 2.6f, 5.2f, 5.2f);
            if (isBypassed)
            {
                g.setColour(palette::textMuted);
                g.drawEllipse(lamp, 1.0f);
            }
            else
            {
                g.setColour(accent.withAlpha(0.25f));
                g.fillEllipse(lamp.expanded(2.0f));
                g.setColour(accent);
                g.fillEllipse(lamp);
            }

            // Plugin name + physical slot number
            auto titleBox = getLocalBounds().withTrimmedLeft(18).withTrimmedRight(5);
            if (slotNumber > 0 && getWidth() > 106)
            {
                const auto index = titleBox.removeFromRight(21);
                g.setFont(palette::digits(9.5f, juce::Font::bold));
                g.setColour(palette::textMuted);
                g.drawText(juce::String(slotNumber).paddedLeft('0', 2), index, juce::Justification::centredRight);
            }
            g.setFont(palette::print(11.5f, juce::Font::bold));
            g.setColour(isBypassed ? palette::textSecondary : palette::textPrimary);
            g.drawText(pluginName, titleBox, juce::Justification::centredLeft, true);
        }

        void mouseEnter(const juce::MouseEvent&) override { repaint(); }
        void mouseExit(const juce::MouseEvent&) override { repaint(); }
        void mouseUp(const juce::MouseEvent& e) override
        {
            if (e.mouseWasDraggedSinceMouseDown() || !getLocalBounds().contains(e.getPosition())) return;
            if (e.mods.isPopupMenu())
            {
                if (onRightClick) onRightClick();
            }
            else if (onLeftClick)
            {
                onLeftClick();
            }
        }

    private:
        bool monitorStyle = false;
        bool isLoaded     = false;
        bool isBypassed   = false;
        juce::String pluginName;
    };
} // namespace skelly
