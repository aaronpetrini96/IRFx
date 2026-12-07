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
    sampleRate    = spec.sampleRate;
    dryMeanSquare  = 0.0f;
    wetMeanSquare = 0.0f;
    autoGain.reset(spec.sampleRate, 0.05);   // 50 ms ramp between gain updates
    autoGain.setCurrentAndTargetValue(1.0f);
    smoothedMix.reset(spec.sampleRate, 0.05);
}

void Saturation::reset()
{
    for (size_t ch = 0; ch < preFilters.size(); ++ch)
    {
        preFilters[ch].reset();
        postFilters[ch].reset();
    }

    dryMeanSquare  = 0.0f;
    wetMeanSquare = 0.0f;
    autoGain.setCurrentAndTargetValue(1.0f);
}

float Saturation::saturate(float x, Type type)
{
    // tanh(x + a*x^3): a higher 'a' clips harder
    float a = 0.0f;
    switch (type)
    {
    case Type::SSL:  a = 0.0f; break;   // plain tanh soft clip
    case Type::Neve: a = 0.1f; break;
    case Type::API:  a = 0.3f; break;   // hardest knee
    }
    return std::tanh(x + a * x * x * x);
}

void Saturation::processBlock(juce::AudioBuffer<float>& buffer, float drive, int typeIndex, float mix)
{
    const int numChannels = buffer.getNumChannels();
    const int numSamples = buffer.getNumSamples();
    
    // Validate: prevent crash on unexpected host state
    jassert(numChannels == static_cast<int>(preFilters.size()));
    jassert(numChannels == static_cast<int>(postFilters.size()));

    switch (typeIndex)
    {
        case 0: currentType = Type::Neve; break;
        case 1: currentType = Type::SSL;  break;
        case 2: currentType = Type::API;  break;
        default: currentType = Type::Neve; break;
    }

    jassert(numSamples <= wetBuffer.getNumSamples());
    const auto driveGain = juce::jmap(drive, 0.f, 12.f, 1.0f, 10.f);
    const auto compensation = referenceLevel / saturate(driveGain * referenceLevel, currentType);
    const auto driveGainStep = (driveGain - lastDriveGain) / static_cast<float>(numSamples);
    const auto compensationStep = (compensation - lastCompensation) / static_cast<float>(numSamples);

    for (int ch = 0; ch < numChannels; ++ch)
    {
        const float* drySamples = buffer.getWritePointer(ch);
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
        {
            const auto rampedDriveGain = lastDriveGain + driveGainStep * static_cast<float>(i);
            const auto rampedCompensation = lastCompensation + compensationStep * static_cast<float>(i);
            wetSamples[i] = saturate(wetSamples[i] * rampedDriveGain, currentType) * rampedCompensation;
        }
        postFilters[static_cast<size_t>(ch)].process(wetCtx);
    }
    lastDriveGain = driveGain;
    lastCompensation = compensation;

    float dryBlockMeanSquare {0.f};
    float wetBlockMeanSquare {0.f};
    for (int ch = 0; ch < numChannels; ++ch)
    {
        const auto dryRMS = buffer.getRMSLevel(ch, 0, numSamples);
        const auto wetRMS = wetBuffer.getRMSLevel(ch, 0, numSamples);
        dryBlockMeanSquare += dryRMS * dryRMS;
        wetBlockMeanSquare += wetRMS * wetRMS;
    }
    dryBlockMeanSquare /= static_cast<float>(numChannels);
    wetBlockMeanSquare /= static_cast<float>(numChannels);

    // Follow both levels over ~300 ms, whatever the block size
    const float coeff = std::exp(-static_cast<float>(numSamples) / (rmsTimeSeconds * static_cast<float>(sampleRate)));
    dryMeanSquare = coeff * dryMeanSquare + (1.0f - coeff) * dryBlockMeanSquare;
    wetMeanSquare = coeff * wetMeanSquare + (1.0f - coeff) * wetBlockMeanSquare;

    // Gain that brings the wet back to the dry level; in silence, hold the last gain
    if (dryMeanSquare > silenceThreshold && wetMeanSquare > 0.0f)
        autoGain.setTargetValue(juce::jlimit(1.0f / maxAutoGain, maxAutoGain,
                                             std::sqrt(dryMeanSquare / wetMeanSquare)));

    // Dry/wet mix, with the auto-gain on the wet path
    auto* const* dryChannels = buffer.getArrayOfWritePointers();
    auto* const* wetChannels = wetBuffer.getArrayOfReadPointers();
    smoothedMix.setTargetValue(mix);

    for (int i = 0; i < numSamples; ++i)
    {
        const auto currentMix = smoothedMix.getNextValue();
        const float wetGain = autoGain.getNextValue() * currentMix;
        for (int ch = 0; ch < numChannels; ++ch)
            dryChannels[ch][i] = dryChannels[ch][i] * (1.0f - currentMix) + wetChannels[ch][i] * wetGain;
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