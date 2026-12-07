/*
  ==============================================================================

    Saturation.h
    Created: 13 Jul 2025 7:34:49pm
    Author:  Aaron Petrini

  ==============================================================================
*/

#pragma once
#include <JuceHeader.h>

class Saturation
{
public:
    void prepare(const juce::dsp::ProcessSpec& spec);
    void reset();
    float saturate(float x, float hardness);
    void processBlock(juce::AudioBuffer<float>& buffer, float drive, int typeIndex, float mix);

private:
    using Coefficients = juce::dsp::IIR::Coefficients<float>;
    using Filter = juce::dsp::IIR::Filter<float>;
    std::vector<juce::dsp::ProcessorDuplicator<Filter, Coefficients>> preFilters, postFilters;
    double sampleRate {44100.0};
    juce::AudioBuffer<float> wetBuffer;
    static constexpr float referenceLevel = 0.25f;

    float dryMeanSquare {0.f};
    float wetMeanSquare {0.f};
    juce::SmoothedValue<float> autoGain {1.f};
    juce::SmoothedValue<float> smoothedMix {0.f};
    float lastDriveGain {1.f}, lastCompensation {1.f};
    static constexpr std::array<float, 3> modeHardness {0.1f, 0.f, 0.3f};   // N, S, A
    float lastHardness {0.1f};
    static constexpr float rmsTimeSeconds {0.3f};
    static constexpr float silenceThreshold {1.0e-6f};
    static constexpr float maxAutoGain {4.f};
};
