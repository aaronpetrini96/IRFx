/*
  ==============================================================================

    Saturation.cpp
    Created: 13 Jul 2025 7:34:49pm
    Author:  Aaron Petrini

  ==============================================================================
*/

#include "Saturation.h"

Saturation::Saturation()
{
}

//void Saturation::prepare(const juce::dsp::ProcessSpec& spec)
//{
//    saturationPreEQ.state = Coefficients::makeLowShelf(spec.sampleRate, 150.f, 0.707f, juce::Decibels::decibelsToGain(2.f));
//    saturationPostEQ.state = Coefficients::makeLowPass(spec.sampleRate, 15000.f);
//    saturationPreEQ.prepare(spec);
//    saturationPostEQ.prepare(spec);
//}
void Saturation::prepare(const juce::dsp::ProcessSpec& spec)
{
    const auto numChannels = static_cast<size_t>(spec.numChannels);
    preFilters.resize(numChannels);
    postFilters.resize(numChannels);

    for (size_t ch = 0; ch < numChannels; ++ch)
    {
        preFilters[ch].state = Coefficients::makeLowShelf(spec.sampleRate, 150.f, 0.707f, juce::Decibels::decibelsToGain(2.f));
        postFilters[ch].state = Coefficients::makeLowPass(spec.sampleRate, 15000.f);

        preFilters[ch].prepare(spec);
        postFilters[ch].prepare(spec);
    }

    wetBuffer.setSize(static_cast<int>(numChannels), static_cast<int>(spec.maximumBlockSize));
    wetBuffer.clear();
}

void Saturation::reset()
{
    for (auto& filter : preFilters) filter.reset();
    for (auto& filter : postFilters) filter.reset();
}

float Saturation::processSample(float x, float drive, Type type)
{
    float mappedDrive = juce::jmap(drive, 0.0f, 12.0f, 1.0f, 10.0f);
    x *= mappedDrive;
    
    switch (type)
    {
        case Type::Neve: return neve(x) * gainFactor;
        case Type::SSL:  return ssl(x) * gainFactor;
        case Type::API:  return api(x) * gainFactor;
        default:         return x;
    }
}


void Saturation::processBlock(juce::AudioBuffer<float>& buffer, float drive, int typeIndex, float mix)
{
    const int numChannels = buffer.getNumChannels();
    const int numSamples = buffer.getNumSamples();
    
    // Validate: prevent crash on unexpected host state
    jassert(numChannels == static_cast<int>(preFilters.size()));
    jassert(numChannels == static_cast<int>(postFilters.size()));

//    resizeAndPrepareFiltersIfNeeded(numChannels, sampleRate);

    switch (typeIndex)
    {
        case 0: currentType = Type::Neve; break;
        case 1: currentType = Type::SSL;  break;
        case 2: currentType = Type::API;  break;
        default: currentType = Type::Neve; break;
    }

    jassert(numSamples <= wetBuffer.getNumSamples());
    for (int ch = 0; ch < numChannels; ++ch)
    {
        float* drySamples = buffer.getWritePointer(ch);
        float* wetSamples = wetBuffer.getWritePointer(ch);

        // Wet path starts as a copy of the dry signal
        juce::FloatVectorOperations::copy(wetSamples, drySamples, numSamples);

        auto wetBlock = juce::dsp::AudioBlock<float>(wetBuffer)
                            .getSingleChannelBlock(static_cast<size_t>(ch))
                            .getSubBlock(0, static_cast<size_t>(numSamples));
        juce::dsp::ProcessContextReplacing<float> wetCtx(wetBlock);

        // Pre-EQ -> shaper -> post-EQ, all on the wet path only
        preFilters[static_cast<size_t>(ch)].process(wetCtx);
        for (int i = 0; i < numSamples; ++i)
            wetSamples[i] = processSample(wetSamples[i], drive, currentType);
        postFilters[static_cast<size_t>(ch)].process(wetCtx);

        // Dry/wet mix: at mix 0 the output is the untouched dry signal
        for (int i = 0; i < numSamples; ++i)
            drySamples[i] = drySamples[i] * (1.0f - mix) + wetSamples[i] * mix;
    }
}

void Saturation::resizeAndPrepareFiltersIfNeeded(int numChannels, double sr)
{
    if ((int)preFilters.size() != numChannels)
    {
        preFilters.resize(numChannels);
        postFilters.resize(numChannels);
    }

    sampleRate = sr;

    for (int ch = 0; ch < numChannels; ++ch)
    {
        preFilters[ch].state = Coefficients::makeLowShelf(sampleRate, 150.f, 0.707f, juce::Decibels::decibelsToGain(2.f));
        postFilters[ch].state = Coefficients::makeLowPass(sampleRate, 15000.f);
    }
}

float Saturation::neve(float x)
{
    //    Asymmetric Dist
    float asym = 0.1f * x * x * x;
    float saturated = std::tanh(x + asym);
    return saturated * 0.7f; // attenuation to avoid over-brightening
}

float Saturation::ssl(float x)
{
    // Pure symmetrical soft clip, no asymmetry
    float saturated = std::tanh(x);
    return saturated * 0.7f; // attenuation to avoid over-brightening
}

float Saturation::api(float x)
{
    // Stronger asymmetry, more "bite"
    float asym = 0.3f * x * x * x;
    float saturated = std::tanh(x + asym);
    return saturated * 0.7f; // attenuation to avoid over-brightening
}

