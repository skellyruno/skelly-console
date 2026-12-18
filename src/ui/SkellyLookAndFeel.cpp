#include "SkellyLookAndFeel.h"
#include <BinaryData.h>

namespace skelly
{
    SkellyLookAndFeel::SkellyLookAndFeel()
    {
        setColour(juce::ResizableWindow::backgroundColourId, palette::bgChassis);
        setColour(juce::TextButton::buttonColourId, palette::bgPanel);
        setColour(juce::TextButton::buttonOnColourId, palette::emeraldDim);
        setColour(juce::TextButton::textColourOffId, palette::textPrimary);
        setColour(juce::TextButton::textColourOnId, palette::emerald);
        setColour(juce::ComboBox::backgroundColourId, palette::bgBay);
        setColour(juce::ComboBox::outlineColourId, palette::borderLight);
        setColour(juce::ComboBox::textColourId, palette::textPrimary);
        setColour(juce::PopupMenu::backgroundColourId, palette::bgPanel);
        setColour(juce::PopupMenu::highlightedBackgroundColourId, palette::emeraldDim);
        setColour(juce::PopupMenu::textColourId, palette::textPrimary);

        loadBlenderHardwareAssets();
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

    void SkellyLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                             float sliderPos, float rotaryStartAngle,
                                             float rotaryEndAngle, juce::Slider& slider)
    {
        const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                                   static_cast<float>(width), static_cast<float>(height)).reduced(2.0f);
        const float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const auto centre = bounds.getCentre();
        const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
        const bool isMaster = (width >= 68 || static_cast<bool>(slider.getProperties().getWithDefault("skellyMasterWheel", false)));

        // 1. Milled recessed well
        g.setColour(palette::bgBay);
        g.fillEllipse(centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);
        g.setColour(juce::Colours::white.withAlpha(0.05f));
        g.drawEllipse(centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f, 1.0f);

        // 2. Silkscreened hairline tick marks
        const int numTicks = isMaster ? 15 : 11;
        for (int i = 0; i < numTicks; ++i)
        {
            const float norm = static_cast<float>(i) / static_cast<float>(numTicks - 1);
            const float a = rotaryStartAngle + norm * (rotaryEndAngle - rotaryStartAngle) - juce::MathConstants<float>::halfPi;
            const float r0 = radius - 1.5f;
            const float r1 = radius - (i == numTicks / 2 ? 4.5f : 3.2f);
            g.setColour(norm <= sliderPos + 0.01f ? palette::emerald.withAlpha(0.75f) : palette::textMuted.withAlpha(0.55f));
            g.drawLine(centre.x + std::cos(a) * r0, centre.y + std::sin(a) * r0,
                       centre.x + std::cos(a) * r1, centre.y + std::sin(a) * r1, 1.0f);
        }

