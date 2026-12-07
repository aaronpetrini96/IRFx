//
// Created by Aaron Petrini on 06/12/2026.
//

#pragma once
#include <juce_dsp/juce_dsp.h>

class ToneStackEQ
{
public:
    ToneStackEQ() = default;
    struct Settings
    {
        float lowGainDb = 0.f;
        float midGainDb = 0.f;
        float highGainDb = 0.f;
        float midFreqHz = 750.f;
    };

    void prepare(const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        auto monoSpec = spec;
        monoSpec.numChannels = 1;
        for (auto& chain : monoChains)
            chain.prepare(monoSpec);
        reset();
    }

    void reset()
    {
        for (auto& chain : monoChains)
            chain.reset();
    }

    void setSettings(const Settings& settings)
    {
        using Coefficients = juce::dsp::IIR::ArrayCoefficients<float>;
        const auto lowShelf = Coefficients::makeLowShelf(sampleRate, lowShelfCutOffFrequency, lowShelfResonance, juce::Decibels::decibelsToGain(settings.lowGainDb));
        const auto midPeak = Coefficients::makePeakFilter(sampleRate, settings.midFreqHz, peakFilterResonance, juce::Decibels::decibelsToGain(settings.midGainDb));
        const auto highShelf = Coefficients::makeHighShelf(sampleRate, highShelfCutOffFrequency, highShelfResonance, juce::Decibels::decibelsToGain(settings.highGainDb));

        for (auto& chain : monoChains)
        {
            *chain.get<0>().coefficients = lowShelf;
            *chain.get<1>().coefficients = midPeak;
            *chain.get<2>().coefficients = highShelf;
        }
    }

    void process(juce::AudioBuffer<float>& buffer)
    {
        juce::dsp::AudioBlock<float> block(buffer);
        jassert(block.getNumChannels() <= monoChains.size());
        for (size_t ch {0}; ch < block.getNumChannels(); ++ch)
        {
            auto channelBlock = block.getSingleChannelBlock(ch);
            juce::dsp::ProcessContextReplacing<float> context(channelBlock);
            monoChains[ch].process(context);
        }
    }

private:
    using Filter = juce::dsp::IIR::Filter<float>;
    using MonoChain = juce::dsp::ProcessorChain<Filter, Filter, Filter>;   // low shelf, mid peak, high shelf
    std::array<MonoChain, 2> monoChains;
    double sampleRate {44100.0};

    //Fixed params
    const float lowShelfCutOffFrequency {110.f};
    const float lowShelfResonance {0.707f};
    const float highShelfResonance {0.707f};
    const float highShelfCutOffFrequency {4500.f};
    const float peakFilterResonance {1.f};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ToneStackEQ)
};