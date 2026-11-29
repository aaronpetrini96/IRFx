#pragma once

#include <JuceHeader.h>
#include "../Utils/AAUITools.h"

namespace IRColors
{
    inline const juce::Colour accentPink { 238, 58, 140 };
    inline const juce::Colour almostBlack { 5, 5, 5 };
    inline const juce::Colour panelFill { 35, 36, 39 };
    inline const juce::Colour footerFill { 23, 24, 27 };
    inline const juce::Colour insetFill { 21, 22, 24 };
    inline const juce::Colour insetOutline { 44, 46, 51 };

    inline const juce::Colour sectionTitleText { 215, 215, 215 };
    inline const juce::Colour almostWhiteText { 190, 190, 190 };
    inline const juce::Colour mutedText { 138, 141, 148 };

    inline const juce::Colour iconSVGColor { 100, 100, 100 };
    inline const juce::Colour iconNormalColor { 200, 200, 200 };
    inline const juce::Colour iconOverColor { 120, 120, 120 };

    inline const juce::Colour presetBoxBackground { 35, 42, 60 };
    inline const juce::Colour presetBoxOutline { 70, 85, 115 };
    inline const juce::Colour popupBackground { 5, 7, 14 };
    inline const juce::Colour popupOutline { 40, 50, 70 };
    inline const juce::Colour popupRowHighlight { 35, 42, 60 };
    inline const juce::Colour popupTitleText { 215, 215, 215 };
    inline const juce::Colour popupText { 215, 215, 215 };
    inline const juce::Colour popupTextHover { 138, 141, 148 };
    inline const juce::Colour popupTextSelected { 238, 58, 140 };

    inline const juce::Colour clipRed { 235, 50, 40 };
}

namespace IRLook
{
    inline constexpr float popupCornerPOH {0.0f};
    inline constexpr float outlineThicknessPOH {0.06f};
    inline constexpr float fontHeightPOH {0.55f};
    inline constexpr float popupTitleRowRatio {1.05f};
    inline constexpr float rowPOH {0.045f};
}

namespace IRFonts
{
    inline juce::Font plexMedium (const float fontHeight)
    {
        static const juce::Typeface::Ptr typeface = juce::Typeface::createSystemTypefaceFor (
            BinaryData::IBMPlexSansMedium_ttf, BinaryData::IBMPlexSansMedium_ttfSize);
        return AAUITools::makeFont (typeface, fontHeight, 0.03f);
    }

    inline juce::Font montserratSemiBold (const float fontHeight)
    {
        static const juce::Typeface::Ptr typeface = juce::Typeface::createSystemTypefaceFor (
            BinaryData::MontserratSemiBold_ttf, BinaryData::MontserratSemiBold_ttfSize);
        return AAUITools::makeFont (typeface, fontHeight);
    }
}
