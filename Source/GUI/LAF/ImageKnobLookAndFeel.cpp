
#include "ImageKnobLookAndFeel.h"

ImageKnobLookAndFeel::ImageKnobLookAndFeel() {}

ImageKnobLookAndFeel::ImageKnobLookAndFeel(const juce::Image& img)
{
    knobImage = img;
}
void ImageKnobLookAndFeel::drawRotarySlider(juce::Graphics &g, int x, int y, int width, int height, float sliderPosProportional, float rotaryStartAngle, float rotaryEndAngle, juce::Slider &slider)
{
    const auto boundsF = juce::Rectangle<float>(x, y, width, height);
    const auto knobSize = juce::jmin(boundsF.getWidth(), boundsF.getHeight());
    const auto knobBounds = boundsF.withSizeKeepingCentre(knobSize, knobSize);
    const auto centre = knobBounds.getCentre();
    const auto angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);
    const auto middleAngle = (rotaryStartAngle + rotaryEndAngle) * 0.5f;
    const auto fillStartAngle = slider.getProperties()["drawFromMiddle"] ? middleAngle : rotaryStartAngle;

    g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
    g.drawImage(knobImage, knobBounds, juce::RectanglePlacement::centred);

    const auto arcRadius = knobSize * 0.425f;
    const juce::PathStrokeType arcStroke(knobSize * 0.0427f, juce::PathStrokeType::mitered, juce::PathStrokeType::butt);

    juce::Path trackArc;
    trackArc.addCentredArc(centre.x, centre.y, arcRadius, arcRadius, 0.f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(slider.findColour(juce::Slider::rotarySliderFillColourId).withAlpha(0.275f));
    g.strokePath(trackArc, arcStroke);

    juce::Path fillArc;
    fillArc.addCentredArc(centre.x, centre.y, arcRadius, arcRadius, 0.f, juce::jmin(fillStartAngle, angle), juce::jmax(fillStartAngle, angle), true);
    g.setColour(slider.findColour(juce::Slider::rotarySliderFillColourId));
    g.strokePath(fillArc, arcStroke);

    const auto tickWidth = knobSize * 0.05f;
    const auto tickLength = knobSize * 0.1f;
    const auto tickTopY = centre.y - knobSize * 0.353f;
    juce::Path tick;
    tick.addRoundedRectangle(centre.x - tickWidth * 0.5f, tickTopY, tickWidth, tickLength, tickWidth * 0.5f);
    g.setColour(slider.findColour(juce::Slider::thumbColourId));
    g.fillPath(tick, juce::AffineTransform::rotation(angle, centre.x, centre.y));
}

