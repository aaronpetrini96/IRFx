#pragma once

#include <JuceHeader.h>
#include "../IRLook.h"

class SectionPanel : public juce::GroupComponent
{
public:
    SectionPanel() = default;

    void paint (juce::Graphics& g) override
    {
        const auto boundsF = getLocalBounds().toFloat();
        const auto boundsFWidth = boundsF.getWidth();
        const auto boundsFHeight = boundsF.getHeight();
        const auto titleRowHeight = boundsFHeight * 0.14f;
        const auto ruleInset = boundsFWidth * 0.087f;

        g.fillAll (IRColors::panelFill);

        g.setColour (IRColors::sectionTitleText);
        g.setFont (IRFonts::plexMedium (titleRowHeight * 0.36f).withExtraKerningFactor (0.2f));
        g.drawText (getText().toUpperCase(), boundsF.withHeight (titleRowHeight), juce::Justification::centred);

        g.setColour (IRColors::sectionTitleText.withAlpha (0.75f));
        g.drawLine (ruleInset, titleRowHeight, boundsFWidth - ruleInset, titleRowHeight, 1.4f);
    }

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SectionPanel)
};
