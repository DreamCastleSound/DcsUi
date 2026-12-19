#pragma once
#include <memory>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

namespace dcs::ui {

// ============================================================================
// Panel size state for flexible rack/inspector panels (minimized, compact, expanded)
// ============================================================================    
enum class CardSize { Minimized = 0, Compact = 1, Expanded = 2 };


// ============================================================================
// 1. 2D Grid Placer (supports stretching panels & fixed-size controls)
// ============================================================================
inline void placeOnGrid(juce::Component& widget,
                        juce::Rectangle<int> area,
                        float cols, float rows,
                        float col, float row,
                        float colSpan = 1.0f, float rowSpan = 1.0f,
                        juce::Point<int> fixedSize = { 0, 0 },
                        float uiScale = 1.0f)
{
    if (cols <= 0.0f || rows <= 0.0f)
        return;

    const float cellW = static_cast<float>(area.getWidth())  / cols;
    const float cellH = static_cast<float>(area.getHeight()) / rows;

    juce::Rectangle<int> box(juce::roundToInt(area.getX() + col * cellW),
                             juce::roundToInt(area.getY() + row * cellH),
                             juce::roundToInt(colSpan * cellW),
                             juce::roundToInt(rowSpan * cellH));

    box.reduce(juce::roundToInt(6 * uiScale), juce::roundToInt(6 * uiScale));

    if (fixedSize.x > 0 && fixedSize.y > 0)
    {
        const int w = juce::roundToInt(fixedSize.x * uiScale);
        const int h = juce::roundToInt(fixedSize.y * uiScale);
        box = box.withSizeKeepingCentre(w, h);
    }

    widget.setBounds(box);
}

// Int overload for placeOnGrid.
inline void placeOnGrid(juce::Component& widget,
                        juce::Rectangle<int> area,
                        int cols, int rows,
                        int col, int row,
                        int colSpan = 1, int rowSpan = 1,
                        juce::Point<int> fixedSize = { 0, 0 }, // {0,0} = stretch to fill slot
                        float uiScale = 1.0f)
{
    if (cols <= 0 || rows <= 0)
        return;

    const int cellW = area.getWidth()  / cols;
    const int cellH = area.getHeight() / rows;

    juce::Rectangle<int> box(area.getX() + col * cellW,
                             area.getY() + row * cellH,
                             colSpan * cellW,
                             rowSpan * cellH);

    box.reduce(juce::roundToInt(6 * uiScale), juce::roundToInt(6 * uiScale));

    if (fixedSize.x > 0 && fixedSize.y > 0)
    {
        const int w = juce::roundToInt(fixedSize.x * uiScale);
        const int h = juce::roundToInt(fixedSize.y * uiScale);
        box = box.withSizeKeepingCentre(w, h);
    }

    widget.setBounds(box);
}

// ============================================================================
// 2. One-Line Widget + Parameter Attachment Builders
// ============================================================================

inline void addKnob(juce::Component& parent,
                    juce::Slider& knob,
                    juce::Label& label,
                    const juce::String& name,
                    juce::RangedAudioParameter& param,
                    std::unique_ptr<juce::SliderParameterAttachment>& attachment)
{
    knob.setSliderStyle(juce::Slider::RotaryVerticalDrag);
    knob.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 18);
    parent.addAndMakeVisible(knob);

    label.setText(name, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    parent.addAndMakeVisible(label);

    attachment = std::make_unique<juce::SliderParameterAttachment>(param, knob);
}

inline void addSlider(juce::Component& parent,
                      juce::Slider& slider,
                      juce::Label& label,
                      const juce::String& name,
                      juce::RangedAudioParameter& param,
                      std::unique_ptr<juce::SliderParameterAttachment>& attachment,
                      bool vertical = true)
{
    slider.setSliderStyle(vertical ? juce::Slider::LinearVertical : juce::Slider::LinearHorizontal);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 18);
    parent.addAndMakeVisible(slider);

    label.setText(name, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    parent.addAndMakeVisible(label);

    attachment = std::make_unique<juce::SliderParameterAttachment>(param, slider);
}

inline void addButton(juce::Component& parent,
                      juce::Button& button,
                      const juce::String& text,
                      juce::RangedAudioParameter& param,
                      std::unique_ptr<juce::ButtonParameterAttachment>& attachment)
{
    button.setButtonText(text);
    button.setClickingTogglesState(true);
    parent.addAndMakeVisible(button);

    attachment = std::make_unique<juce::ButtonParameterAttachment>(param, button);
}

inline void addComboBox(juce::Component& parent,
                        juce::ComboBox& box,
                        juce::Label& label,
                        const juce::String& name,
                        juce::RangedAudioParameter& param,
                        std::unique_ptr<juce::ComboBoxParameterAttachment>& attachment)
{
    // Populate items directly from the parameter's choice list
    box.clear(juce::dontSendNotification);
    const auto choices = param.getAllValueStrings();
    for (int i = 0; i < choices.size(); ++i)
        box.addItem(choices[i], i + 1); // JUCE ComboBox IDs start at 1

    parent.addAndMakeVisible(box);

    label.setText(name, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    parent.addAndMakeVisible(label);

    attachment = std::make_unique<juce::ComboBoxParameterAttachment>(param, box);
}

inline void addLabel(juce::Component& parent,
                     juce::Label& label,
                     const juce::String& text,
                     juce::Justification align = juce::Justification::centredLeft)
{
    label.setText(text, juce::dontSendNotification);
    label.setJustificationType(align);
    parent.addAndMakeVisible(label);
}

} // namespace dcs::ui
