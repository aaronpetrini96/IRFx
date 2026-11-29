#pragma once

#include <JuceHeader.h>
#include "../IRLook.h"

class LevelMeter : public juce::Component, private juce::Timer
{
public:
    LevelMeter (std::atomic<float>& leftLevel, std::atomic<float>& rightLevel)
        : leftLevelSource (leftLevel), rightLevelSource (rightLevel)
    {
        smoothingCoefficient = 1.f - std::exp (-1.f / (static_cast<float> (refreshRateHz) * smoothingTimeSeconds));
        startTimerHz (refreshRateHz);
    }

    void paint (juce::Graphics& g) override
    {
        for (const auto isGlowPass : { true, false })
        {
            for (size_t index {0}; index < numberOfLights; ++index)
            {
                const auto centreY = lightsCentreY + lightRowCentreDistance * (static_cast<float> (numberOfLights - 1) * 0.5f - static_cast<float> (index));
                paintLight (g, {leftLightsCentreX, centreY}, index, leftLevelDb, leftClipped, isGlowPass);
                paintLight (g, {rightLightsCentreX, centreY}, index, rightLevelDb, rightClipped, isGlowPass);
            }
        }
    }

    void resized() override
    {
        const auto boundsF = getLocalBounds().toFloat();
        const auto lightGap = boundsF.getHeight() * 0.012f;
        const auto lightRowGap = lightGap * 3.f;
        lightDiameter = boundsF.getHeight() * 0.1f;
        const auto lightCentreDistance = lightDiameter + lightGap;
        lightRowCentreDistance = lightDiameter + lightRowGap;

        const auto lightsWidth = lightCentreDistance + lightDiameter;
        leftLightsCentreX = boundsF.getCentreX() - lightsWidth * 0.5f + lightDiameter * 0.5f;
        rightLightsCentreX = leftLightsCentreX + lightCentreDistance;
        lightsCentreY = boundsF.getCentreY();
    }

    void mouseDown (const juce::MouseEvent&) override
    {
        leftClipped = rightClipped = false;
        repaint();
    }

private:
    void paintLight (juce::Graphics& g, juce::Point<float> ledCentre, size_t index, float levelDb, bool isClipped, bool isGlowPass)
    {
        const auto ledDiameter = lightDiameter * 0.8f;
        auto barPosition = 0.f;
        for (size_t thresholdIndex {0}; thresholdIndex + 1 < lightThresholdsDb.size(); ++thresholdIndex)
            barPosition += juce::jlimit (0.f, 1.f, juce::jmap (levelDb, lightThresholdsDb[thresholdIndex], lightThresholdsDb[thresholdIndex + 1], 0.f, 1.f));
        const auto litAmount = index == numberOfLights - 1 ? (isClipped ? 1.f : 0.f) : juce::jlimit (0.f, 1.f, barPosition - static_cast<float> (index));
        const auto ledColour = index == numberOfLights - 1 ? meterRed : index == 4 ? meterOrange : index >= 2 ? meterYellow : meterGreen;
        const auto ledBounds = juce::Rectangle<float> (ledDiameter, ledDiameter).withCentre (ledCentre);

        if (isGlowPass)
        {
            if (litAmount > 0.f)
            {
                const auto glowRadius = ledDiameter * 0.9f;
                g.setGradientFill (juce::ColourGradient (ledColour.withAlpha (0.2f * litAmount), ledCentre, ledColour.withAlpha (0.f), ledCentre.translated (glowRadius, 0.f), true));
                g.fillEllipse (ledBounds.withSizeKeepingCentre (glowRadius * 2.f, glowRadius * 2.f));
            }
            return;
        }

        g.setColour (IRColors::almostBlack);
        g.fillEllipse (ledBounds.withSizeKeepingCentre (lightDiameter, lightDiameter));

        const auto centreColour = ledColour.withMultipliedBrightness (0.4f).interpolatedWith (ledColour.interpolatedWith (juce::Colours::white, 0.5f), litAmount);
        const auto edgeColour = ledColour.withMultipliedBrightness (0.15f).interpolatedWith (ledColour, litAmount);
        g.setGradientFill (juce::ColourGradient (centreColour, ledCentre.translated (0.f, ledDiameter * 0.3f), edgeColour, { ledCentre.x, ledBounds.getY() }, true));
        g.fillEllipse (ledBounds);

        g.setColour (juce::Colours::white.withAlpha (0.55f));
        g.fillEllipse (ledBounds.withSizeKeepingCentre (ledDiameter * 0.15f, ledDiameter * 0.12f).translated (0.f, -ledDiameter * 0.22f));
    }

    void timerCallback() override
    {
        const auto fallDb = fallRateDbPerSecond / static_cast<float> (refreshRateHz);
        auto needsRepaint = false;

        const auto updateLevel = [&] (std::atomic<float>& levelSource, float& targetDb, float& levelDb, bool& isClipped)
        {
            const auto peakDb = juce::Decibels::gainToDecibels (levelSource.exchange (0.f), minimumDb);
            targetDb = juce::jmax (peakDb, targetDb - fallDb);

            if (peakDb >= 0.f && ! isClipped)
            {
                isClipped = true;
                needsRepaint = true;
            }

            const auto previousLevelDb = levelDb;
            levelDb = juce::jmax (targetDb, levelDb + (targetDb - levelDb) * smoothingCoefficient);
            if (levelDb < clipResetDb)
                isClipped = false;
            needsRepaint = needsRepaint || std::abs (levelDb - previousLevelDb) > repaintThresholdDb;
        };

        updateLevel (leftLevelSource, leftTargetDb, leftLevelDb, leftClipped);
        updateLevel (rightLevelSource, rightTargetDb, rightLevelDb, rightClipped);

        if (needsRepaint)
            repaint();
    }

    const int refreshRateHz {30};
    const float minimumDb {-48.f};
    const float fallRateDbPerSecond {24.f};
    const float clipResetDb {-12.f};
    const float repaintThresholdDb {0.01f};

    const float smoothingTimeSeconds {0.04f};
    float smoothingCoefficient {0.f};

    std::atomic<float>& leftLevelSource;
    std::atomic<float>& rightLevelSource;
    float leftTargetDb {minimumDb}, rightTargetDb {minimumDb};
    float leftLevelDb {minimumDb}, rightLevelDb {minimumDb};
    bool leftClipped {false}, rightClipped {false};

    const size_t numberOfLights {6};
    const std::array<float, 6> lightThresholdsDb {-48.f, -24.f, -18.f, -12.f, -6.f, 0.f};
    float lightDiameter {0.f};
    float leftLightsCentreX {0.f}, rightLightsCentreX {0.f}, lightsCentreY {0.f}, lightRowCentreDistance {0.f};

    const juce::Colour meterGreen {60, 200, 80};
    const juce::Colour meterYellow {235, 200, 40};
    const juce::Colour meterOrange {250, 95, 25};
    const juce::Colour meterRed {235, 50, 40};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LevelMeter)
};
