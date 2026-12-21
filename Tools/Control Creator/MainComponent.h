#pragma once
#include <JuceHeader.h>
#include "../DcsUi/DcsUi.h"

using namespace dcs::ui;

// ============================================================================
// Reusable Schema-Driven Inspector Card for Any LayerStyle
// ============================================================================
class LayerInspectorCard : public DcsGridPanel
{
public:
    LayerInspectorCard(const juce::String& title, LayerStyle& targetLayer,
                       std::function<void()> onChangedCallback,
                       std::function<void()> onToggleHeader)
        : DcsGridPanel(makeChassisPanelStyle()),
          layer(targetLayer),
          onChanged(std::move(onChangedCallback))
    {
        headerBtn.setButtonText(title);
        headerBtn.onClick = std::move(onToggleHeader);

        // Minimized state shows only the header bar (1 row)
        setGrid(CardSize::Minimized, 1.0f, 1.0f);
        place(CardSize::Minimized, headerBtn, 0.0f, 0.0f, 1.0f, 1.0f);

        // Expanded state lays out the full layer property grid (2 columns x 14 rows)
        constexpr float cols = 2.0f;
        constexpr float rows = 14.0f;
        setGrid(CardSize::Expanded, cols, rows);

        place(headerBtn, 0.0f, 0.0f, 2.0f, 1.0f);

        enabledBtn.setButtonText("Enabled");
        enabledBtn.setToggleState(layer.enabled, juce::dontSendNotification);
        enabledBtn.onClick = [this] { layer.enabled = enabledBtn.getToggleState(); notify(); };
        place(enabledBtn, 0.0f, 1.0f);

        rotatesBtn.setButtonText("Rotates");
        rotatesBtn.setToggleState(layer.rotatesWithValue, juce::dontSendNotification);
        rotatesBtn.onClick = [this] { layer.rotatesWithValue = rotatesBtn.getToggleState(); notify(); };
        place(rotatesBtn, 1.0f, 1.0f);

        addCombo(2.0f, "Shape", shapeBox, { "RoundedRect", "Circle", "GearDented" }, (int)layer.mask.type + 1,
                 [this](int id) { layer.mask.type = static_cast<ShapeType>(id - 1); });

        addSlider(3.0f, "Scale", scaleSld, 0.1, 1.0, 0.01, layer.mask.sizeScale,
                  [this](float v) { layer.mask.sizeScale = v; });

        addSlider(4.0f, "Dent Count", dentCountSld, 0, 48, 1, (float)layer.mask.dentCount,
                  [this](float v) { layer.mask.dentCount = (int)v; });

        addSlider(5.0f, "Dent Sharpness", dentGapSld, 0.0, 1.0, 0.01, layer.mask.dentGap,
                  [this](float v) { layer.mask.dentGap = v; });

        addSlider(6.0f, "Dent Depth", dentSizeSld, 0.0, 0.4, 0.005, layer.mask.dentSize,
                  [this](float v) { layer.mask.dentSize = v; });

        addCombo(7.0f, "Gradient", gradBox,
                 { "Solid", "LinearVertical", "LinearDiagonal", "Radial", "ConicChrome", "GlassHorizon", "DropShadow" },
                 (int)layer.gradient + 1,
                 [this](int id) { layer.gradient = static_cast<GradientMode>(id - 1); });

        addColorPair(8.0f, "Top / Bottom", topSwatch, layer.colorTop, [this](juce::Colour c) { layer.colorTop = c; },
                     bottomSwatch, layer.colorBottom, [this](juce::Colour c) { layer.colorBottom = c; });

        addColorPair(9.0f, "Bevel T / B", bevelTopSwatch, layer.bevelTop, [this](juce::Colour c) { layer.bevelTop = c; },
                     bevelBotSwatch, layer.bevelBottom, [this](juce::Colour c) { layer.bevelBottom = c; });

        addSlider(10.0f, "Border Width", borderSld, 0.0, 6.0, 0.1, layer.borderWidth,
                  [this](float v) { layer.borderWidth = v; });

        addSlider(11.0f, "Shadow Blur", blurSld, 0.0, 24.0, 0.25, layer.dropShadowBlur,
                  [this](float v) { layer.dropShadowBlur = v; });

        addCombo(12.0f, "Texture", texBox,
                 { "None", "FineNoise", "BrushedMetal", "BrushedMetalVertical", "Scanlines", "DotGrid" },
                 (int)layer.texture + 1,
                 [this](int id) { layer.texture = static_cast<TextureMode>(id - 1); });

        addSlider(13.0f, "Texture Amt", texAmtSld, 0.0, 1.0, 0.01, layer.textureAmount,
                  [this](float v) { layer.textureAmount = v; });
    }

private:
    struct Swatch : public juce::Component, private juce::ChangeListener
    {
        juce::Colour colour { juce::Colours::white };
        std::function<void(juce::Colour)> onPick;

        void paint(juce::Graphics& g) override
        {
            auto b = getLocalBounds().toFloat().reduced(1.0f);
            g.setColour(colour);
            g.fillRoundedRectangle(b, 4.0f);
            g.setColour(juce::Colours::white.withAlpha(0.35f));
            g.drawRoundedRectangle(b, 4.0f, 1.0f);
        }

        void mouseUp(const juce::MouseEvent&) override
        {
            auto picker = std::make_unique<juce::ColourSelector>(
                juce::ColourSelector::showAlphaChannel | juce::ColourSelector::editableColour |
                juce::ColourSelector::showColourspace);
            picker->setCurrentColour(colour);
            picker->addChangeListener(this);
            picker->setSize(260, 280);
            juce::CallOutBox::launchAsynchronously(std::move(picker), getScreenBounds(), nullptr);
        }

