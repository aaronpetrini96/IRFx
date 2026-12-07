//
// Created by Aaron Petrini on 06/12/2026.
//

#pragma once
#include <juce_dsp/juce_dsp.h>

class IRCutFilters
{
public:
    IRCutFilters() = default;
    struct Settings
    {
        float lowCutHz = 20.f;
        float highCutHz = 20000.f;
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
        const auto maxHighCutHz = static_cast<float>(sampleRate * maxCutRatioOfSampleRate);
        const auto lowCut = Coefficients::makeHighPass(sampleRate, settings.lowCutHz);
        const auto highCut = Coefficients::makeLowPass(sampleRate, juce::jmin(settings.highCutHz, maxHighCutHz));

        for (auto& chain : monoChains)
        {
            *chain.get<0>().coefficients = lowCut;
            *chain.get<1>().coefficients = highCut;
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
    using MonoChain = juce::dsp::ProcessorChain<Filter, Filter>;   // low cut, high cut
    std::array<MonoChain, 2> monoChains;
    double sampleRate {44100.0};

    //Fixed params
    const double maxCutRatioOfSampleRate {0.45};   // keeps the high cut below Nyquist (0.5)
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(IRCutFilters)
};
