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
        juce::String emptyCaption { "+   VST3" };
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
            g.setColour(isMouseOver() ? palette::bgPanel.brighter(0.12f)
                                      : (isLoaded ? palette::bgPanel : palette::bgBay));
            g.fillRoundedRectangle(r, 2.5f);

            const auto accent = monitorStyle ? palette::iceCyan : palette::emerald;
            if (isLoaded)
            {
                g.setGradientFill(juce::ColourGradient(palette::bgPanel.brighter(0.12f), 0.0f, r.getY(),
                                  palette::bgBay, 0.0f, r.getBottom(), false));
                g.fillRoundedRectangle(r, 2.5f);
            }
            g.setColour(isLoaded ? (isBypassed ? palette::borderLight : accent.withAlpha(0.28f))
                                 : palette::borderDark.withAlpha(0.78f));
            if (hasKeyboardFocus(false) || isMouseOver()) g.setColour(accent);
            g.drawRoundedRectangle(r, 3.0f, 1.0f);

            if (!isLoaded)
            {
                g.setColour(palette::textSecondary);
                g.setFont(palette::print(10.0f, juce::Font::bold));
                g.drawFittedText(emptyCaption, getLocalBounds().reduced(7, 0),
                                 juce::Justification::centredLeft, 1, 0.75f);
                return;
            }

            // Status LED dot
            const juce::Rectangle<float> lamp(r.getX() + 6.0f, r.getCentreY() - 2.5f, 5.0f, 5.0f);
            g.setColour(isBypassed ? palette::textMuted : accent);
            if (isBypassed) g.drawEllipse(lamp, 0.9f);
            else g.fillEllipse(lamp);

            // Plugin name
            g.setColour(isBypassed ? palette::textSecondary : palette::textPrimary);
            g.setFont(palette::print(11.0f, juce::Font::bold));
            auto titleBox = getLocalBounds().withTrimmedLeft(15).withTrimmedRight(4);
            if (slotNumber > 0 && getWidth() > 97)
            {
                const auto index = titleBox.removeFromRight(19);
                g.setFont(palette::print(9.0f, juce::Font::bold));
                g.setColour(palette::textMuted);
                g.drawText(juce::String(slotNumber).paddedLeft('0', 2), index, juce::Justification::centredRight);
                g.setFont(palette::print(11.0f, juce::Font::bold));
                g.setColour(isBypassed ? palette::textSecondary : palette::textPrimary);
            }
            g.drawText(pluginName, titleBox,
                       juce::Justification::centredLeft, true);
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
