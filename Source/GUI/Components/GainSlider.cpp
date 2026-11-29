/*
  ==============================================================================

    GainSlider.cpp
    Created: 7 May 2025 9:03:09pm
    Author:  Aaron Petrini

  ==============================================================================
*/

#include "GainSlider.h"
#include "../IRLook.h"
//==============================================================================
GainSlider::GainSlider(const juce::String& text,
                                   juce::AudioProcessorValueTreeState& apvts,
                                   const juce::ParameterID& parameterID,
                                   const juce::String& suffix,
                                   const juce::Slider::TextEntryBoxPosition textBoxPosition)
: attachment(apvts, parameterID.getParamID(), slider)

{

    slider.setSliderStyle(juce::Slider::LinearHorizontal);
    slider.setTextBoxIsEditable(true);
    slider.setTextBoxStyle(textBoxPosition, false, 100, 45);
    slider.setColour(juce::Slider::ColourIds::textBoxOutlineColourId,juce::Colours::transparentBlack);
    slider.setColour(juce::Slider::ColourIds::backgroundColourId, IRColors::insetOutline);
    slider.setColour(juce::Slider::ColourIds::trackColourId, IRColors::accentPink.withAlpha(0.55f));
    slider.setColour(juce::Slider::ColourIds::thumbColourId, IRColors::accentPink);
    if (suffix != "") {
        slider.setTextValueSuffix(suffix);
    }
    setSize(250, 60);
    slider.setBounds(0, 0, 250, 60);
    addAndMakeVisible(slider);

    setLookAndFeel(RotaryKnobLookAndFeel::get());
    
    // Initialize clipping flag to false (no clipping by default)
    isClipping = false;
    
//    slider.setRotaryParameters(1.25f*pi, 2.75f*pi, true);
//    slider.getProperties().set("drawFromMiddle", drawFromMiddle);

}

GainSlider::~GainSlider()
{
}

void GainSlider::paint (juce::Graphics& g)
{
    // Call the base class paint method to ensure the slider looks normal
    slider.paint(g);
    
    // Customizing the text color based on clipping status
    juce::Colour textColor = isClipping ? juce::Colours::red.withAlpha(0.9f) : juce::Colours::white;
    
    slider.setColour(juce::Slider::ColourIds::textBoxTextColourId, textColor);

}

void GainSlider::resized()
{
    slider.setBounds(getLocalBounds());
}

void GainSlider::setClippingStatus(bool clipping)
{
    isClipping = clipping;
    repaint();
}
