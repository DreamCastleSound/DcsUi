#pragma once
#include <cmath>
#include <juce_gui_basics/juce_gui_basics.h>
#include "LayerRenderer.h"
#include "Style.h"

namespace dcs::ui
{

    enum class RailStyle
    {
        None,
        Arc,
        RulerIn,
        RulerOut
    };
    enum class PointerStyle
    {
        None,
        Dot,
        Line,
        Notch
    };

    struct KnobStyle
    {
        float minAngleRad = -2.356194f; // -135 deg
        float maxAngleRad = 2.356194f;  // +135 deg

        RailStyle railStyle = RailStyle::RulerIn;
        juce::Colour railColor{0xff282828};
        juce::Colour fillColor{0xffffa830};
        bool fillRail = true;
        bool fillRuler = true;
        float fillGlowRadius = 0.0f; // 0 = off; > 0 adds an LED aura around the active fill
        float fillGlowAlpha = 0.35f; // intensity of the LED glow

        int bigSteps = 4;
        int smallSteps = 8;

        LayerStyle shadowLayer;
        LayerStyle skirt;
        LayerStyle crown;
        LayerStyle cap;

        PointerStyle pointer = PointerStyle::Line;
        juce::Colour pointerColor{0xfff8fafc};
        bool pointerOnCap = true;
    };

    inline KnobStyle makeDefaultGearKnobStyle()
    {
        KnobStyle ks;

        ShapeMask gearMask;
        gearMask.type = ShapeType::GearDented;
        gearMask.sizeScale = 0.84f;
        gearMask.dentCount = 16;
        gearMask.dentGap = 0.05f;
        gearMask.dentSize = 0.06f;

        ks.shadowLayer.enabled = false;
        ks.shadowLayer.gradient = GradientMode::DropShadow;
        ks.shadowLayer.mask = gearMask;
        ks.shadowLayer.rotatesWithValue = true;
        ks.shadowLayer.dropShadow = juce::Colours::black.withAlpha(0.32f);
        ks.shadowLayer.dropShadowBlur = 6.0f;
        ks.shadowLayer.dropShadowOffsetX = 0.0f;
        ks.shadowLayer.dropShadowOffsetY = 0.0f;
        ks.shadowLayer.shadowStretchX = 1.00f;
        ks.shadowLayer.shadowStretchY = 1.00f;

        ks.skirt.enabled = false;

        ks.crown.enabled = true;
        ks.crown.rotatesWithValue = true;
        ks.crown.mask = gearMask;
        ks.crown.mask.sizeScale = 0.75f;
        ks.crown.borderWidth = 0.4f;
        ks.crown.bevelTop = juce::Colours::transparentBlack;
        ks.crown.bevelBottom = juce::Colours::transparentBlack;
        ks.crown.dropShadow = juce::Colours::black.withAlpha(0.32f);
        ks.crown.dropShadowBlur = 3.0f;
        ks.crown.dropShadowOffsetY = 1.25f;
        ks.crown.shadowStretchX = 1.00f;
        ks.crown.shadowStretchY = 1.00f;
        ks.crown.inlayWidth = 0.0f;
        ks.crown.inlayBlur = 0.0f;
        ks.crown.inlayColor = juce::Colour(0x59000000);
        ks.crown.gradient = GradientMode::LinearVertical;
        ks.crown.colorTop = juce::Colour(0xff3b424c);
        ks.crown.colorBottom = juce::Colour(0xff1c2026);
        ks.crown.texture = TextureMode::FineNoise;
        ks.crown.textureAmount = 0.06f;

        ks.cap.enabled = true;
        ks.cap.rotatesWithValue = true;
        ks.cap.mask.type = ShapeType::Circle;
        ks.cap.mask.sizeScale = 0.56f;
        ks.cap.dropShadowBlur = 3.0f;
        ks.cap.dropShadowOffsetY = 1.1f;
        ks.cap.shadowStretchY = 1.0f;
        ks.cap.inlayWidth = 0.0f;
        ks.cap.inlayBlur = 0.0f;
        ks.cap.bevelTop = juce::Colours::white.withAlpha(0.36f);
        ks.cap.bevelBottom = juce::Colours::black.withAlpha(0.36f);
        ks.cap.borderWidth = 0.0f;
        ks.cap.gradient = GradientMode::ConicChrome;
        ks.cap.colorTop = juce::Colour(0xff525b66);
        ks.cap.colorBottom = juce::Colour(0xff252a32);
        ks.cap.texture = TextureMode::BrushedMetal;
        ks.cap.textureAmount = 0.09f;

        return ks;
    }

    class DcsKnob : public juce::Slider
    {
    public:
        KnobStyle style;

        explicit DcsKnob(const KnobStyle &initialStyle = makeDefaultGearKnobStyle())
            : style(initialStyle)
        {
            setSliderStyle(juce::Slider::RotaryVerticalDrag);
            setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        }

        void setStyle(const KnobStyle &newStyle)
        {
            style = newStyle;
            repaint();
        }

        void paint(juce::Graphics &g) override
        {
            const float side = static_cast<float>(juce::jmin(getWidth(), getHeight()));
            if (side <= 0.0f)
                return;

            const auto bounds = getLocalBounds().toFloat().withSizeKeepingCentre(side, side);
            const float norm = static_cast<float>(valueToProportionOfLength(getValue()));
            const float angle = style.minAngleRad + norm * (style.maxAngleRad - style.minAngleRad);

            drawRailAndTicks(g, bounds, norm);
            renderLayerToGraphics(g, style.shadowLayer, bounds, angle);
            renderLayerToGraphics(g, style.skirt, bounds, angle);
            renderLayerToGraphics(g, style.crown, bounds, angle);
            renderLayerToGraphics(g, style.cap, bounds, angle);
            drawPointer(g, bounds, angle);
        }

