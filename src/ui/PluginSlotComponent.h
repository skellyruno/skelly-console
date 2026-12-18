#pragma once

#include <JuceHeader.h>
#include "SkellyLookAndFeel.h"

namespace skelly
{
    class PluginSlotComponent final : public juce::Component
    {
    public:
        std::function<void()> onLeftClick;
        std::function<void()> onRightClick;
        juce::String emptyCaption { "+ ADD VST3" };

        explicit PluginSlotComponent(bool isMonitorSlot = false)
            : monitorStyle(isMonitorSlot) { setWantsKeyboardFocus(true); }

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
                setDescription(loaded ? name + (bypassed ? " (bypassed)" : " (active)") : "Empty VST3 slot");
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
            g.setColour(isLoaded ? (isBypassed ? palette::borderLight : accent.withAlpha(0.55f))
                                 : palette::borderDark);
            if (hasKeyboardFocus(false) || isMouseOver()) g.setColour(accent);
            g.drawRoundedRectangle(r, 3.0f, 1.0f);

            if (!isLoaded)
            {
                g.setColour(palette::textSecondary);
                g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
                g.drawFittedText(emptyCaption, getLocalBounds().reduced(4, 0),
                                 juce::Justification::centred, 1);
                return;
            }

            // Status LED dot
            const juce::Rectangle<float> lamp(r.getX() + 6.0f, r.getCentreY() - 2.5f, 5.0f, 5.0f);
            g.setColour(isBypassed ? palette::textMuted : accent);
            if (isBypassed) g.drawEllipse(lamp, 0.9f);
            else g.fillEllipse(lamp);

            // Plugin name
            g.setColour(isBypassed ? palette::textSecondary : palette::textPrimary);
            g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
            g.drawText(pluginName,
                       getLocalBounds().withTrimmedLeft(15).withTrimmedRight(4),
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
