#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "LayerRenderer.h"
#include "Style.h"

namespace dcs::ui {

struct ButtonStyle {
    LayerStyle offBody;
    LayerStyle onBody;
    bool interactive         = true;
    juce::Colour textOff     { 0xffcbd5e1 };
    juce::Colour textOn      { 0xffffffff };
    float fontSize           = 13.0f;
};

inline ButtonStyle makeAmberPushButtonStyle()
{
    ButtonStyle bs;

    bs.offBody.mask.type         = ShapeType::RoundedRect;
    bs.offBody.mask.cornerRadius = 5.0f;
    bs.offBody.borderWidth       = 1.0f;
    bs.offBody.borderColor       = juce::Colour(0xff38404d);
    bs.offBody.dropShadow        = juce::Colours::black.withAlpha(0.40f);
    bs.offBody.dropShadowBlur    = 5.0f;
    bs.offBody.dropShadowOffsetY = 2.0f;
    bs.offBody.gradient          = GradientMode::LinearVertical;
    bs.offBody.colorTop          = juce::Colour(0xff323842);
    bs.offBody.colorBottom       = juce::Colour(0xff1e2229);
    bs.offBody.bevelTop          = juce::Colours::white.withAlpha(0.14f);
    bs.offBody.bevelBottom       = juce::Colours::black.withAlpha(0.45f);
    bs.offBody.texture           = TextureMode::BrushedMetal;
    bs.offBody.textureAmount     = 0.05f;

    bs.onBody                    = bs.offBody;
    bs.onBody.borderColor        = juce::Colour(0xffffb84d);
    bs.onBody.gradient           = GradientMode::Radial;
    bs.onBody.colorTop           = juce::Colour(0xffffb84d);
    bs.onBody.colorBottom        = juce::Colour(0xffb86b00);
    bs.onBody.light1             = { true, 0.50f, 0.35f, 0.85f, 0.40f, juce::Colour(0xffffe099) };
    bs.onBody.vignetteAmount     = 0.18f;

    bs.textOff                   = juce::Colour(0xffcbd5e1);
    bs.textOn                    = juce::Colour(0xff14161a);
    return bs;
}

class DcsButton : public juce::ToggleButton {
public:
    ButtonStyle style;

    explicit DcsButton(const juce::String& buttonText = {},
                       const ButtonStyle& initialStyle = makeAmberPushButtonStyle())
        : juce::ToggleButton(buttonText), style(initialStyle)
    {
        setInterceptsMouseClicks(style.interactive, false);
    }

    void paintButton(juce::Graphics& g, bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override
    {
        const bool active = getToggleState();
        const auto& activeLayer = active ? style.onBody : style.offBody;

        auto bounds = getLocalBounds().toFloat();
        if (style.interactive && shouldDrawButtonAsDown)
            bounds = bounds.translated(0.0f, 1.5f);

        renderLayerToGraphics(g, activeLayer, bounds, 0.0f);

        if (style.interactive && shouldDrawButtonAsHighlighted && !shouldDrawButtonAsDown)
        {
            g.setColour(juce::Colours::white.withAlpha(0.07f));
            g.fillRoundedRectangle(bounds.reduced(3.0f), activeLayer.mask.cornerRadius);
        }

        const auto labelText = getButtonText();
        if (labelText.isNotEmpty())
        {
            g.setColour(active ? style.textOn : style.textOff);
            g.setFont(juce::FontOptions(style.fontSize, active ? juce::Font::bold : juce::Font::plain));
            g.drawFittedText(labelText, bounds.toNearestInt().reduced(6, 2), juce::Justification::centred, 1);
        }
    }
};

} // namespace dcs::ui