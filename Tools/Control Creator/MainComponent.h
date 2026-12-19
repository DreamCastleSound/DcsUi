#pragma once
#include <JuceHeader.h>
#include "DcsUi.h"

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
    DcsPanel rootPanel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
