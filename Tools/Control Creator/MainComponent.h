#pragma once
#include <JuceHeader.h>
#include "../DcsUi/DcsUi.h"

using namespace dcs::ui;


class MainComponent : public juce::Component
{
public:
    MainComponent()
        : rootPanel(makeRecessedWellStyle())
    {
        addAndMakeVisible(rootPanel);
        setSize(960, 620);
    }

    void resized() override
    {
        rootPanel.setBounds(getLocalBounds().reduced(8));
    }

private:
    dcs::ui::DcsPanel rootPanel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
