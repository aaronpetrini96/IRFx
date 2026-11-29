#pragma once

#include <JuceHeader.h>

namespace AAUITools
{
    inline juce::Font makeFont (const juce::Typeface::Ptr& typeface, const float fontHeight, const float kerning = 0.0f)
    {
        return juce::Font {juce::FontOptions (typeface).withHeight (juce::jmax (1.0f, fontHeight))}.withExtraKerningFactor (kerning);
    }

    inline void setIconButtonImages (juce::DrawableButton& button, const void* iconData, const int iconDataSize,
                                     const juce::Colour iconColour, const juce::Colour normalColour, const juce::Colour overColour, const juce::Colour activeColour)
    {
        if (const auto icon = juce::Drawable::createFromImageData (iconData, (size_t) iconDataSize))
        {
            const auto iconNormal = icon->createCopy();
            const auto iconOver = icon->createCopy();
            const auto iconActive = icon->createCopy();
            iconNormal->replaceColour (iconColour, normalColour);
            iconOver->replaceColour (iconColour, overColour);
            iconActive->replaceColour (iconColour, activeColour);
            button.setImages (iconNormal.get(), iconOver.get(), iconActive.get(), nullptr, iconActive.get());
            button.setColour (juce::DrawableButton::ColourIds::backgroundColourId, juce::Colours::transparentBlack);
            button.setColour (juce::DrawableButton::ColourIds::backgroundOnColourId, juce::Colours::transparentBlack);
        }
    }
}
