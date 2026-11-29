/*
  ==============================================================================

    ImgButton.cpp
    Created: 30 Apr 2025 3:18:17am
    Author:  Aaron Petrini

  ==============================================================================
*/

#include "BypassButton.h"
#include "../IRLook.h"
#include <JuceHeader.h>



//==============================================================================
BypassButton::BypassButton(const juce::String& text, juce::AudioProcessorValueTreeState& apvts, const juce::ParameterID parameterID)
: attachment(apvts, parameterID.getParamID(), button)
{
    if (const auto bypassIcon = juce::Drawable::createFromImageData(BinaryData::bypassIcon_svg, BinaryData::bypassIcon_svgSize))
    {
        const auto makeIcon = [&bypassIcon] (juce::Colour colour)
        {
            auto icon = bypassIcon->createCopy();
            icon->replaceColour(IRColors::iconSVGColor, colour);
            return icon;
        };

        const auto activeIcon = makeIcon(IRColors::accentPink);
        const auto activeIconOver = makeIcon(IRColors::accentPink.brighter(0.3f));
        const auto bypassedIcon = makeIcon(IRColors::mutedText);
        const auto bypassedIconOver = makeIcon(IRColors::iconNormalColor);
        button.setImages(activeIcon.get(), activeIconOver.get(), activeIconOver.get(), nullptr,
                         bypassedIcon.get(), bypassedIconOver.get(), bypassedIconOver.get());
    }

    button.setClickingTogglesState(true);
    button.setColour(juce::DrawableButton::ColourIds::backgroundColourId, juce::Colours::transparentBlack);
    button.setColour(juce::DrawableButton::ColourIds::backgroundOnColourId, juce::Colours::transparentBlack);
    addAndMakeVisible(button);
    setSize(25, 25);
}

BypassButton::~BypassButton()
{
}

void BypassButton::paint (juce::Graphics& g)
{
}

void BypassButton::resized()
{
    button.setBounds(getLocalBounds());
}