    private:
        void drawRailAndTicks(juce::Graphics &g, juce::Rectangle<float> bounds, float normValue) const
        {
            if (style.railStyle == RailStyle::None)
                return;

            const auto c = bounds.getCentre();
            const float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.45f;
            const float activeAngle = style.minAngleRad + normValue * (style.maxAngleRad - style.minAngleRad);

            if (style.railStyle == RailStyle::Arc)
            {
                const float strokeW = juce::jmax(1.8f, radius * 0.06f);
                juce::Path bgArc;
                bgArc.addCentredArc(c.x, c.y, radius, radius, 0.0f, style.minAngleRad, style.maxAngleRad, true);
                g.setColour(style.railColor);
                g.strokePath(bgArc, juce::PathStrokeType(strokeW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

                if (style.fillRail && normValue > 0.001f)
                {
                    juce::Path fgArc;
                    fgArc.addCentredArc(c.x, c.y, radius, radius, 0.0f, style.minAngleRad, activeAngle, true);

                    if (style.fillGlowRadius > 0.0f && style.fillGlowAlpha > 0.0f)
                    {
                        g.setColour(style.fillColor.withAlpha(style.fillGlowAlpha * 0.35f));
                        g.strokePath(fgArc, juce::PathStrokeType(strokeW + style.fillGlowRadius * 1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

                        g.setColour(style.fillColor.withAlpha(style.fillGlowAlpha * 0.70f));
                        g.strokePath(fgArc, juce::PathStrokeType(strokeW + style.fillGlowRadius * 0.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                    }

                    g.setColour(style.fillColor);
                    g.strokePath(fgArc, juce::PathStrokeType(strokeW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                }
                return;
            }

            const int totalTicks = juce::jmax(2, style.bigSteps * juce::jmax(1, style.smallSteps));
            const bool outward = (style.railStyle == RailStyle::RulerOut);
            juce::Path litGlowPath;

            for (int i = 0; i <= totalTicks; ++i)
            {
                const float t = static_cast<float>(i) / static_cast<float>(totalTicks);
                const float a = style.minAngleRad + t * (style.maxAngleRad - style.minAngleRad);
                const bool isBig = (i % juce::jmax(1, style.smallSteps) == 0);

                const float tickLen = radius * (isBig ? 0.11f : 0.06f);
                const float rInner = outward ? radius : (radius - tickLen);
                const float rOuter = outward ? (radius + tickLen) : radius;

                const float x1 = c.x + std::sin(a) * rInner;
                const float y1 = c.y - std::cos(a) * rInner;
                const float x2 = c.x + std::sin(a) * rOuter;
                const float y2 = c.y - std::cos(a) * rOuter;

                const bool lit = style.fillRuler && (t <= normValue + 0.0001f);
                if (lit && style.fillGlowRadius > 0.0f && style.fillGlowAlpha > 0.0f)
                    litGlowPath.addLineSegment(juce::Line<float>(x1, y1, x2, y2), isBig ? 1.8f : 1.0f);

                g.setColour(lit ? style.fillColor : style.railColor);
                g.drawLine(x1, y1, x2, y2, isBig ? 1.8f : 1.0f);
            }

            if (!litGlowPath.isEmpty())
            {
                g.setColour(style.fillColor.withAlpha(style.fillGlowAlpha * 0.35f));
                g.strokePath(litGlowPath, juce::PathStrokeType(style.fillGlowRadius * 1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

                g.setColour(style.fillColor.withAlpha(style.fillGlowAlpha * 0.65f));
                g.strokePath(litGlowPath, juce::PathStrokeType(style.fillGlowRadius * 0.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

                g.setColour(style.fillColor);
                g.strokePath(litGlowPath, juce::PathStrokeType(1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::butt));
            }
        }

        void drawPointer(juce::Graphics &g, juce::Rectangle<float> bounds, float angleRad) const
        {
            if (style.pointer == PointerStyle::None)
                return;

            const auto c = bounds.getCentre();
            const float baseScale = style.pointerOnCap ? style.cap.mask.sizeScale : style.crown.mask.sizeScale;
            const float maxR = (juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f - 6.0f) * baseScale;
            const float sinA = std::sin(angleRad);
            const float cosA = -std::cos(angleRad);

            g.setColour(style.pointerColor);

            switch (style.pointer)
            {
            case PointerStyle::Dot:
            {
                const float dist = maxR * 0.68f;
                const float dotR = juce::jmax(1.8f, maxR * 0.10f);
                g.fillEllipse(c.x + sinA * dist - dotR, c.y + cosA * dist - dotR, dotR * 2.0f, dotR * 2.0f);
                break;
            }
            case PointerStyle::Line:
            {
                const float w = juce::jmax(1.8f, maxR * 0.08f);
                g.drawLine(c.x + sinA * (maxR * 0.25f), c.y + cosA * (maxR * 0.25f),
                           c.x + sinA * (maxR * 0.85f), c.y + cosA * (maxR * 0.85f), w);
                break;
            }
            case PointerStyle::Notch:
            {
                const float w = juce::jmax(2.2f, maxR * 0.12f);
                g.drawLine(c.x + sinA * (maxR * 0.60f), c.y + cosA * (maxR * 0.60f),
                           c.x + sinA * (maxR * 0.96f), c.y + cosA * (maxR * 0.96f), w);
                break;
            }
            case PointerStyle::None:
            default:
                break;
            }
        }
    };

} // namespace dcs::ui