#pragma once
#include <cmath>
#include <juce_gui_basics/juce_gui_basics.h>
#include "Style.h"

namespace dcs::ui
{

    // ============================================================================
    // 1. Geometry Builder: Turns a ShapeMask into a crisp juce::Path
    // ============================================================================
    /*inline juce::Path buildMaskPath(const ShapeMask &mask, juce::Rectangle<float> bounds)
    {
        juce::Path path;
        const float w = bounds.getWidth() * mask.sizeScale;
        const float h = bounds.getHeight() * mask.sizeScale;
        auto area = bounds.withSizeKeepingCentre(w, h);

        if (mask.type == ShapeType::RoundedRect)
        {
            path.addRoundedRectangle(area, mask.cornerRadius);
            return path;
        }

        if (mask.type == ShapeType::Circle || mask.dentCount <= 0)
        {
            path.addEllipse(area);
            return path;
        }

        // ShapeType::GearDented
        const float cx = area.getCentreX();
        const float cy = area.getCentreY();
        const float outerR = juce::jmin(w, h) * 0.5f;
        const float innerR = outerR * (1.0f - juce::jlimit(0.0f, 0.45f, mask.dentSize));
        const int dents = juce::jlimit(3, 64, mask.dentCount);
        const float twoPi = juce::MathConstants<float>::twoPi;
        const float sharpness = juce::jlimit(0.35f, 3.0f, 1.0f + mask.dentGap * 2.0f);

        const int totalSteps = dents * 12;
        for (int i = 0; i <= totalSteps; ++i)
        {
            const float angle = (static_cast<float>(i) / static_cast<float>(totalSteps)) * twoPi - juce::MathConstants<float>::halfPi;
            const float wave = 0.5f * (1.0f + std::cos(angle * static_cast<float>(dents)));
            const float scoop = std::pow(wave, sharpness);
            const float r = outerR - (outerR - innerR) * scoop;

            const float px = cx + std::cos(angle) * r;
            const float py = cy + std::sin(angle) * r;
            if (i == 0)
                path.startNewSubPath(px, py);
            else
                path.lineTo(px, py);
        }
        path.closeSubPath();
        return path;
    }*/

    inline juce::Path buildMaskPath(const ShapeMask &mask, juce::Rectangle<float> bounds)
    {
        struct CachedMaskEntry
        {
            float w = 0.0f, h = 0.0f;
            ShapeType type = ShapeType::RoundedRect;
            float sizeScale = 0.0f, cornerRadius = 0.0f;
            int dentCount = 0;
            float dentGap = 0.0f, dentSize = 0.0f;
            juce::Path path;
        };

        static std::array<CachedMaskEntry, 16> cache;
        static size_t nextSlot = 0;

        const float w = bounds.getWidth() * mask.sizeScale;
        const float h = bounds.getHeight() * mask.sizeScale;

        for (const auto &entry : cache)
        {
            if (entry.type == mask.type &&
                std::abs(entry.w - w) < 0.01f &&
                std::abs(entry.h - h) < 0.01f &&
                std::abs(entry.cornerRadius - mask.cornerRadius) < 0.01f &&
                entry.dentCount == mask.dentCount &&
                std::abs(entry.dentGap - mask.dentGap) < 0.0001f &&
                std::abs(entry.dentSize - mask.dentSize) < 0.0001f)
            {
                juce::Path p = entry.path;
                p.applyTransform(juce::AffineTransform::translation(bounds.getCentreX(), bounds.getCentreY()));
                return p;
            }
        }

        // Build centered at (0, 0) so we can translate cleanly to any knob's center
        juce::Path centeredPath;
        auto localArea = juce::Rectangle<float>(-w * 0.5f, -h * 0.5f, w, h);

        if (mask.type == ShapeType::RoundedRect)
        {
            centeredPath.addRoundedRectangle(localArea, mask.cornerRadius);
        }
        else if (mask.type == ShapeType::Circle || mask.dentCount <= 0)
        {
            centeredPath.addEllipse(localArea);
        }
        else
        {
            const float outerR = juce::jmin(w, h) * 0.5f;
            const float innerR = outerR * (1.0f - juce::jlimit(0.0f, 0.45f, mask.dentSize));
            const int dents = juce::jlimit(3, 64, mask.dentCount);
            const float twoPi = juce::MathConstants<float>::twoPi;
            const float sharpness = juce::jlimit(0.35f, 3.0f, 1.0f + mask.dentGap * 2.0f);

            const int totalSteps = dents * 12;
            for (int i = 0; i <= totalSteps; ++i)
            {
                const float angle = (static_cast<float>(i) / static_cast<float>(totalSteps)) * twoPi - juce::MathConstants<float>::halfPi;
                const float wave = 0.5f * (1.0f + std::cos(angle * static_cast<float>(dents)));
                const float scoop = std::pow(wave, sharpness);
                const float r = outerR - (outerR - innerR) * scoop;

                const float px = std::cos(angle) * r;
                const float py = std::sin(angle) * r;
                if (i == 0)
                    centeredPath.startNewSubPath(px, py);
                else
                    centeredPath.lineTo(px, py);
            }
            centeredPath.closeSubPath();
        }

        cache[nextSlot] = {w, h, mask.type, mask.sizeScale, mask.cornerRadius,
                           mask.dentCount, mask.dentGap, mask.dentSize, centeredPath};
        nextSlot = (nextSlot + 1) % cache.size();

        juce::Path result = centeredPath;
        result.applyTransform(juce::AffineTransform::translation(bounds.getCentreX(), bounds.getCentreY()));
        return result;
    }