        // 3. Vector LED value arc (razor sharp at any Windows DPI)
        juce::Path bgArc;
        bgArc.addCentredArc(centre.x, centre.y, radius - 3.5f, radius - 3.5f, 0.0f,
                            rotaryStartAngle, rotaryEndAngle, true);
        g.setColour(palette::borderDark.brighter(0.15f));
        g.strokePath(bgArc, juce::PathStrokeType(2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        if (sliderPos > 0.005f)
        {
            juce::Path valArc;
            valArc.addCentredArc(centre.x, centre.y, radius - 3.5f, radius - 3.5f, 0.0f,
                                 rotaryStartAngle, angle, true);
            g.setColour(palette::emerald.withAlpha(0.24f));
            g.strokePath(valArc, juce::PathStrokeType(5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(palette::emerald);
            g.strokePath(valArc, juce::PathStrokeType(2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // 4. Hybrid Blender Cycles Filmstrip (if rendered in assets/hardware/)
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

        // Machined outer ring, knurled edge and a recessed anodized face.
        const float capR = radius * 0.72f;
        const juce::Rectangle<float> cap(centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f);
        g.setColour(juce::Colours::black.withAlpha(0.75f));
        g.fillEllipse(cap.translated(0.0f, capR * 0.14f));
        juce::ColourGradient bevel(juce::Colour(0xff778691), cap.getX(), cap.getY(),
                                    juce::Colour(0xff05080b), cap.getRight(), cap.getBottom(), false);
        bevel.addColour(0.35, juce::Colour(0xff303d48));
        bevel.addColour(0.70, juce::Colour(0xff101820));
        g.setGradientFill(bevel);
        g.fillEllipse(cap);
        for (int ridge = 0; ridge < 32; ++ridge)
        {
            const float a = juce::MathConstants<float>::twoPi * static_cast<float>(ridge) / 32.0f + angle;
            g.setColour((ridge % 2 ? juce::Colours::white : juce::Colours::black).withAlpha(0.18f));
            const float u = std::cos(a), v = std::sin(a);
            g.drawLine(centre.x + u * capR * 0.83f, centre.y + v * capR * 0.83f,
                       centre.x + u * capR * 0.96f, centre.y + v * capR * 0.96f, 0.75f);
        }
        const auto face = cap.reduced(capR * 0.16f);
        juce::ColourGradient anodized(juce::Colour(0xff35434f), face.getX(), face.getY(),
                                     juce::Colour(0xff0d151c), face.getRight(), face.getBottom(), false);
        anodized.addColour(0.38, juce::Colour(0xff27343f));
        g.setGradientFill(anodized);
        g.fillEllipse(face);
        g.setColour(juce::Colours::white.withAlpha(0.10f));
        g.drawEllipse(face, 0.7f);
        juce::Path pointer;
        pointer.addRoundedRectangle(-1.05f, -capR * 0.75f, 2.1f, capR * 0.45f, 0.65f);
        g.setColour(palette::emerald);
        g.fillPath(pointer, juce::AffineTransform::rotation(angle).translated(centre.x, centre.y));
    }

    void SkellyLookAndFeel::drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                                             float sliderPos, float, float,
                                             const juce::Slider::SliderStyle style, juce::Slider& slider)
    {
        if (style == juce::Slider::LinearHorizontal)
        {
            const float cy = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
            const float trackY = cy - 3.0f;
            g.setColour(palette::bgBay);
            g.fillRoundedRectangle(static_cast<float>(x) + 4.0f, trackY, static_cast<float>(width) - 8.0f, 6.0f, 3.0f);
            g.setColour(palette::borderLight);
            g.drawRoundedRectangle(static_cast<float>(x) + 4.0f, trackY, static_cast<float>(width) - 8.0f, 6.0f, 3.0f, 1.0f);

            juce::Rectangle<float> thumb(sliderPos - 7.0f, cy - 8.0f, 14.0f, 16.0f);
            g.setColour(juce::Colours::black.withAlpha(0.75f));
            g.fillRoundedRectangle(thumb.translated(0.0f, 2.0f), 3.0f);
            juce::ColourGradient tg(juce::Colour(0xff323d46), thumb.getX(), thumb.getY(),
                                    juce::Colour(0xff0e1216), thumb.getX(), thumb.getBottom(), false);
            g.setGradientFill(tg);
            g.fillRoundedRectangle(thumb, 3.0f);
            g.setColour(juce::Colour(0xff06080a));
            g.drawRoundedRectangle(thumb, 3.0f, 1.0f);
            g.setColour(palette::emerald);
            g.fillRect(thumb.getCentreX() - 0.85f, thumb.getY() + 2.5f, 1.7f, thumb.getHeight() - 5.0f);
            return;
        }

        if (style != juce::Slider::LinearVertical)
            return;

        const float cx = static_cast<float>(x) + static_cast<float>(width) * 0.5f;

        // Recessed milled fader slot track
        g.setColour(palette::bgBay);
        g.fillRoundedRectangle(cx - 2.5f, static_cast<float>(y) + 6.0f, 5.0f, static_cast<float>(height) - 12.0f, 2.5f);
        g.setColour(juce::Colours::white.withAlpha(0.05f));
        g.drawRoundedRectangle(cx - 2.5f, static_cast<float>(y) + 6.0f, 5.0f, static_cast<float>(height) - 12.0f, 2.5f, 1.0f);

        // Match the slider's actual skew and internal thumb travel.
        const float zeroY = slider.getPositionOfValue(0.0);
        const auto accent = slider.findColour(juce::Slider::trackColourId);
        g.setColour(accent.withAlpha(0.53f));
        g.drawHorizontalLine(static_cast<int>(zeroY), static_cast<float>(x) + 2.0f, static_cast<float>(x + width) - 2.0f);

        const float capW = juce::jmin(28.0f, static_cast<float>(width) - 2.0f);
        const float capH = juce::jlimit(18.0f, 33.0f, static_cast<float>(height) * 0.45f);
        juce::Rectangle<float> cap(cx - capW * 0.5f, sliderPos - capH * 0.5f, capW, capH);

        // Hybrid Blender Cycles fader cap PNG (if rendered)
        if (faderCapImage.isValid())
        {
            g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
            g.drawImage(faderCapImage, cap.expanded(4.0f, 4.0f));
            return;
        }

        // Sleek matte-obsidian sculpted studio fader cap + soft directional cast shadow
        g.setColour(juce::Colours::black.withAlpha(0.80f));
        g.fillRoundedRectangle(cap.translated(0.0f, 6.0f), 4.0f);

        juce::ColourGradient capGrad(juce::Colour(0xff323d47), cap.getX(), cap.getY(),
                                     juce::Colour(0xff2c3640), cap.getX(), cap.getBottom(), false);
        capGrad.addColour(0.24, juce::Colour(0xff13181d));
        capGrad.addColour(0.50, juce::Colour(0xff07090b));
        capGrad.addColour(0.76, juce::Colour(0xff161c22));
        g.setGradientFill(capGrad);
        g.fillRoundedRectangle(cap, 3.5f);

        g.setColour(juce::Colour(0xff050708));
        g.drawRoundedRectangle(cap, 3.5f, 1.0f);
        g.setColour(juce::Colours::white.withAlpha(0.22f));
        g.drawHorizontalLine(static_cast<int>(cap.getY()) + 1, cap.getX() + 2.0f, cap.getRight() - 2.0f);

        for (float ridge : { -8.0f, -5.0f, 5.0f, 8.0f })
        {
            g.setColour(juce::Colours::white.withAlpha(0.15f));
            g.drawHorizontalLine(static_cast<int>(cap.getCentreY() + ridge), cap.getX() + 4.0f, cap.getRight() - 4.0f);
        }
        // Recessed center scoop and the strip's signal-color index.
        g.setColour(palette::bgBay);
        g.fillRect(cap.getX() + 2.0f, cap.getCentreY() - 3.0f, cap.getWidth() - 4.0f, 6.0f);
        g.setColour(accent);
        g.fillRect(cap.getX() + 4.0f, cap.getCentreY() - 0.85f, cap.getWidth() - 8.0f, 1.7f);
    }

    void SkellyLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button,
                                                 const juce::Colour& backgroundColour,
                                                 bool isHovered, bool isDown)
    {
        auto r = button.getLocalBounds().toFloat().reduced(0.5f);
        auto topCol = backgroundColour.brighter(isDown ? 0.04f : (isHovered ? 0.14f : 0.08f));
        auto botCol = backgroundColour.darker(isDown ? 0.05f : 0.22f);

        g.setGradientFill(juce::ColourGradient(topCol, r.getX(), r.getY(), botCol, r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle(r, 4.0f);

        // Top 1px specular keycap bevel
        g.setColour(juce::Colours::white.withAlpha(isDown ? 0.03f : 0.09f));
        g.drawHorizontalLine(static_cast<int>(r.getY()) + 1, r.getX() + 3.0f, r.getRight() - 3.0f);

        // Soft under-key emerald glow when toggled on
        if (button.getToggleState())
        {
            g.setColour(palette::emerald.withAlpha(0.22f));
            g.fillRoundedRectangle(r.reduced(1.5f), 3.0f);
            g.setColour(palette::emerald.withAlpha(0.85f));
            g.drawRoundedRectangle(r, 4.0f, 1.1f);
        }
        else
        {
            g.setColour(isHovered ? palette::borderLight.brighter(0.25f) : palette::borderLight);
            g.drawRoundedRectangle(r, 4.0f, 1.0f);
        }
    }

    void SkellyLookAndFeel::drawHexScrew(juce::Graphics& g, float cx, float cy, float d) const
    {
        if (hexScrewImage.isValid())
        {
            g.drawImage(hexScrewImage, juce::Rectangle<float>(cx - d * 0.5f, cy - d * 0.5f, d, d));
            return;
        }
        const float r = d * 0.5f;
        g.setColour(juce::Colour(0xff030405));
        g.fillEllipse(cx - r - 0.8f, cy - r - 0.8f, d + 1.6f, d + 1.6f);
        juce::ColourGradient sg(juce::Colour(0xff2c353d), cx - r, cy - r, juce::Colour(0xff0b0e11), cx + r, cy + r, false);
        g.setGradientFill(sg);
        g.fillEllipse(cx - r, cy - r, d, d);
        g.setColour(juce::Colour(0xff06080a));
        g.fillEllipse(cx - r * 0.42f, cy - r * 0.42f, d * 0.42f, d * 0.42f);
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
            juce::ColourGradient bg(juce::Colour(0xff131a20), static_cast<float>(bounds.getWidth()) * 0.35f, 0.0f,
                                    palette::bgChassis, static_cast<float>(bounds.getWidth()) * 0.5f, static_cast<float>(bounds.getHeight()), true);
            g.setGradientFill(bg);
            g.fillRect(bounds);

            // Subtle anodized horizontal brushed hairlines
            g.setColour(juce::Colours::white.withAlpha(0.012f));
            for (int y = 0; y < bounds.getHeight(); y += 3)
                g.drawHorizontalLine(y, 0.0f, static_cast<float>(bounds.getWidth()));
        }

        // Corner countersunk rack-rail hex screws
        const float m = 11.0f;
        drawHexScrew(g, m, m, 9.0f);
        drawHexScrew(g, static_cast<float>(bounds.getWidth()) - m, m, 9.0f);
        drawHexScrew(g, m, static_cast<float>(bounds.getHeight()) - m, 9.0f);
        drawHexScrew(g, static_cast<float>(bounds.getWidth()) - m, static_cast<float>(bounds.getHeight()) - m, 9.0f);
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
} // namespace skelly
