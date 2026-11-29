//
// Created by Aaron Petrini on 29/11/2026.
//

#pragma once
#include <juce_dsp/juce_dsp.h>

class IRLoader
{
public:
    IRLoader() = default;

    void prepare(const juce::dsp::ProcessSpec& spec)
    {
        convolution.reset();
        submitPendingIR();
        convolution.prepare(spec);
    }

    void load(const juce::File& irFile)
    {
        const juce::SpinLock::ScopedLockType lock(irRequestLock);
        if (! loaded)
            needsReset = true;

        pendingIRFile = irFile;
        hasPendingIR = true;
        loaded = true;
    }

    void unload()
    {
        const juce::SpinLock::ScopedLockType lock(irRequestLock);
        hasPendingIR = false;
        loaded = false;
    }
    bool isLoaded() const { return loaded; }

    void setMuted(bool shouldBeMuted)
    {
        if (muted && ! shouldBeMuted)
            needsReset = true;
        muted = shouldBeMuted;
    }
    bool isMuted() const { return muted; }

    void process(juce::AudioBuffer<float>& buffer)
    {
        submitPendingIR();
        if (needsReset.exchange(false))
            convolution.reset();
        juce::dsp::AudioBlock<float> block(buffer);
        convolution.process(juce::dsp::ProcessContextReplacing<float>(block));
    }

private:
    void submitPendingIR()
    {
        const juce::SpinLock::ScopedTryLockType lock(irRequestLock);
        if (! lock.isLocked() || ! hasPendingIR)
            return;

        convolution.loadImpulseResponse(pendingIRFile,
                                        juce::dsp::Convolution::Stereo::yes,
                                        juce::dsp::Convolution::Trim::yes,
                                        0,
                                        juce::dsp::Convolution::Normalise::yes);
        hasPendingIR = false;
    }

    juce::SpinLock irRequestLock;
    juce::File pendingIRFile;
    bool hasPendingIR {false};
    juce::dsp::Convolution convolution;
    std::atomic<bool> loaded { false }, muted { false }, needsReset { false };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(IRLoader)
};
