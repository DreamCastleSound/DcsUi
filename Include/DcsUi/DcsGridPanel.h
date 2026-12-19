#pragma once
#include <array>
#include <vector>
#include <juce_gui_basics/juce_gui_basics.h>
#include "DcsPanel.h"
#include "Layout.h"

namespace dcs::ui {

class DcsGridPanel : public DcsPanel {
public:
    explicit DcsGridPanel(const LayerStyle& initialStyle = makeChassisPanelStyle())
        : DcsPanel(initialStyle)
    {
        // Allow mouse clicks to pass through the panel background to child knobs/buttons
        setInterceptsMouseClicks(false, true);
    }

    // Set grid dimensions for a specific CardSize state
    void setGrid(CardSize sz, float cols, float rows, float uiScale = 1.0f)
    {
        auto& g = stateGrids[static_cast<size_t>(sz)];
        g = { cols, rows, uiScale };
        if (sz == activeSize)
            resized();
    }

    // Shortcut for standard single-state panels (uses 3rd enum state: Maximized/Expanded)
    void setGrid(float cols, float rows, float uiScale = 1.0f)
    {
        setGrid(CardSize::Expanded, cols, rows, uiScale);
    }

    // Place a child widget on a specific CardSize grid (automatically calls addAndMakeVisible)
    void place(CardSize sz, juce::Component& child,
               float col, float row, float colSpan = 1.0f, float rowSpan = 1.0f,
               juce::Point<int> fixedSize = { 0, 0 })
    {
        if (child.getParentComponent() != this)
            addAndMakeVisible(child);

        trackChild(child);
        stateSlots[static_cast<size_t>(sz)].push_back({ &child, col, row, colSpan, rowSpan, fixedSize });

        if (sz == activeSize)
            resized();
    }

    // Shortcut for standard single-state panels
    void place(juce::Component& child,
               float col, float row, float colSpan = 1.0f, float rowSpan = 1.0f,
               juce::Point<int> fixedSize = { 0, 0 })
    {
        place(CardSize::Expanded, child, col, row, colSpan, rowSpan, fixedSize);
    }

    void setCardSize(CardSize sz)
    {
        if (activeSize == sz)
            return;

        activeSize = sz;
        resized();
    }

    CardSize getCardSize() const noexcept { return activeSize; }

    void resized() override
    {
        size_t idx = static_cast<size_t>(activeSize);
        if (stateSlots[idx].empty())
            idx = 2; // Fall back to full/maximized layout if Compact/Minimized wasn't populated

        const auto& activeSlots = stateSlots[idx];
        if (activeSlots.empty())
            return;

        // Hide any child not placed in the active CardSize state
        for (auto* child : allManagedChildren)
        {
            bool visibleInState = false;
            for (const auto& slot : activeSlots)
            {
                if (slot.comp == child)
                {
                    visibleInState = true;
                    break;
                }
            }
            child->setVisible(visibleInState);
        }

        const auto& g = stateGrids[idx];
        const auto area = getLocalBounds();

        for (const auto& slot : activeSlots)
            if (slot.comp != nullptr)
                placeOnGrid(*slot.comp, area, g.cols, g.rows, slot.col, slot.row,
                            slot.colSpan, slot.rowSpan, slot.fixedSize, g.uiScale);
    }

private:
    struct GridSpec {
        float cols    = 4.0f;
        float rows    = 4.0f;
        float uiScale = 1.0f;
    };

    struct GridSlot {
        juce::Component* comp      = nullptr;
        float col                  = 0.0f;
        float row                  = 0.0f;
        float colSpan              = 1.0f;
        float rowSpan              = 1.0f;
        juce::Point<int> fixedSize = { 0, 0 };
    };

    CardSize activeSize = CardSize::Expanded;
    std::array<GridSpec, 3> stateGrids {};
    std::array<std::vector<GridSlot>, 3> stateSlots;
    std::vector<juce::Component*> allManagedChildren;

    void trackChild(juce::Component& child)
    {
        for (auto* existing : allManagedChildren)
            if (existing == &child)
                return;
        allManagedChildren.push_back(&child);
    }
};

} // namespace dcs::ui
