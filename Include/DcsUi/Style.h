#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace dcs::ui {

enum class ShapeType    { RoundedRect, Circle, GearDented };
enum class GradientMode { Solid, LinearVertical, LinearDiagonal, Radial, ConicChrome, GlassHorizon, DropShadow };
enum class TextureMode  { None, FineNoise, BrushedMetal, BrushedMetalVertical, Scanlines, DotGrid };

struct ShapeMask {
    ShapeType type     = ShapeType::RoundedRect;
    float sizeScale    = 1.0f;
    float cornerRadius = 6.0f;
    int dentCount      = 0;
    float dentGap      = 0.0f;
    float dentSize     = 0.08f;
};

struct LightSpot {
    bool enabled      = false;
    float normX       = 0.25f;
    float normY       = 0.15f;
    float radius      = 0.65f;
    float intensity   = 0.25f;
    juce::Colour color { 0xffffffff };
};

struct LayerStyle {
    bool enabled             = true;
    bool rotatesWithValue    = false;
    ShapeMask mask;

    // Border & Shadows
    float borderWidth        = 1.0f;
    juce::Colour borderColor { 0xff2e3440 };
    juce::Colour dropShadow  { 0x4d000000 }; // ~30% black default
    float dropShadowBlur     = 3.0f;
    float dropShadowOffsetX  = 0.0f;
    float dropShadowOffsetY  = 3.0f;
    float shadowStretchX     = 1.0f;         // Applied AFTER rotation around offset center
    float shadowStretchY     = 1.0f;
    float inlayWidth   = 0.0f;
    float inlayBlur    = 0.0f;
    juce::Colour inlayColor  { 0x59000000 }; // Transparent by default

    // Fill, Gradients & Bevels
    GradientMode gradient    = GradientMode::LinearVertical;
    float glassCurve         = 0.0f;
    juce::Colour colorTop    { 0xff3f484d };
    juce::Colour colorBottom { 0xff23282c };
    juce::Colour bevelTop    { 0x28ffffff };
    juce::Colour bevelBottom { 0x55000000 };

    // Texture & Vignette
    TextureMode texture      = TextureMode::None;
    float textureAmount      = 0.06f;
    float vignetteAmount     = 0.0f;

    // Spotlights
    LightSpot light1 { true,  0.25f, 0.15f, 0.70f, 0.15f, juce::Colour(0xffffffff) };
    LightSpot light2 { false, 0.80f, 0.85f, 0.55f, 0.20f, juce::Colour(0xffffa830) };
};

} // namespace dcs::ui