    // ============================================================================
    // 2. Full-Strength Procedural Texture Cache (Bakes once, blits/rotates fast)
    // ============================================================================
    inline const juce::Image &getCachedTextureTile(TextureMode mode)
    {
        static juce::Image brushedTile, noiseTile, scanTile, dotTile, emptyTile;

        auto buildBrushed = []() -> juce::Image
        {
            constexpr int W = 512, H = 512;
            juce::Image img(juce::Image::ARGB, W, H, true);
            juce::Graphics g(img);
            juce::Random rng(42);

            auto drawWrappedStreak = [&](float sx, float sy, float len, juce::Colour col)
            {
                g.setColour(col);
                // Wrap horizontally across [0, W) so left and right edges tile with zero seam
                float x0 = std::fmod(sx, static_cast<float>(W));
                if (x0 < 0.0f)
                    x0 += static_cast<float>(W);

                g.fillRect(x0, sy, len, 0.5f);
                if (x0 + len > static_cast<float>(W))
                    g.fillRect(x0 - static_cast<float>(W), sy, len, 0.5f);
            };

            const int streakCount = static_cast<int>(W * H * 0.06f);
            for (int i = 0; i < streakCount; ++i)
            {
                const float len = W * (0.35f + rng.nextFloat() * 0.65f);
                const float sx = rng.nextFloat() * W;
                const float sy = rng.nextFloat() * H;
                drawWrappedStreak(sx, sy, len,
                                  (rng.nextBool() ? juce::Colours::white : juce::Colours::black)
                                      .withAlpha(0.35f * rng.nextFloat()));
            }
            for (int i = 0; i < streakCount * 2; ++i)
            {
                const float len = W * (0.08f + rng.nextFloat() * 0.22f);
                const float sx = rng.nextFloat() * W;
                const float sy = rng.nextFloat() * H;
                drawWrappedStreak(sx, sy, len,
                                  (rng.nextBool() ? juce::Colours::white : juce::Colours::black)
                                      .withAlpha(0.35f * rng.nextFloat()));
            }
            return img;
        };

        switch (mode)
        {
        case TextureMode::BrushedMetal:
        case TextureMode::BrushedMetalVertical:
            if (!brushedTile.isValid())
                brushedTile = buildBrushed();
            return brushedTile;

        case TextureMode::FineNoise:
            if (!noiseTile.isValid())
            {
                constexpr int S = 256;
                noiseTile = juce::Image(juce::Image::ARGB, S, S, true);
                juce::Graphics g(noiseTile);
                juce::Random rng(1337);
                for (int i = 0; i < static_cast<int>(S * S * 0.08f); ++i)
                {
                    g.setColour((rng.nextBool() ? juce::Colours::white : juce::Colours::black).withAlpha(0.8f));
                    g.fillRect(rng.nextFloat() * S, rng.nextFloat() * S, 1.0f, 1.0f);
                }
            }
            return noiseTile;

        case TextureMode::Scanlines:
            if (!scanTile.isValid())
            {
                scanTile = juce::Image(juce::Image::ARGB, 16, 24, true);
                juce::Graphics g(scanTile);
                g.setColour(juce::Colours::black);
                for (float y = 0.0f; y < 24.0f; y += 3.0f)
                    g.fillRect(0.0f, y, 16.0f, 1.0f);
            }
            return scanTile;

        case TextureMode::DotGrid:
            if (!dotTile.isValid())
            {
                dotTile = juce::Image(juce::Image::ARGB, 24, 24, true);
                juce::Graphics g(dotTile);
                g.setColour(juce::Colours::white);
                for (float y = 3.0f; y < 24.0f; y += 6.0f)
                    for (float x = 3.0f; x < 24.0f; x += 6.0f)
                        g.fillRect(x, y, 1.0f, 1.0f);
            }
            return dotTile;

        case TextureMode::None:
        default:
            return emptyTile;
        }
    }

