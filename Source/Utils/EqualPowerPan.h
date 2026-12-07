/*
  ==============================================================================

    EqualPowerPan.h
    Created: 23 Jul 2025 8:37:46pm
    Author:  Aaron Petrini

  ==============================================================================
*/

#pragma once

#include <algorithm>
#include <cmath>
#include <numbers>

inline void applyEqualPowerPan(float* const* channels, const int numSamples, const float startPan, const float endPan)
{
    auto panToAngle = [](const float pan)   // -1..1 → 0..π/2
    {
        return std::numbers::pi_v<float> * 0.25f * (std::clamp(pan, -1.f, 1.f) + 1.f);
    };
    const auto startAngle = panToAngle(startPan);
    const auto endAngle = panToAngle(endPan);

    const auto startLeft = std::cos(startAngle);
    const auto startRight = std::sin(startAngle);
    const auto leftStep = (std::cos(endAngle) - startLeft) / static_cast<float>(numSamples);
    const auto rightStep = (std::sin(endAngle) - startRight) / static_cast<float>(numSamples);

    for (int n {0}; n < numSamples; ++n)
    {
        channels[0][n] *= startLeft + leftStep * static_cast<float>(n);
        channels[1][n] *= startRight + rightStep * static_cast<float>(n);
    }
}
