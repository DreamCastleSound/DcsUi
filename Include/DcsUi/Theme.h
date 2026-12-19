#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
/*A Juce Look and Feel class override for Dream Castle Sound plugins. Changes things like combobox styling and fonts. Replace with your own theme if you like! */
namespace dcs::ui {

struct Theme {
    juce::Colour background        { 0xff181b20 }; // Main window backdrop
    juce::Colour surface           { 0xff232830 }; // Dropdowns, input boxes, recessed wells
    juce::Colour surfaceHover      { 0xff2e3540 }; // Highlighted menu item
    juce::Colour border            { 0xff38404d }; // Crisp 1px outlines
    juce::Colour accent            { 0xffffa830 }; // Dream Castle signature amber/gold
    juce::Colour textPrimary       { 0xffe2e8f0 }; // Crisp off-white labels
    juce::Colour textMuted         { 0xff94a3b8 }; // Secondary readouts

    // VS Code / FabFilter style tooltip colors
    juce::Colour tooltipBackground { 0xff1e2229 };
    juce::Colour tooltipBorder     { 0xff3b4252 };
    juce::Colour tooltipText       { 0xffe2e8f0 };

    float fontSize                 = 13.0f;
    float tooltipFontSize          = 12.0f;
};

class DcsLookAndFeel : public juce::LookAndFeel_V4 {
public:
    explicit DcsLookAndFeel(const Theme& initialTheme = {})
    {
        applyTheme(initialTheme);
    }

    void applyTheme(const Theme& t)
    {
        theme = t;

        setColour(juce::ResizableWindow::backgroundColourId, theme.background);
        setColour(juce::Label::textColourId, theme.textPrimary);

        setColour(juce::TextEditor::backgroundColourId, theme.surface);
        setColour(juce::TextEditor::textColourId, theme.textPrimary);
        setColour(juce::TextEditor::outlineColourId, theme.border);
        setColour(juce::TextEditor::focusedOutlineColourId, theme.accent);

        setColour(juce::ComboBox::backgroundColourId, theme.surface);
        setColour(juce::ComboBox::textColourId, theme.textPrimary);
        setColour(juce::ComboBox::outlineColourId, theme.border);
        setColour(juce::ComboBox::arrowColourId, theme.accent);

        setColour(juce::PopupMenu::backgroundColourId, juce::Colours::transparentBlack);
        setColour(juce::PopupMenu::textColourId, theme.textPrimary);
        setColour(juce::PopupMenu::highlightedBackgroundColourId, theme.surfaceHover);
        setColour(juce::PopupMenu::highlightedTextColourId, theme.accent);

        setColour(juce::TooltipWindow::backgroundColourId, theme.tooltipBackground);
        setColour(juce::TooltipWindow::textColourId, theme.tooltipText);
        setColour(juce::TooltipWindow::outlineColourId, theme.tooltipBorder);
    }

    const Theme& getTheme() const noexcept { return theme; }

    juce::Font getLabelFont(juce::Label&) override       { return juce::FontOptions(theme.fontSize); }
    juce::Font getComboBoxFont(juce::ComboBox&) override { return juce::FontOptions(theme.fontSize); }
    juce::Font getPopupMenuFont() override               { return juce::FontOptions(theme.fontSize); }

    // 1. ComboBox + Chevron
    void drawComboBox(juce::Graphics& g, int width, int height, bool /*isButtonDown*/,
                      int buttonX, int buttonY, int buttonW, int buttonH,
                      juce::ComboBox& box) override
    {
        auto bounds = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height)).reduced(0.5f);

        g.setColour(box.findColour(juce::ComboBox::backgroundColourId));
        g.fillRoundedRectangle(bounds, 5.0f);

        g.setColour(box.hasKeyboardFocus(true) ? theme.accent : box.findColour(juce::ComboBox::outlineColourId));
        g.drawRoundedRectangle(bounds, 5.0f, 1.0f);

        auto arrowZone = juce::Rectangle<float>(static_cast<float>(buttonX), static_cast<float>(buttonY),
                                                static_cast<float>(buttonW), static_cast<float>(buttonH));
        auto c = arrowZone.getCentre();

        juce::Path chevron;
        chevron.startNewSubPath(c.x - 4.0f, c.y - 2.0f);
        chevron.lineTo(c.x, c.y + 2.5f);
        chevron.lineTo(c.x + 4.0f, c.y - 2.0f);

