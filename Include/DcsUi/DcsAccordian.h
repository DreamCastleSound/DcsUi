#pragma once
#include "DcsGridPanel.h"
#include <cmath>
#include <juce_gui_basics/juce_gui_basics.h>
#include <vector>

namespace dcs::ui {

enum class AccordionOrientation
{
    Horizontal,
    Vertical
};

struct AccordionSlot
{
    DcsGridPanel* card = nullptr;
    float minSize = 42.0f;
    float midSize = 140.0f;
    float maxSize = 240.0f;
    float currentSize = 240.0f;
    float targetSize = 240.0f;
    CardSize state = CardSize::Expanded;
};

class DcsAccordion : public DcsPanel
{
public:
    juce::Component contentPanel;
    float gap = 6.0f;
    float pad = 6.0f;
    float animSpeed = 18.0f;

    explicit DcsAccordion(AccordionOrientation dir = AccordionOrientation::Horizontal,
                          const LayerStyle& wellStyle = makeRecessedWellStyle())
        : DcsPanel(wellStyle), orientation(dir), vblank(this, [this]() { onVBlank(); })
    {
        setInterceptsMouseClicks(false, true);
        contentPanel.setInterceptsMouseClicks(false, true);
        addAndMakeVisible(viewport);
        viewport.setViewedComponent(&contentPanel, false);
        viewport.setScrollBarsShown(orientation == AccordionOrientation::Vertical,
                                    orientation == AccordionOrientation::Horizontal);
    }

    int addCard(DcsGridPanel& card, float minSize = 42.0f, float midSize = 140.0f,
                float maxSize = 240.0f, CardSize initialState = CardSize::Expanded)
    {
        contentPanel.addAndMakeVisible(card);
        card.setCardSize(initialState);

        AccordionSlot slot;
        slot.card = &card;
        slot.minSize = minSize;
        slot.midSize = midSize;
        slot.maxSize = maxSize;
        slot.state = initialState;
        slot.targetSize = sizeForState(slot, initialState);
        slot.currentSize = slot.targetSize;

        slots.push_back(slot);
        layoutCards();
        return static_cast<int>(slots.size()) - 1;
    }

    void setCardState(int index, CardSize newState, bool animate = true)
    {
        if (index < 0 || index >= static_cast<int>(slots.size()))
            return;

        auto& s = slots[static_cast<size_t>(index)];
        s.state = newState;
        s.targetSize = sizeForState(s, newState);

        if (s.card != nullptr)
            s.card->setCardSize(newState);

        if (!animate)
        {
            s.currentSize = s.targetSize;
            layoutCards();
        }
        else
        {
            for (auto& slot : slots)
                if (slot.card != nullptr)
                    slot.card->setFreezeCacheDuringResize(true);
            isAnimating = true;
        }
    }

    // Toggle between Minimized (0) and Full (2), or cycle 0 -> 1 -> 2 when useCompact = true
    void toggleCard(int index, bool useCompact = false)
    {
        if (index < 0 || index >= static_cast<int>(slots.size()))
            return;

        const int cur = static_cast<int>(slots[static_cast<size_t>(index)].state);
        if (!useCompact)
            setCardState(index, static_cast<CardSize>(cur == 2 ? 0 : 2));
        else
            setCardState(index, static_cast<CardSize>((cur + 1) % 3));
    }

    void resized() override
    {
        viewport.setBounds(getLocalBounds());
        layoutCards();
    }

private:
    AccordionOrientation orientation;
    juce::Viewport viewport;
    std::vector<AccordionSlot> slots;
    bool isAnimating = false;
    double lastTimeSec = 0.0;
    juce::VBlankAttachment vblank;

    static float sizeForState(const AccordionSlot& s, CardSize st)
    {
        switch (static_cast<int>(st))
        {
        case 0:
            return s.minSize;
        case 1:
            return s.midSize;
        case 2:
        default:
            return s.maxSize;
        }
    }

    void onVBlank()
    {
        const double now = juce::Time::getMillisecondCounterHiRes() * 0.001;
        const float dt = (lastTimeSec > 0.0)
                             ? static_cast<float>(juce::jlimit(0.001, 0.05, now - lastTimeSec))
                             : (1.0f / 60.0f);
        lastTimeSec = now;

        if (!isAnimating)
            return;
    

        bool stillMoving = false;
        const float alpha = 1.0f - std::exp(-animSpeed * dt);

        for (auto& s : slots)
        {
            const float diff = s.targetSize - s.currentSize;
            if (std::abs(diff) > 0.25f)
            {
                s.currentSize += diff * alpha;
                stillMoving = true;
            }
            else
            {
                s.currentSize = s.targetSize;
            }
        }

        layoutCards();
        isAnimating = stillMoving;

        if (!isAnimating)
        {
            for (auto& s : slots)
                if (s.card != nullptr)
                    s.card->setFreezeCacheDuringResize(false);      
        }
    }

    void layoutCards()
    {
        const int vw = viewport.getMaximumVisibleWidth();
        const int vh = viewport.getMaximumVisibleHeight();
        if (vw <= 0 || vh <= 0)
            return;

        float pos = pad;
        const bool horiz = (orientation == AccordionOrientation::Horizontal);
        const int crossSize = juce::jmax(10, (horiz ? vh : vw) - static_cast<int>(pad * 2.0f));

        for (size_t i = 0; i < slots.size(); ++i)
        {
            auto& s = slots[i];
            if (s.card == nullptr)
                continue;

            const int mainSize = static_cast<int>(std::round(s.currentSize));
            if (horiz)
                s.card->setBounds(static_cast<int>(std::round(pos)), static_cast<int>(pad),
                                  mainSize, crossSize);
            else
                s.card->setBounds(static_cast<int>(pad), static_cast<int>(std::round(pos)),
                                  crossSize, mainSize);

            pos += s.currentSize + (i + 1 < slots.size() ? gap : pad);
        }

        const int totalMain = static_cast<int>(std::round(pos));
        if (horiz)
            contentPanel.setSize(juce::jmax(vw, totalMain), vh);
        else
            contentPanel.setSize(vw, juce::jmax(vh, totalMain));
    }
};

} // namespace dcs::ui
