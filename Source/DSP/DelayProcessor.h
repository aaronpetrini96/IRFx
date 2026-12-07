/*
  ==============================================================================

    DelayProcessor.h
    Created: 14 Jul 2025 8:06:22pm
    Author:  Aaron Petrini

  ==============================================================================
*/

#pragma once
#include <JuceHeader.h>

class DelayProcessor
{
public:
    enum class Mode { Digital, Tape };

    struct Settings
    {
        float timeMs = 500.f;
        float feedback = 0.5f;
        float mix = 0.5f;
        Mode mode = Mode::Digital;
        bool sync = false;
        float bpm = 120.f;
        int subdivision = 2; // 1/4 note
        bool mono = false;
    };

    void prepare(double sampleRate);
    void reset();
    void process(juce::AudioBuffer<float>& buffer, int numSamples);
    void setSettings(const Settings& newSettings);

private:
    juce::AudioBuffer<float> delayBuffer;
    int writePosition = 0;

    Settings settings;

    double sampleRate = 44100.0;
    float prevFilteredL = 0.0f;
    float prevFilteredR = 0.0f;
    float tapeFilterCoeff {0.2f};
    static constexpr float tapeFilterCutoffFreq {2500.f};p

    float getDelayInSamples() const;
    juce::SmoothedValue<float> smoothedDelaySamples;
    juce::SmoothedValue<float> smoothedFeedback;
    juce::SmoothedValue<float> smoothedMix;
};