    inline void drawProceduralTexture(juce::Graphics &g, juce::Rectangle<float> area,
                                      TextureMode mode, float amount, float angleRad = 0.0f)
    {
        if (mode == TextureMode::None || amount <= 0.001f)
            return;

        const auto &tile = getCachedTextureTile(mode);
        if (!tile.isValid())
            return;

        // 0.0 -> 1.0 slider range mapped cleanly to subtle 0% -> 35% opacity
        const float alpha = juce::jlimit(0.0f, 1.0f, amount) * 0.35f;
        const float totalAngle = angleRad + (mode == TextureMode::BrushedMetalVertical ? juce::MathConstants<float>::halfPi : 0.0f);

        auto transform = juce::AffineTransform::translation(area.getX(), area.getY());
        if (std::abs(totalAngle) > 1e-4f)
            transform = transform.rotated(totalAngle, area.getCentreX(), area.getCentreY());

        g.setFillType(juce::FillType(tile, transform));
        g.setOpacity(alpha);
        g.fillRect(area);
        g.setOpacity(1.0f);
    }

    // ============================================================================
    // 3. Fast 3-Pass Soft Vector Shadow (Mirror -> Offset -> Rotate -> Stretch)
    // ============================================================================
    inline void drawVectorDropShadow(juce::Graphics &g, const LayerStyle &style,
                                     juce::Rectangle<float> shapeBounds, float angleRad)
    {
        if (style.dropShadow.getAlpha() == 0)
            return;

        juce::Path baseShadow = buildMaskPath(style.mask, shapeBounds);

        const float scx = shapeBounds.getCentreX() + style.dropShadowOffsetX;
        const float scy = shapeBounds.getCentreY() + style.dropShadowOffsetY;
        baseShadow.applyTransform(juce::AffineTransform::translation(style.dropShadowOffsetX,
                                                                     style.dropShadowOffsetY));

        if (style.rotatesWithValue)
            baseShadow.applyTransform(juce::AffineTransform::rotation(angleRad, scx, scy));

        baseShadow.applyTransform(juce::AffineTransform::scale(style.shadowStretchX,
                                                               style.shadowStretchY,
                                                               scx, scy));

        if (style.dropShadowBlur <= 0.1f)
        {
            g.setColour(style.dropShadow);
            g.fillPath(baseShadow);
            return;
        }

        const float w = juce::jmax(1.0f, shapeBounds.getWidth());
        const float h = juce::jmax(1.0f, shapeBounds.getHeight());
        const float blur = style.dropShadowBlur;

        const float scales[3] = {
            1.0f,
            1.0f + (blur * 0.55f) / juce::jmin(w, h),
            1.0f + (blur * 1.15f) / juce::jmin(w, h)};
        const float weights[3] = {0.48f, 0.32f, 0.16f};

        for (int i = 0; i < 3; ++i)
        {
            juce::Path pass = baseShadow;
            if (i > 0)
                pass.applyTransform(juce::AffineTransform::scale(scales[i], scales[i], scx, scy));

            g.setColour(style.dropShadow.withMultipliedAlpha(weights[i]));
            g.fillPath(pass);
        }
    }

