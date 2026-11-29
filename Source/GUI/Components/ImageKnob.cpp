#include "ImageKnob.h"
#include "../IRLook.h"

ImageKnob::ImageKnob (const juce::String& sliderName, juce::AudioProcessorValueTreeState& apvts, const juce::ParameterID& parameterID, const juce::Image& knobImage, const juce::String& suffix, int size, bool drawFromMiddle, bool drawLabel )
: attachment(apvts, parameterID.getParamID(), slider), hasLabels(drawLabel)
{
    imageKnobLookAndFeel = std::make_unique<ImageKnobLookAndFeel>(knobImage);
    parameter = apvts.getParameter(parameterID.getParamID());
    // Slider
    slider.setSliderStyle(juce::Slider::RotaryVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    slider.setLookAndFeel(imageKnobLookAndFeel.get());
    slider.setColour(juce::Slider::rotarySliderFillColourId, IRColors::accentPink);
    slider.setColour(juce::Slider::thumbColourId, juce::Colours::black);
    slider.getProperties().set("sliderName", sliderName);
    if (parameter != nullptr)
        slider.setDoubleClickReturnValue(true, parameter->convertFrom0to1(parameter->getDefaultValue()));
    // Update value label when the slider changes
    slider.onValueChange = [this, suffix]()
    {
        if (auto* choiceParam = dynamic_cast<juce::AudioParameterChoice*>(parameter))
        {
            auto index = static_cast<int>(slider.getValue());
            if (index >= 0 && index < choiceParam->choices.size())
                valueLabel.setText(choiceParam->choices[index], juce::dontSendNotification);
        }
        else
        {
            auto value = std::abs(slider.getValue()) < 0.01 ? 0.0 : std::round(slider.getValue() * 100.0) / 100.0;
            valueLabel.setText(juce::String(value, 0) + suffix, juce::dontSendNotification);
        }
    };

//    Draw from middle?
    slider.setRotaryParameters(1.25f*pi, 2.75f*pi, true);
    slider.getProperties().set("drawFromMiddle", drawFromMiddle);
    addAndMakeVisible(slider);


    // Name and value labels
    nameLabel.setText(sliderName, juce::dontSendNotification);
    nameLabel.setColour(juce::Label::textColourId, IRColors::almostWhiteText);
    valueLabel.setColour(juce::Label::textColourId, IRColors::sectionTitleText);
    for (auto* label : {&nameLabel, &valueLabel})
    {
        label->setJustificationType(juce::Justification::centred);
        label->setInterceptsMouseClicks(false, false);
    }
    if(hasLabels)
    {
        addAndMakeVisible(nameLabel);
        addAndMakeVisible(valueLabel);
    }
    valueLabel.setText(juce::String(slider.getValue(), 0) + suffix, juce::dontSendNotification);

    slider.onValueChange();
    setSize(size, size);
}

ImageKnob::~ImageKnob()
{
    slider.setLookAndFeel(nullptr);
}


void ImageKnob::resized()
{
    const auto boundsF = getLocalBounds().toFloat();

    if (! hasLabels)
    {
        slider.setBounds(getLocalBounds());
        return;
    }

    const auto labelHeight = boundsF.getHeight() * 0.16f;
    const auto knobSize = juce::jmin(boundsF.getWidth(), boundsF.getHeight() - labelHeight * 2.f);
    const auto knobBounds = juce::Rectangle<float>(knobSize, knobSize).withCentre(boundsF.getCentre());
    slider.setBounds(knobBounds.toNearestInt());

    nameLabel.setFont(IRFonts::plexMedium(labelHeight * 0.8f));
    nameLabel.setBounds(boundsF.withHeight(labelHeight).toNearestInt());
    valueLabel.setFont(IRFonts::plexMedium(labelHeight * 0.85f));
    valueLabel.setBounds(boundsF.withTop(boundsF.getBottom() - labelHeight).toNearestInt());
}
