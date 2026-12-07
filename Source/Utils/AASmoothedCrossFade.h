#pragma once

#include <algorithm>
#include <cassert>

class AASmoothedCrossFade
{
public:
    void prepare(const double sampleRate, const double rampSeconds = 0.05, const bool startOnSignalB = false)
    {
        assert(sampleRate > 0.0 && rampSeconds >= 0.0);
        const auto rampSamples = std::max(1, static_cast<int>(sampleRate * rampSeconds));
        stepPerSample = 1.f / static_cast<float>(rampSamples);
        targetMix = startOnSignalB ? 1.f : 0.f;
        currentMix = targetMix;
    }

    void fadeToSignalA() { targetMix = 0.f; }
    void fadeToSignalB() { targetMix = 1.f; }
    bool isFading() const { return currentMix != targetMix; }

    void process (const float* const* signalA, float* const* signalBAndResult, const int numChannels, const int numSamples)
    {
        for (int n {0}; n < numSamples; ++n)
        {
            currentMix = currentMix < targetMix ? std::min (currentMix + stepPerSample, targetMix)
                                                : std::max (currentMix - stepPerSample, targetMix);

            for (int ch {0}; ch < numChannels; ++ch)
                signalBAndResult[ch][n] = signalA[ch][n] + (signalBAndResult[ch][n] - signalA[ch][n]) * currentMix;
        }
    }

private:
    float currentMix {1.f};      // 0 = signal A, 1 = signal B
    float targetMix {1.f};
    float stepPerSample {1.f};
};