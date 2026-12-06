/*
  ==============================================================================

    DelayProcessor.cpp
    Created: 14 Jul 2025 8:06:22pm
    Author:  Aaron Petrini

  ==============================================================================
*/

#include "DelayProcessor.h"

DelayProcessor::DelayProcessor()
{
}

void DelayProcessor::prepare(double newSampleRate, int samplesPerBlock, int numChannels)
{
    sampleRate = newSampleRate;
    const int maxDelaySamples = static_cast<int>(sampleRate * 4.0); // up to 4 sec delay
    delayBuffer.setSize(2, maxDelaySamples); // Stereo buffer for ping-pong
    smoothedDelaySamples.reset(sampleRate, 0.3);   // 300 ms glide on time changes
    for (const auto s : {&smoothedFeedback, &smoothedMix})
    {
        s->reset(sampleRate, 0.05);
    }
    reset();
}

void DelayProcessor::reset()
{
    delayBuffer.clear();
    writePosition = 0;
    prevFilteredL = 0.f;
    prevFilteredR = 0.f;
    smoothedDelaySamples.setCurrentAndTargetValue(getDelayInSamples());
    smoothedFeedback.setCurrentAndTargetValue(settings.feedback);
    smoothedMix.setCurrentAndTargetValue(settings.mix);
}

float DelayProcessor::getDelayInSamples() const
{
    if (settings.sync)
    {
        // Calculate beat duration
        double beatTimeSec = 60.0 / static_cast<double>(settings.bpm);
        double delayTimeSec = beatTimeSec;

        switch (settings.subdivision)
        {
            case 0: delayTimeSec = beatTimeSec * 4.0; break;          // 1/1
            case 1: delayTimeSec = beatTimeSec * 2.0; break;          // 1/2
            case 2: delayTimeSec = beatTimeSec * 1.0; break;          // 1/4
            case 3: delayTimeSec = beatTimeSec * 0.5; break;          // 1/8
            case 4: delayTimeSec = beatTimeSec * 0.25; break;         // 1/16
            case 5: delayTimeSec = beatTimeSec * 1.5; break;          // dotted 1/4
            case 6: delayTimeSec = beatTimeSec * (2.0 / 3.0); break;  // triplet 1/4
            case 7: delayTimeSec = beatTimeSec * 0.125; break;           // 1/32
            default: delayTimeSec = beatTimeSec * 1.0; break;         // default to 1/4
        }

        float delaySamples = static_cast<float>(delayTimeSec * sampleRate);
        return juce::jlimit(1.0f, static_cast<float>(delayBuffer.getNumSamples()) - 1.0f, delaySamples);
    }
    else
    {
        float delaySamples = settings.timeMs / 1000.0f * static_cast<float>(sampleRate);
        return juce::jlimit(1.0f, static_cast<float>(delayBuffer.getNumSamples()) - 1.0f, delaySamples);
    }
}

void DelayProcessor::process(juce::AudioBuffer<float>& buffer, int numSamples)
{
    int bufferSize = delayBuffer.getNumSamples();

    auto* leftDelayData = delayBuffer.getWritePointer(0);
    auto* rightDelayData = delayBuffer.getWritePointer(1);
    
    auto* leftChannelData = buffer.getWritePointer(0);
    auto* rightChannelData = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : nullptr;


    const float filterCoeff = 0.2f;  // Adjust for tone darkness

    int localWritePos = writePosition;
    
    auto* readL = buffer.getReadPointer(0);
    auto* readR = buffer.getReadPointer(1);

    for (int i = 0; i < numSamples; ++i)
    {
        const auto mix = smoothedMix.getNextValue();
        const auto feedback = smoothedFeedback.getNextValue();
        const auto delaySamples = smoothedDelaySamples.getNextValue();

        const auto delayInt = static_cast<int>(delaySamples);
        const auto frac = delaySamples - static_cast<float>(delayInt);
        const int readPosA = (localWritePos + bufferSize - delayInt) % bufferSize;
        const int readPosB = (readPosA + bufferSize - 1) % bufferSize;

        float delayedL = leftDelayData[readPosA]  + frac * (leftDelayData[readPosB]  - leftDelayData[readPosA]);
        float delayedR = rightDelayData[readPosA] + frac * (rightDelayData[readPosB] - rightDelayData[readPosA]);

        if (settings.mode == Mode::Tape)
        {
            // Stronger low-pass filtering on delayed signals
            prevFilteredL = (1.0f - filterCoeff) * prevFilteredL + filterCoeff * delayedL;
            prevFilteredR = (1.0f - filterCoeff) * prevFilteredR + filterCoeff * delayedR;

            // Saturate delayed signals for analog tape warmth
            delayedL = std::tanh(prevFilteredL * 1.5f);
            delayedR = std::tanh(prevFilteredR * 1.5f);
        }

        float inputSampleL = readL[i];
        float inputSampleR = readR[i];

        float dryL = inputSampleL * (1.0f - mix);
        float dryR = inputSampleR * (1.0f - mix);

        float wetL = 0.0f;
        float wetR = 0.0f;

        if (settings.mono)
        {
            // Mono delay: average inputs, write same feedback to both delay buffers
            float monoInput = 0.5f * (inputSampleL + inputSampleR);
            float monoDelayed = delayedL; // Use left delay buffer for mono output

            wetL = monoDelayed * mix;
            wetR = monoDelayed * mix;

            // Saturate feedback if tape mode
            float feedbackSample = monoInput + monoDelayed * feedback;
            if (settings.mode == Mode::Tape)
                feedbackSample = std::tanh(feedbackSample * 1.5f);

            leftDelayData[localWritePos] = feedbackSample;
            rightDelayData[localWritePos] = feedbackSample;
        }
        else
        {
            wetL = delayedR * mix * 0.707f;
            wetR = delayedL * mix * 0.707f;

            const float monoInput = 0.5f * (inputSampleL + inputSampleR);
            float feedbackSampleL = delayedR * feedback;
            float feedbackSampleR = monoInput + delayedL * feedback;

            if (settings.mode == Mode::Tape)
            {
                feedbackSampleL = std::tanh(feedbackSampleL * 1.5f);
                feedbackSampleR = std::tanh(feedbackSampleR * 1.5f);
            }

            leftDelayData[localWritePos] = feedbackSampleL;
            rightDelayData[localWritePos] = feedbackSampleR;
        }

        leftChannelData[i] = dryL + wetL;
        if (rightChannelData)
            rightChannelData[i] = dryR + wetR;
        
        localWritePos = (localWritePos + 1) % bufferSize;
    }

    writePosition = (writePosition + numSamples) % bufferSize;
}

void DelayProcessor::setSettings(const Settings &newSettings)
{
    settings = newSettings;
    settings.feedback = juce::jlimit(0.f, 0.99f, settings.feedback);
    settings.mix = juce::jlimit(0.f, 1.f, settings.mix);
    settings.bpm = juce::jmax(1.f, settings.bpm);
    smoothedFeedback.setTargetValue(settings.feedback);
    smoothedMix.setTargetValue(settings.mix);
    smoothedDelaySamples.setTargetValue(getDelayInSamples());
}