    // ============================================================================
    // 4. Base Gradients, Spotlights, Vignette & Bevels
    // ============================================================================
    inline void fillBaseGradient(juce::Graphics &g, const LayerStyle &style,
                                 const juce::Path &maskPath, juce::Rectangle<float> shapeBounds)
    {
        switch (style.gradient)
        {
        case GradientMode::Solid:
        {
            g.setColour(style.colorTop);
            g.fillPath(maskPath);
            break;
        }
        case GradientMode::LinearVertical:
        {
            g.setGradientFill(juce::ColourGradient(style.colorTop, 0.0f, shapeBounds.getY(),
                                                   style.colorBottom, 0.0f, shapeBounds.getBottom(), false));
            g.fillPath(maskPath);
            break;
        }
        case GradientMode::LinearDiagonal:
        {
            g.setGradientFill(juce::ColourGradient(style.colorTop, shapeBounds.getTopLeft(),
                                                   style.colorBottom, shapeBounds.getBottomRight(), false));
            g.fillPath(maskPath);
            break;
        }
        case GradientMode::Radial:
        {
            const auto c = shapeBounds.getCentre();
            const float r = juce::jmax(shapeBounds.getWidth(), shapeBounds.getHeight()) * 0.55f;
            g.setGradientFill(juce::ColourGradient(style.colorTop, c.x, c.y,
                                                   style.colorBottom, c.x + r, c.y, true));
            g.fillPath(maskPath);
            break;
        }
        case GradientMode::ConicChrome:
        {
            g.setColour(style.colorBottom);
            g.fillPath(maskPath);

            const auto c = shapeBounds.getCentre();
            const float r = juce::jmax(shapeBounds.getWidth(), shapeBounds.getHeight()) * 0.6f;
            juce::ColourGradient sheen(style.colorTop, c.x - r * 0.6f, c.y - r * 0.6f,
                                       style.colorBottom.withAlpha(0.0f), c.x + r * 0.4f, c.y + r * 0.4f, true);
            g.setGradientFill(sheen);
            g.fillPath(maskPath);
            break;
        }
        case GradientMode::GlassHorizon:
        {
            g.setColour(style.colorBottom);
            g.fillPath(maskPath);

            const float h = shapeBounds.getHeight();
            juce::Path glassCap;

            if (style.glassCurve <= 0.001f)
            {
                glassCap.addRoundedRectangle(shapeBounds.withHeight(h * 0.5f), style.mask.cornerRadius);
            }
            else
            {
                const float bulge = juce::jlimit(0.0f, 1.0f, style.glassCurve) * (h * 0.22f);
                glassCap.startNewSubPath(shapeBounds.getX(), shapeBounds.getY());
                glassCap.lineTo(shapeBounds.getRight(), shapeBounds.getY());
                glassCap.lineTo(shapeBounds.getRight(), shapeBounds.getCentreY() - bulge * 0.5f);
                glassCap.quadraticTo(shapeBounds.getCentreX(), shapeBounds.getCentreY() + bulge,
                                     shapeBounds.getX(), shapeBounds.getCentreY() - bulge * 0.5f);
                glassCap.closeSubPath();
            }

            g.saveState();
            g.reduceClipRegion(glassCap);
            g.setGradientFill(juce::ColourGradient(style.colorTop, 0.0f, shapeBounds.getY(),
                                                   style.bevelTop, 0.0f, shapeBounds.getCentreY(), false));
            g.fillPath(maskPath);
            g.restoreState();
            break;
        }
        case GradientMode::DropShadow:
        default:
            break;
        }
    }

    inline void drawSpotlights(juce::Graphics &g, const LayerStyle &style,
                               const juce::Path &maskPath, juce::Rectangle<float> shapeBounds)
    {
        for (const auto *spot : {&style.light1, &style.light2})
        {
            if (!spot->enabled || spot->intensity <= 0.001f)
                continue;

            const float sx = shapeBounds.getX() + spot->normX * shapeBounds.getWidth();
            const float sy = shapeBounds.getY() + spot->normY * shapeBounds.getHeight();
            const float sr = juce::jmax(shapeBounds.getWidth(), shapeBounds.getHeight()) * spot->radius;

            juce::ColourGradient lightGrad(spot->color.withAlpha(juce::jlimit(0.0f, 1.0f, spot->intensity)),
                                           sx, sy,
                                           spot->color.withAlpha(0.0f),
                                           sx + sr, sy, true);
            g.setGradientFill(lightGrad);
            g.fillPath(maskPath);
        }
    }