        void changeListenerCallback(juce::ChangeBroadcaster* src) override
        {
            if (auto* cs = dynamic_cast<juce::ColourSelector*>(src))
            {
                colour = cs->getCurrentColour();
                repaint();
                if (onPick) onPick(colour);
            }
        }
    };

    LayerStyle& layer;
    std::function<void()> onChanged;

    juce::TextButton headerBtn;
    juce::ToggleButton enabledBtn, rotatesBtn;
    juce::ComboBox shapeBox, gradBox, texBox;
    juce::Slider scaleSld, dentCountSld, dentGapSld, dentSizeSld, borderSld, blurSld, texAmtSld;
    Swatch topSwatch, bottomSwatch, bevelTopSwatch, bevelBotSwatch;
    std::vector<std::unique_ptr<juce::Label>> labels;

    void notify() { if (onChanged) onChanged(); }

    void addLbl(float row, const juce::String& text)
    {
        auto l = std::make_unique<juce::Label>("", text);
        l->setFont(juce::FontOptions(12.5f));
        place(*l, 0.0f, row);
        labels.push_back(std::move(l));
    }

    void addSlider(float row, const juce::String& name, juce::Slider& s,
                   double minV, double maxV, double step, float initVal, std::function<void(float)> fn)
    {
        addLbl(row, name);
        s.setRange(minV, maxV, step);
        s.setValue(initVal, juce::dontSendNotification);
        s.setTextBoxStyle(juce::Slider::TextBoxRight, false, 52, 20);
        s.onValueChange = [this, &s, fn] { fn((float)s.getValue()); notify(); };
        place(s, 1.0f, row);
    }

    void addCombo(float row, const juce::String& name, juce::ComboBox& box,
                  const juce::StringArray& items, int initId, std::function<void(int)> fn)
    {
        addLbl(row, name);
        box.addItemList(items, 1);
        box.setSelectedId(initId, juce::dontSendNotification);
        box.onChange = [this, &box, fn] { fn(box.getSelectedId()); notify(); };
        place(box, 1.0f, row);
    }

    void addColorPair(float row, const juce::String& name,
                      Swatch& s1, juce::Colour c1, std::function<void(juce::Colour)> fn1,
                      Swatch& s2, juce::Colour c2, std::function<void(juce::Colour)> fn2)
    {
        addLbl(row, name);
        s1.colour = c1; s1.onPick = [this, fn1](juce::Colour c) { fn1(c); notify(); };
        s2.colour = c2; s2.onPick = [this, fn2](juce::Colour c) { fn2(c); notify(); };
        place(s1, 1.0f, row, 0.5f, 1.0f);
        place(s2, 1.5f, row, 0.5f, 1.0f);
    }
};

// ============================================================================
// Main Control Creator Window (Built Entirely With DcsGridPanel & DcsAccordion)
// ============================================================================
class MainComponent : public juce::Component
{
public:
    MainComponent()
        : rootGrid(makeRecessedWellStyle()),
          previewWell(makeRecessedWellStyle()),
          previewKnob(workingStyle),
          inspectorAccordion(AccordionOrientation::Vertical)
    {
        rootGrid.setGrid(12.0f, 1.0f);
        rootGrid.place(previewWell, 0.0f, 0.0f, 5.0f, 1.0f);
        rootGrid.place(inspectorAccordion, 5.0f, 0.0f, 7.0f, 1.0f);
        addAndMakeVisible(rootGrid);

        // Preview stage inside left well
        previewWell.setGrid(1.0f, 8.0f);
        previewKnob.setRange(0.0, 1.0, 0.001);
        previewKnob.setValue(0.65, juce::dontSendNotification);
        previewWell.place(previewKnob, 0.0f, 0.5f, 1.0f, 6.0f, { 150, 150 });

        glowSlider.setRange(0.0, 18.0, 0.25);
        glowSlider.setValue(workingStyle.fillGlowRadius, juce::dontSendNotification);
        glowSlider.setTextValueSuffix(" px glow");
        glowSlider.onValueChange = [this]
        {
            workingStyle.fillGlowRadius = (float)glowSlider.getValue();
            previewKnob.setStyle(workingStyle);
        };
        previewWell.place(glowSlider, 0.0f, 7.0f, 1.0f, 1.0f);

        // Automatically generate one collapsible LayerInspectorCard per layer
        struct LayerEntry { const char* name; LayerStyle* ptr; CardSize startState; };
        const LayerEntry entries[] = {
            { "1. Shadow Layer", &workingStyle.shadowLayer, CardSize::Minimized },
            { "2. Skirt",        &workingStyle.skirt,       CardSize::Minimized },
            { "3. Crown",        &workingStyle.crown,       CardSize::Expanded  },
            { "4. Cap",          &workingStyle.cap,         CardSize::Minimized }
        };

        for (int i = 0; i < 4; ++i)
        {
            auto card = std::make_unique<LayerInspectorCard>(
                entries[i].name,
                *entries[i].ptr,
                [this] { previewKnob.setStyle(workingStyle); },
                [this, i] { inspectorAccordion.toggleCard(i); });

            inspectorAccordion.addCard(*card, 38.0f, 180.0f, 460.0f, entries[i].startState);
            layerCards.push_back(std::move(card));
        }

        setSize(1040, 700);
    }

    void resized() override
    {
        rootGrid.setBounds(getLocalBounds().reduced(8));
    }

private:
    DcsGridPanel rootGrid;
    DcsGridPanel previewWell;
    KnobStyle workingStyle = makeDefaultGearKnobStyle();
    DcsKnob previewKnob;
    juce::Slider glowSlider;

    DcsAccordion inspectorAccordion;
    std::vector<std::unique_ptr<LayerInspectorCard>> layerCards;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
