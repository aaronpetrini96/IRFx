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
    Saturation();
    
    enum class Type
    {
        Neve = 0,
        SSL = 1,
        API = 2
    };

    void prepare(const juce::dsp::ProcessSpec& spec);
    void reset();
    float saturate(float x, Type type);
    void processBlock(juce::AudioBuffer<float>& buffer, float drive, int typeIndex, float mix);
    void resizeAndPrepareFiltersIfNeeded(int numChannels, double sr);

private:
    using Coefficients = juce::dsp::IIR::Coefficients<float>;
    using Filter = juce::dsp::IIR::Filter<float>;
    juce::dsp::ProcessorDuplicator<Filter, Coefficients> saturationPreEQ, saturationPostEQ;
    std::vector<juce::dsp::ProcessorDuplicator<Filter, Coefficients>> preFilters, postFilters;
    Type currentType { Type::Neve };
    double sampleRate {44100.0};
    juce::AudioBuffer<float> wetBuffer;
    static constexpr float referenceLevel = 0.25f;

    float dryMeanSquare {0.f};
    float wetMeanSquare {0.f};
    juce::SmoothedValue<float> autoGain {1.f};
    static constexpr float rmsTimeSeconds {0.3f};
    static constexpr float silenceThreshold {1.0e-6f};
    static constexpr float maxAutoGain {4.f};

    // float neve(float x);
    // float ssl(float x);
    // float api(float x);
    // float gainReductionDb = -6.0f;
    // float gainFactor = std::pow(10.f, (gainReductionDb)/20.f); //Reduce output to match previous level

};