    inline void drawVignetteAndBevels(juce::Graphics &g, const LayerStyle &style,
                                      const juce::Path &maskPath, juce::Rectangle<float> shapeBounds)
    {
        if (style.vignetteAmount > 0.001f)
        {
            const float rx = shapeBounds.getWidth() * 0.52f;
            const float ry = shapeBounds.getHeight() * 0.52f;
            const auto edgeCol = juce::Colours::black.withAlpha(juce::jlimit(0.0f, 0.85f, style.vignetteAmount));

            juce::ColourGradient vig(juce::Colours::transparentBlack, 0.0f, 0.0f,
                                     edgeCol, 1.0f, 0.0f, true);

            juce::FillType fill(vig);
            fill.transform = juce::AffineTransform::scale(rx, ry)
                                 .translated(shapeBounds.getCentreX(), shapeBounds.getCentreY());

            g.setFillType(fill);
            g.fillPath(maskPath);
        }

        if (style.inlayWidth > 0.0f && style.inlayColor.getAlpha() > 0)
        {
            if (style.inlayBlur <= 0.1f)
            {
                g.setColour(style.inlayColor);
                g.strokePath(maskPath, juce::PathStrokeType(style.inlayWidth));
            }
            else
            {
                const float widths[3] = {style.inlayWidth,
                                         style.inlayWidth + style.inlayBlur * 0.6f,
                                         style.inlayWidth + style.inlayBlur * 1.2f};
                const float weights[3] = {0.48f, 0.32f, 0.16f};

                for (int i = 0; i < 3; ++i)
                {
                    g.setColour(style.inlayColor.withMultipliedAlpha(weights[i]));
                    g.strokePath(maskPath, juce::PathStrokeType(widths[i]));
                }
            }
        }

        if (style.bevelTop.getAlpha() > 0 || style.bevelBottom.getAlpha() > 0)
        {
            g.setGradientFill(juce::ColourGradient(style.bevelTop, 0.0f, shapeBounds.getY(),
                                                   style.bevelBottom, 0.0f, shapeBounds.getBottom(), false));
            g.strokePath(maskPath, juce::PathStrokeType(2.0f));
        }
    }

    // ============================================================================
    // 5. Master Vector Layer Renderer (Live & Cached)
    // ============================================================================
    inline void renderLayerToGraphics(juce::Graphics &g, const LayerStyle &style,
                                      juce::Rectangle<float> fullBounds, float angleRad = 0.0f)
    {
        if (!style.enabled)
            return;

        const float pad = (style.gradient == GradientMode::DropShadow)
                              ? (style.dropShadowBlur + std::abs(style.dropShadowOffsetY) + 4.0f)
                              : (style.dropShadowBlur * 0.6f + 2.0f);

        const auto shapeBounds = fullBounds.reduced(pad);
        if (shapeBounds.isEmpty())
            return;

        if (style.gradient == GradientMode::DropShadow)
        {
            drawVectorDropShadow(g, style, shapeBounds, angleRad);
            return;
        }

        if (style.dropShadowBlur > 0.0f && style.dropShadow.getAlpha() > 0)
            drawVectorDropShadow(g, style, shapeBounds, angleRad);

        juce::Path maskPath = buildMaskPath(style.mask, shapeBounds);
        const float texAngle = style.rotatesWithValue ? angleRad : 0.0f;

        if (style.rotatesWithValue && std::abs(angleRad) > 1e-4f)
        {
            maskPath.applyTransform(juce::AffineTransform::rotation(angleRad,
                                                                    shapeBounds.getCentreX(),
                                                                    shapeBounds.getCentreY()));
        }

        g.saveState();
        g.reduceClipRegion(maskPath);

        fillBaseGradient(g, style, maskPath, shapeBounds);
        drawProceduralTexture(g, shapeBounds, style.texture, style.textureAmount, texAngle);
        drawSpotlights(g, style, maskPath, shapeBounds);
        drawVignetteAndBevels(g, style, maskPath, shapeBounds);

        g.restoreState();

        if (style.borderWidth > 0.0f && style.borderColor.getAlpha() > 0)
        {
            g.setColour(style.borderColor);
            g.strokePath(maskPath, juce::PathStrokeType(style.borderWidth));
        }
    }

} // namespace dcs::ui