        g.setColour(box.findColour(juce::ComboBox::arrowColourId).withMultipliedAlpha(box.isEnabled() ? 1.0f : 0.4f));
        g.strokePath(chevron, juce::PathStrokeType(1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // 2. VS Code / FabFilter Style Rounded Tooltip with Drop Shadow
    juce::Rectangle<int> getTooltipBounds(const juce::String& tipText, juce::Point<int> screenPos,
                                          juce::Rectangle<int> parentArea) override
    {
        juce::AttributedString s;
        s.setJustification(juce::Justification::centredLeft);
        s.append(tipText, juce::FontOptions(theme.tooltipFontSize), theme.tooltipText);

        juce::TextLayout tl;
        tl.createLayoutWithBalancedLineLengths(s, 320.0f);

        const int padX = 10;
        const int padY = 6;
        const int shadowMargin = 6;

        const int w = static_cast<int>(std::ceil(tl.getWidth())) + padX * 2 + shadowMargin * 2;
        const int h = static_cast<int>(std::ceil(tl.getHeight())) + padY * 2 + shadowMargin * 2;

        return juce::Rectangle<int>(screenPos.x, screenPos.y + 16, w, h)
            .constrainedWithin(parentArea);
    }

    void drawTooltip(juce::Graphics& g, const juce::String& text, int width, int height) override
    {
        const float shadowMargin = 6.0f;
        auto boxBounds = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height))
                             .reduced(shadowMargin);

        juce::Path bubble;
        bubble.addRoundedRectangle(boxBounds, 5.0f);

        // Soft drop shadow
        juce::DropShadow shadow(juce::Colours::black.withAlpha(0.55f), 6, { 0, 2 });
        shadow.drawForPath(g, bubble);

        // Charcoal body + crisp 1px border
        g.setColour(theme.tooltipBackground);
        g.fillPath(bubble);

        g.setColour(theme.tooltipBorder);
        g.strokePath(bubble, juce::PathStrokeType(1.0f));

        // Text
        juce::AttributedString s;
        s.setJustification(juce::Justification::centredLeft);
        s.append(text, juce::FontOptions(theme.tooltipFontSize), theme.tooltipText);

        juce::TextLayout tl;
        tl.createLayoutWithBalancedLineLengths(s, 320.0f);
        tl.draw(g, boxBounds.reduced(10.0f, 6.0f));
    }

        void drawPopupMenuBackground(juce::Graphics& g, int width, int height) override
    {
        g.fillAll(juce::Colours::transparentBlack);

        auto bounds = juce::Rectangle<float>(0.0f, 0.0f,
                                             static_cast<float>(width),
                                             static_cast<float>(height)).reduced(1.0f);

        g.setColour(theme.surface);
        g.fillRoundedRectangle(bounds, 5.0f);

        g.setColour(theme.border);
        g.drawRoundedRectangle(bounds,5.0f , 1.0f);
    }

        void drawPopupMenuItem(juce::Graphics& g, const juce::Rectangle<int>& area,
                           bool isSeparator, bool isActive, bool isHighlighted,
                           bool isTicked, bool /*hasSubMenu*/,
                           const juce::String& text, const juce::String& /*shortcutKeyText*/,
                           const juce::Drawable* /*icon*/, const juce::Colour* /*textColourToUse*/) override
    {
        if (isSeparator)
        {
            auto r = area.reduced(8, 0).withSizeKeepingCentre(area.getWidth() - 16, 1);
            g.setColour(theme.border);
            g.fillRect(r);
            return;
        }

        auto r = area.reduced(4, 2).toFloat();

        if (isHighlighted && isActive)
        {
            g.setGradientFill(juce::ColourGradient::vertical(theme.surfaceHover.brighter(0.12f), r.getY(),
                                                             theme.surfaceHover.darker(0.08f), r.getBottom()));
            g.fillRoundedRectangle(r, 4.0f);

            g.setColour(theme.accent.withAlpha(0.35f));
            g.drawRoundedRectangle(r, 4.0f, 1.0f);
        }

        auto textCol = isHighlighted ? theme.accent : theme.textPrimary;
        if (!isActive)
            textCol = theme.textMuted.withAlpha(0.5f);

        g.setColour(textCol);
        g.setFont(getPopupMenuFont());

        auto textArea = r.reduced(10.0f, 0.0f);

        if (isTicked)
        {
            g.setColour(theme.accent);
            g.fillEllipse(textArea.getX(), textArea.getCentreY() - 2.5f, 5.0f, 5.0f);
            textArea.removeFromLeft(12.0f);
            g.setColour(textCol);
        }

        g.drawFittedText(text, textArea.toNearestInt(), juce::Justification::centredLeft, 1);
    }


private:
    Theme theme;
};

} // namespace dcs::ui
