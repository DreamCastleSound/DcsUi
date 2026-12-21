#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "LayerRenderer.h"
#include "Style.h"

namespace dcs::ui
{

    class DcsPanel : public juce::Component
    {
    public:
        explicit DcsPanel(const LayerStyle &initialStyle = {}) : style(initialStyle)
        {
            setInterceptsMouseClicks(false, false);
            setBufferedToImage(true); // JUCE caches & blits smoothly during window resize
        }

        void setStyle(const LayerStyle &newStyle)
        {
            style = newStyle;
            repaint();
        }

        void mouseWheelMove(const juce::MouseEvent &e, const juce::MouseWheelDetails &wheel) override
        {
            if (auto *parent = getParentComponent())
                parent->mouseWheelMove(e.getEventRelativeTo(parent), wheel);
        }

        void setFreezeCacheDuringResize(bool shouldFreeze)
        {
            if (freezeCache == shouldFreeze)
                return;

            if (shouldFreeze && getWidth() > 0 && getHeight() > 0)
            {
                cachedImage = juce::Image(juce::Image::ARGB, getWidth(), getHeight(), true);
                juce::Graphics cg(cachedImage);
                renderLayerToGraphics(cg, style, getLocalBounds().toFloat(), 0.0f);
            }
            else if (!shouldFreeze)
            {
                cachedImage = {};
                repaint();
            }
            freezeCache = shouldFreeze;
        }

        const LayerStyle &getStyle() const noexcept { return style; }

        void paint(juce::Graphics &g) override
        {
            if (freezeCache && cachedImage.isValid())
            {
                g.drawImageAt(cachedImage, 0, 0);
                return;
            }
            renderLayerToGraphics(g, style, getLocalBounds().toFloat(), 0.0f);
        }

    private:
        LayerStyle style;
        bool freezeCache = false;
        juce::Image cachedImage;
    };

    inline LayerStyle makeChassisPanelStyle()
    {
        LayerStyle s;
        s.mask.type = ShapeType::RoundedRect;
        s.mask.cornerRadius = 8.0f;
        s.borderWidth = 1.0f;
        s.borderColor = juce::Colour(0xff38404d);
        s.dropShadow = juce::Colours::black.withAlpha(0.45f);
        s.dropShadowBlur = 10.0f;
        s.dropShadowOffsetY = 4.0f;
        s.gradient = GradientMode::LinearVertical;
        s.colorTop = juce::Colour(0xff2c323b);
        s.colorBottom = juce::Colour(0xff1c2026);
        s.bevelTop = juce::Colours::white.withAlpha(0.14f);
        s.bevelBottom = juce::Colours::black.withAlpha(0.45f);
        s.texture = TextureMode::BrushedMetal;
        s.textureAmount = 0.06f;
        s.vignetteAmount = 0.22f;
        return s;
    }

    inline LayerStyle makeRecessedWellStyle()
    {
        LayerStyle s;
        s.mask.type = ShapeType::RoundedRect;
        s.mask.cornerRadius = 6.0f;
        s.borderWidth = 1.0f;
        s.borderColor = juce::Colour(0xff2a303a);
        s.dropShadowBlur = 0.0f;
        s.inlayWidth = 4.5f;
        s.gradient = GradientMode::Radial;
        s.colorTop = juce::Colour(0xff15181e);
        s.colorBottom = juce::Colour(0xff0d0f13);
        s.bevelTop = juce::Colours::black.withAlpha(0.65f);
        s.bevelBottom = juce::Colours::white.withAlpha(0.08f);
        s.texture = TextureMode::Scanlines;
        s.textureAmount = 0.10f;
        s.vignetteAmount = 0.35f;
        s.light1.enabled = false;
        return s;
    }

    inline LayerStyle makeGlassOverlayStyle(float curve = 0.35f)
    {
        LayerStyle s;
        s.mask.type = ShapeType::RoundedRect;
        s.mask.cornerRadius = 6.0f;
        s.borderWidth = 1.0f;
        s.borderColor = juce::Colours::white.withAlpha(0.12f);
        s.dropShadowBlur = 0.0f;
        s.gradient = GradientMode::GlassHorizon;
        s.glassCurve = curve;
        s.colorTop = juce::Colours::white.withAlpha(0.14f);
        s.colorBottom = juce::Colours::transparentBlack;
        s.bevelTop = juce::Colours::white.withAlpha(0.04f);
        s.bevelBottom = juce::Colours::transparentBlack;
        s.light1.enabled = false;
        return s;
    }

} // namespace dcs::ui