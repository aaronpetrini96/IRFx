/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin processor.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "ParamNames.h"
#include "DSP/Saturation.h"
#include "DSP/DelayProcessor.h"
#include "Utils/EqualPowerPan.h"
#include "DSP/IRLoader.h"
#include "DSP/IRCutFilters.h"
#include "DSP/ToneStackEQ.h"
#include "Utils/AASmoothedCrossFade.h"

//==============================================================================
/**
*/
class IRFxAudioProcessor  : public juce::AudioProcessor
{
    public:
    //==============================================================================
    IRFxAudioProcessor();
    ~IRFxAudioProcessor() override;
    
    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    
#ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
#endif
    
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    
    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;
    
    //==============================================================================
    const juce::String getName() const override;
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;
    
    //==============================================================================
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;
    
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;
    
    //====================== DSP FUNCTIONS ======================
    
    void loadIR1(const juce::File&);
    void loadIR2(const juce::File&);
    
    void updateParams();
    
    void savePreset(const juce::File& file);
    void loadPreset(const juce::File& file);
    void setCurrentPresetName(const juce::String& name) {currentPresetName = name;}
    juce::String getCurrentPresetName() const {return currentPresetName;}
    
    //==============================================================================
    //======================= PARAMETER LAYOUT =======================
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    juce::AudioProcessorValueTreeState apvts {*this, nullptr, "Parameters", createParameterLayout()};
    
    //======================= PARAMETERS PTRS =======================
    //IR MODULE
    juce::AudioParameterFloat* lowCutFreqParam {nullptr};
    juce::AudioParameterFloat* highCutFreqParam {nullptr};
    juce::AudioParameterFloat* ir1LevelParam {nullptr};
    juce::AudioParameterFloat* ir2LevelParam {nullptr};
    juce::AudioParameterFloat* ir1PanParam {nullptr};
    juce::AudioParameterFloat* ir2PanParam {nullptr};
    juce::AudioParameterBool* ir1MuteParam {nullptr};
    juce::AudioParameterBool* ir2MuteParam {nullptr};
    juce::AudioParameterBool* irLoaderBypassParam {nullptr};
    //TONE STACK
    juce::AudioParameterFloat* lowEQGainParam {nullptr};
    juce::AudioParameterFloat* midEQGainParam {nullptr};
    juce::AudioParameterFloat* midEQFreqParam {nullptr};
    juce::AudioParameterFloat* highEQGainParam {nullptr};
    juce::AudioParameterBool* eqBypassParam {nullptr};
    //SATURATION
    juce::AudioParameterFloat* saturationDriveParam {nullptr};
    juce::AudioParameterFloat* saturationMixParam {nullptr};
    juce::AudioParameterBool* saturationBypassParam {nullptr};
    juce::AudioParameterChoice* saturationModeParam {nullptr};
    //DELAY
    juce::AudioParameterFloat* delayMixParam {nullptr};
    juce::AudioParameterFloat* delayFeedbackParam {nullptr};
    juce::AudioParameterFloat* delayTimeParam {nullptr};
    juce::AudioParameterChoice* delayModeParam {nullptr};
    juce::AudioParameterBool* delaySyncParam {nullptr};
    juce::AudioParameterChoice* delayNoteParam {nullptr};
    juce::AudioParameterBool* delayBypassParam{nullptr};
    //IN-OUT GAIN
    juce::AudioParameterFloat* inputGainParam {nullptr};
    juce::AudioParameterFloat* outputGainParam {nullptr};
    //PLUGIN GENERAL PARAMS
    juce::AudioParameterBool* pluginBypassParam {nullptr};
    juce::AudioParameterChoice* outputMonoStereoParam {nullptr};
    
    //======================= SMOOTHED PARAMS =======================
    juce::SmoothedValue<float>
    lowCutFreqParamSmoother, highCutFreqParamSmoother,
    ir1LevelParamSmoother, ir2LevelParamSmoother,
    ir1PanParamSmoother, ir2PanParamSmoother,
    lowEQGainParamSmoother, midEQGainParamSmoother, midEQFreqParamSmoother, highEQGainParamSmoother,
    saturationDriveParamSmoother, saturationMixParamSmoother,
    inputGainParamSmoother, outputGainParamSmoother;
    //=======================
    
    juce::dsp::ProcessSpec spec;
    IRLoader irLoader1, irLoader2;
    juce::File irFile1ToLoad, irFile2ToLoad;
    
    std::atomic<bool> clipFlagIn { false };
    std::atomic<bool> clipFlagOut { false };
    std::atomic<float> inputLevelLeft { 0.f }, inputLevelRight { 0.f };
    std::atomic<float> outputLevelLeft { 0.f }, outputLevelRight { 0.f };
    juce::String currentPresetName;

private:
    void restoreIRsFromState();
    void processIRLoader(juce::AudioBuffer<float>& buffer, bool outputIsStereo);
    void processSaturation(juce::AudioBuffer<float>& buffer);
    void processDelay(juce::AudioBuffer<float>& buffer, bool outputIsStereo);

    IRCutFilters irCutFilters;
    ToneStackEQ toneStackInstance;
    Saturation saturationInstance;
    DelayProcessor delayInstance;

    AASmoothedCrossFade pluginBypassFade, irLoaderFade, toneStackBypassFade, saturationBypassFade, delayBypassFade;
    juce::AudioBuffer<float> dryBuffer;
    juce::AudioBuffer<float> pluginDryBuffer;
    juce::AudioBuffer<float> tempBuffer;

    juce::dsp::Gain<float> inputGain, outputGain;
    juce::dsp::Gain<float> ir1Gain, ir2Gain, irMakeupGain;
    juce::dsp::Gain<float> gain;

    const double smoothingTime {0.05};
    float mixIR1, mixIR2;
    float lastIR1Pan {0.f}, lastIR2Pan {0.f};
    template<typename T, typename U>
    void applyGain(T& buffer, U& gain)
    {
        auto block = juce::dsp::AudioBlock<float>(buffer);
        auto ctx = juce::dsp::ProcessContextReplacing<float>(block);
        gain.process(ctx);
    }

    template<typename ResetFunction, typename ProcessFunction>
    void processWithBypassFade(AASmoothedCrossFade& bypassFade, bool isBypassed, juce::AudioBuffer<float>& buffer,
                               juce::AudioBuffer<float>& dryCopy, ResetFunction&& resetSection, ProcessFunction&& processSection)
    {
        isBypassed ? bypassFade.fadeToSignalA() : bypassFade.fadeToSignalB();
        if (! bypassFade.isFading())
        {
            if (! isBypassed)
                processSection();
            return;
        }

        dryCopy.makeCopyOf(buffer, true);
        processSection();
        bypassFade.process(dryCopy.getArrayOfReadPointers(), buffer.getArrayOfWritePointers(),
                           buffer.getNumChannels(), buffer.getNumSamples());
        if (isBypassed && ! bypassFade.isFading())
            resetSection();
    }

//  ======== PARAMETERS FUNCTIONS ========
    template <typename ParamType>
    ParamType* getParam(const juce::String& paramID)
    {
        auto* param = dynamic_cast<ParamType*>(apvts.getParameter(paramID));
        jassert(param != nullptr);
        return param;
    }

    std::vector<std::pair<juce::AudioParameterFloat*, juce::SmoothedValue<float>*>> smootherBindings;
    
    enum class SmootherUpdateMode
    {
        initialize,
        liveInRealTime
    };
    
    void updateSmootherFromParams(int numSamplesToSkip, SmootherUpdateMode init);
    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (IRFxAudioProcessor)
};
