/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin processor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
IRFxAudioProcessor::IRFxAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
     : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                       )
#endif
{

//============ PARAMETERS ============
//        IR LOADER
    irLoaderBypassParam = getParam<juce::AudioParameterBool>(ParamNames::getIRBypassNames().id);
    lowCutFreqParam = getParam<juce::AudioParameterFloat>(ParamNames::getIRLowCutNames().id);
    highCutFreqParam = getParam<juce::AudioParameterFloat>(ParamNames::getIRHighCutNames().id);
    ir1LevelParam = getParam<juce::AudioParameterFloat>(ParamNames::getIR1LevelNames().id);
    ir2LevelParam = getParam<juce::AudioParameterFloat>(ParamNames::getIR2LevelNames().id);
    ir1PanParam = getParam<juce::AudioParameterFloat>(ParamNames::getIR1PanNames().id);
    ir2PanParam = getParam<juce::AudioParameterFloat>(ParamNames::getIR2PanNames().id);
    ir1MuteParam = getParam<juce::AudioParameterBool>(ParamNames::getIR1MuteNames().id);
    ir2MuteParam = getParam<juce::AudioParameterBool>(ParamNames::getIR2MuteNames().id);

//        TONE STACK
    eqBypassParam = getParam<juce::AudioParameterBool>(ParamNames::getEQBypassNames().id);
    lowEQGainParam = getParam<juce::AudioParameterFloat>(ParamNames::getEQLowGainNames().id);
    midEQGainParam = getParam<juce::AudioParameterFloat>(ParamNames::getEQMidGainNames().id);
    midEQFreqParam = getParam<juce::AudioParameterFloat>(ParamNames::getEQMidFreqNames().id);
    highEQGainParam = getParam<juce::AudioParameterFloat>(ParamNames::getEQHighGainNames().id);

//        SATURATION
    saturationBypassParam = getParam<juce::AudioParameterBool>(ParamNames::getDistBypassNames().id);
    saturationDriveParam = getParam<juce::AudioParameterFloat>(ParamNames::getDistDriveNames().id);
    saturationMixParam = getParam<juce::AudioParameterFloat>(ParamNames::getDistMixNames().id);
    saturationModeParam = getParam<juce::AudioParameterChoice>(ParamNames::getDistModeNames().id);

//        DELAY
    delayBypassParam = getParam<juce::AudioParameterBool>(ParamNames::getDelayBypassNames().id);
    delayMixParam = getParam<juce::AudioParameterFloat>(ParamNames::getDelayMixNames().id);
    delayFeedbackParam = getParam<juce::AudioParameterFloat>(ParamNames::getDelayFeedbackNames().id);
    delayTimeParam = getParam<juce::AudioParameterFloat>(ParamNames::getDelayTimeNames().id);
    delayModeParam = getParam<juce::AudioParameterChoice>(ParamNames::getDelayModeNames().id);
    delaySyncParam = getParam<juce::AudioParameterBool>(ParamNames::getDelaySyncNames().id);
    delayNoteParam = getParam<juce::AudioParameterChoice>(ParamNames::getDelayNoteNames().id);

//        IN-OUT GAIN
    inputGainParam = getParam<juce::AudioParameterFloat>(ParamNames::getInGainNames().id);
    outputGainParam = getParam<juce::AudioParameterFloat>(ParamNames::getOutGainNames().id);

//        GENERAL
    pluginBypassParam = getParam<juce::AudioParameterBool>(ParamNames::getGeneralBypassNames().id);
    outputMonoStereoParam = getParam<juce::AudioParameterChoice>(ParamNames::getOutputMonoStereoNames().id);

    smootherBindings =
    {
        {lowCutFreqParam, &lowCutFreqParamSmoother},
        {highCutFreqParam, &highCutFreqParamSmoother},
        {ir1LevelParam, &ir1LevelParamSmoother},
        {ir2LevelParam, &ir2LevelParamSmoother},
        {ir1PanParam, &ir1PanParamSmoother},
        {ir2PanParam, &ir2PanParamSmoother},
        {lowEQGainParam, &lowEQGainParamSmoother},
        {midEQGainParam, &midEQGainParamSmoother},
        {midEQFreqParam, &midEQFreqParamSmoother},
        {highEQGainParam, &highEQGainParamSmoother},
        {saturationDriveParam, &saturationDriveParamSmoother},
        {saturationMixParam, &saturationMixParamSmoother},
        {delayMixParam, &delayMixParamSmoother},
        {delayFeedbackParam, &delayFeedbackParamSmoother},
        {delayTimeParam, &delayTimeParamSmoother},
        {inputGainParam, &inputGainParamSmoother},
        {outputGainParam, &outputGainParamSmoother},
    };
    
}

IRFxAudioProcessor::~IRFxAudioProcessor()
{
}

//==============================================================================
const juce::String IRFxAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool IRFxAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool IRFxAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool IRFxAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double IRFxAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int IRFxAudioProcessor::getNumPrograms()
{
    return 1;   // NB: some hosts don't cope very well if you tell them there are 0 programs,
                // so this should be at least 1, even if you're not really implementing programs.
}

int IRFxAudioProcessor::getCurrentProgram()
{
    return 0;
}

void IRFxAudioProcessor::setCurrentProgram (int index)
{
}

const juce::String IRFxAudioProcessor::getProgramName (int index)
{
    return {};
}

void IRFxAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
}
//==============================================================================

juce::AudioProcessorValueTreeState::ParameterLayout IRFxAudioProcessor::createParameterLayout()
{
    std::vector <std::unique_ptr<juce::RangedAudioParameter>> params;
    const int versionHint = 1;
    
//    IR Loader
    auto names = ParamNames::getIRBypassNames();
    params.emplace_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID(names.id, versionHint), names.name, false));
    names = ParamNames::getIRLowCutNames();
    params.emplace_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(names.id, versionHint), names.name, juce::NormalisableRange<float>(20.f, 1000.f, 1.f, 0.8f), 20.f));
    names = ParamNames::getIRHighCutNames();
    params.emplace_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(names.id, versionHint), names.name, juce::NormalisableRange<float>(1000.f, 20000.f, 1.f, 1.f), 20000.f));
    names = ParamNames::getIR1LevelNames();
    params.emplace_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(names.id, versionHint), names.name, juce::NormalisableRange<float>(-60.f, 0.f, 0.1f, 1.f), 0.f));
    names = ParamNames::getIR2LevelNames();
    params.emplace_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(names.id, versionHint), names.name, juce::NormalisableRange<float>(-60.f, 0.f, 0.1f, 1.f), 0.f));
    names = ParamNames::getIR1PanNames();
    params.emplace_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(names.id, versionHint), names.name, juce::NormalisableRange<float>(-100.f, 100.f, 1.f, 1.f), 0.f));
    names = ParamNames::getIR2PanNames();
    params.emplace_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(names.id, versionHint), names.name, juce::NormalisableRange<float>(-100.f, 100.f, 1.f, 1.f), 0.f));
    names = ParamNames::getIR1MuteNames();
    params.emplace_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID(names.id, versionHint), names.name, false));
    names = ParamNames::getIR2MuteNames();
    params.emplace_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID(names.id, versionHint), names.name, false));
    
//   EQ
    names = ParamNames::getEQBypassNames();
    params.emplace_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID(names.id, versionHint), names.name, false));
    names = ParamNames::getEQLowGainNames();
    params.emplace_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(names.id, versionHint), names.name, juce::NormalisableRange<float>(-12.f, 12.f, 0.1f, 1.f), 0.f));
    names = ParamNames::getEQMidGainNames();
    params.emplace_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(names.id, versionHint), names.name, juce::NormalisableRange<float>(-12.f, 12.f, 0.1f, 1.f), 0.f));
    names = ParamNames::getEQMidFreqNames();
    params.emplace_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(names.id, versionHint), names.name, juce::NormalisableRange<float>(250.f, 5000.f, 1.f, 1.f), 550.f));
    names = ParamNames::getEQHighGainNames();
    params.emplace_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(names.id, versionHint), names.name, juce::NormalisableRange<float>(-12.f, 12.f, 0.1f, 1.f), 0.f));
    
//   DIST
    names = ParamNames::getDistBypassNames();
    params.emplace_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID(names.id, versionHint), names.name, false));
    names = ParamNames::getDistDriveNames();
    params.emplace_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(names.id, versionHint), names.name, juce::NormalisableRange<float>(0.f, 12.f, 0.1f, 1.f), 6.f));
    names = ParamNames::getDistMixNames();
    params.emplace_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(names.id, versionHint), names.name, juce::NormalisableRange<float>(0.f, 100.f, 1.f, 1.f), 0.f));
    names = ParamNames::getDistModeNames();
    juce::StringArray choices;
    choices.add("Neve");
    choices.add("SSL");
    choices.add("API");
    params.emplace_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID(names.id, versionHint), names.name, choices, 0));
    
//   DELAY
    names = ParamNames::getDelayBypassNames();
    params.emplace_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID(names.id, versionHint), names.name, false));
    names = ParamNames::getDelayMixNames();
    params.emplace_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(names.id, versionHint), names.name, juce::NormalisableRange<float>(0.f, 100.f, 1.f, 1.f), 0.f));
    names = ParamNames::getDelayFeedbackNames();
    params.emplace_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(names.id, versionHint), names.name, juce::NormalisableRange<float>(0.f, 100.f, 1.f, 1.f), 30.f));
    names = ParamNames::getDelayTimeNames();
    params.emplace_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(names.id, versionHint), names.name, juce::NormalisableRange<float>(1.f, 2000.f, 1.f, 0.5f), 375.f));
    names = ParamNames::getDelayModeNames();
    juce::StringArray delayModes;
    delayModes.add("Digital");
    delayModes.add("Tape");
    params.emplace_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID(names.id, versionHint), names.name, delayModes, 0));
    names = ParamNames::getDelaySyncNames();
    params.emplace_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID(names.id, versionHint), names.name, false));
    names = ParamNames::getDelayNoteNames();
    juce::StringArray subdivisionArray { "1/1", "1/2", "1/4", "1/8", "1/16", "1/4 Dotted", "1/4 Triplet", "1/32"};
    params.emplace_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID(names.id, versionHint), names.name, subdivisionArray, 2));

    
//   IN-OUT GAIN
    names = ParamNames::getInGainNames();
    params.emplace_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(names.id, versionHint), names.name, juce::NormalisableRange<float>(-60.f, 12.f, 0.1f, 1.f), 0.f));
    names = ParamNames::getOutGainNames();
    params.emplace_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(names.id, versionHint), names.name, juce::NormalisableRange<float>(-60.f, 12.f, 0.1f, 1.f), 0.f));
    
    
//   PLUGIN BYPASS
    names = ParamNames::getGeneralBypassNames();
    params.emplace_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID(names.id, versionHint), names.name, false));
    
//    PLUGIN OUTPUT
    names = ParamNames::getOutputMonoStereoNames();
    juce::StringArray outputMonoStereoArray {"Mono", "Stereo"};
    params.emplace_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID(names.id, versionHint), names.name, outputMonoStereoArray, 1));
    

    return {params.begin(), params.end()};
}

void IRFxAudioProcessor::updateParams()
{
    auto sampleRate = getSampleRate();
    using ArrayCoefficients = juce::dsp::IIR::ArrayCoefficients<float>;
    
//    IR LOADER
    auto lowCutCoefficients = ArrayCoefficients::makeHighPass(sampleRate, lowCutFreqParamSmoother.getCurrentValue());
    auto highCutCoefficients = ArrayCoefficients::makeLowPass(sampleRate, highCutFreqParamSmoother.getCurrentValue());

    for (auto& chain : irEQMonoChainArray)
    {
        auto& lowCut = chain.template get<0>();
        auto& highCut = chain.template get<1>();
        
        *lowCut.coefficients = lowCutCoefficients;
        *highCut.coefficients = highCutCoefficients;
    }
    
//    EQ STACK
    lowShelfGain = juce::Decibels::decibelsToGain(lowEQGainParamSmoother.getCurrentValue());
    midPeakGain = juce::Decibels::decibelsToGain(midEQGainParamSmoother.getCurrentValue());
    midPeakFreq = midEQFreqParamSmoother.getCurrentValue();
    highShelfGain = juce::Decibels::decibelsToGain(highEQGainParamSmoother.getCurrentValue());
    
    auto lowEQCoefficients = ArrayCoefficients::makeLowShelf(sampleRate, 110.f, 0.707f, lowShelfGain);
    
    auto midEQCoefficients = ArrayCoefficients::makePeakFilter(sampleRate, midPeakFreq, 1.f, midPeakGain);
    auto highEQCoefficients = ArrayCoefficients::makeHighShelf(sampleRate, 4500.f, 0.707f, highShelfGain);
    
    for (auto& chain : toneStackMonoChainAray)
    {
        auto& lowShelf = chain.template get<0>();
        auto& midPeak = chain.template get<1>();
        auto& highShelf = chain.template get<2>();
        
        *lowShelf.coefficients = lowEQCoefficients;
        *midPeak.coefficients = midEQCoefficients;
        *highShelf.coefficients = highEQCoefficients;
    }
}
//==============================================================================
//==============================================================================
void IRFxAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    spec.maximumBlockSize = samplesPerBlock;
    spec.sampleRate = sampleRate;
    spec.numChannels = getTotalNumOutputChannels();
    
    outputIsStereo = outputMonoStereoParam->getIndex() == 1;
    
    irLoader1.prepare(spec);
    irLoader2.prepare(spec);
    
    spec.numChannels = getTotalNumOutputChannels();
    inputGain.prepare(spec);
    inputGain.setRampDurationSeconds(0.05);
    outputGain.prepare(spec);
    outputGain.setRampDurationSeconds(0.05);
    
    gain.prepare(spec);
    gain.setGainDecibels(-12.f);
    
    juce::dsp::ProcessSpec monoSpec = spec;
    monoSpec.numChannels = 1;  // IMPORTANT: mono
    
    for (int i = 0; i < getTotalNumOutputChannels(); ++i)
    {
        irEQMonoChainArray[i].reset();
        irEQMonoChainArray[i].prepare(monoSpec);
        toneStackMonoChainAray[i].reset();
        toneStackMonoChainAray[i].prepare(monoSpec);
    }
 
    saturationInstance.prepare(spec);
    
    delayInstance.prepare(sampleRate, samplesPerBlock, getTotalNumOutputChannels());
    
    tempBuffer.setSize(getTotalNumOutputChannels(), samplesPerBlock);

    for (auto [param, smoother] : smootherBindings)
        smoother->reset(sampleRate, 0.05);
    
    updateSmootherFromParams(1, SmootherUpdateMode::initialize);
    updateParams();
}

void IRFxAudioProcessor::updateSmootherFromParams(int numSamplesToSkip, SmootherUpdateMode init)
{
    for (auto [param, smoother] : smootherBindings)
    {
        if (init == SmootherUpdateMode::initialize)
            smoother->setCurrentAndTargetValue(param->get());
        else
            smoother->setTargetValue(param->get());
        
        smoother->skip(numSamplesToSkip);
    }
}

void IRFxAudioProcessor::releaseResources()
{
    // When playback stops, you can use this as an opportunity to free up any
    // spare memory, etc.
}

bool IRFxAudioProcessor::isBusesLayoutSupported(const BusesLayout &layouts) const
{
    const auto mono = juce::AudioChannelSet::mono();
    const auto stereo = juce::AudioChannelSet::stereo();
    const auto mainIn = layouts.getMainInputChannelSet();
    const auto mainOut = layouts.getMainOutputChannelSet();
    
//    if (mainIn == mono && mainOut == mono) {return true;}
    if (mainIn == mono && mainOut == stereo) {return true;}
    if (mainIn == stereo && mainOut == stereo) {return true;}
    
    return false;
}


void IRFxAudioProcessor::loadIR1(const juce::File &irFile)
{
    // Store the file path for later use
    apvts.state.setProperty("IR1FilePath", irFile.getFullPathName(), nullptr);
    
    if (!irFile.existsAsFile())
        return;

    irLoader1.load(irFile);
}


void IRFxAudioProcessor::loadIR2(const juce::File& irFile)
{
    // Store the file path for later use
    apvts.state.setProperty("IR2FilePath", irFile.getFullPathName(), nullptr);
    
    if (!irFile.existsAsFile())
        return;

    irLoader2.load(irFile);
}



float computeRMS(const float* data, size_t numSamples)
{
    float sumSquares = 0.0f;
    for (size_t i = 0; i < numSamples; ++i)
        sumSquares += data[i] * data[i];

    return std::sqrt(sumSquares / (float)numSamples);
}


bool clipDetection(juce::AudioBuffer<float>& buffer)
{
    bool isClipping = false;
    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
    {
        auto* samples = buffer.getReadPointer(channel);
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            auto sampleAbs = std::abs(samples[i]);
            if (sampleAbs > 1.0f)
            {
                isClipping = true;
                break; // you can also break out of both loops early if you want
            }
        }
    }
    
    return isClipping;
}

void storeMaxLevel(std::atomic<float>& levelLeft, std::atomic<float>& levelRight, const juce::AudioBuffer<float>& buffer)
{
    const auto numSamples = buffer.getNumSamples();
    const auto rightChannel = buffer.getNumChannels() > 1 ? 1 : 0;
    levelLeft.store(juce::jmax(levelLeft.load(), buffer.getMagnitude(0, 0, numSamples)));
    levelRight.store(juce::jmax(levelRight.load(), buffer.getMagnitude(rightChannel, 0, numSamples)));
}

void IRFxAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    [[maybe_unused]] int totalNumInputChannels  = getTotalNumInputChannels();
    [[maybe_unused]] int totalNumOutputChannels = getTotalNumOutputChannels();


    if (totalNumInputChannels == 1 && totalNumOutputChannels == 2)
    {
        const int numSamples = buffer.getNumSamples();
        buffer.setSize(2, numSamples, true, true, true); // expand to stereo, keep content

        // copy left to right channel
        buffer.copyFrom(1, 0, buffer.getReadPointer(0), numSamples);
    }



    //========================                    ========================
        
    updateSmootherFromParams(buffer.getNumSamples(), SmootherUpdateMode::liveInRealTime);
    updateParams();
    
    if (pluginBypassParam->get() == false)
    {
        outputIsStereo = outputMonoStereoParam->getIndex() == 1;
        //========================    IN GAIN part    ========================
        inputGain.setGainDecibels(inputGainParamSmoother.getCurrentValue());
        applyGain(buffer, inputGain);
        storeMaxLevel(inputLevelLeft, inputLevelRight, buffer);

        //========================    IR LOADER part    ========================
        irLoader1.setMuted(ir1MuteParam->get());
        irLoader2.setMuted(ir2MuteParam->get());
        if (irLoaderBypassParam->get() == false)
        {
            
            // Evaluate effective loading states after mute
            const bool useIR1 = irLoader1.isLoaded() && ! irLoader1.isMuted();
            const bool useIR2 = irLoader2.isLoaded() && ! irLoader2.isMuted();

            if (useIR1 && useIR2)
            {
                
                tempBuffer.makeCopyOf(buffer, true);
                
                buffer.applyGain(juce::Decibels::decibelsToGain(ir1LevelParamSmoother.getCurrentValue()));
                tempBuffer.applyGain(juce::Decibels::decibelsToGain(ir2LevelParamSmoother.getCurrentValue()));
                irLoader1.process(buffer);
                irLoader2.process(tempBuffer);
                
                if (outputIsStereo)
                {
                    applyEqualPowerPan(buffer, ir1PanParamSmoother.getCurrentValue() * 0.01f);
                    applyEqualPowerPan(tempBuffer, ir2PanParamSmoother.getCurrentValue() * 0.01f);
                }
                else
                {
                    applyEqualPowerPan(buffer, 0.f);
                    applyEqualPowerPan(tempBuffer, 0.f);
                }

                for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
                    buffer.addFrom(ch, 0, tempBuffer, ch, 0, buffer.getNumSamples());

                buffer.applyGain(juce::Decibels::decibelsToGain(3.f));
            }
            else if (useIR1)
            {
                buffer.applyGain(juce::Decibels::decibelsToGain(ir1LevelParamSmoother.getCurrentValue()));
                irLoader1.process(buffer);
                
                if (outputIsStereo)
                {
                    applyEqualPowerPan(buffer, ir1PanParamSmoother.getCurrentValue() * 0.01f);
                }
                else
                {
                    applyEqualPowerPan(buffer, 0.f);
                }
                
                buffer.applyGain(juce::Decibels::decibelsToGain(9.f));
            }
            else if (useIR2)
            {
                buffer.applyGain(juce::Decibels::decibelsToGain(ir2LevelParamSmoother.getCurrentValue()));
                irLoader2.process(buffer);
                
                if (outputIsStereo)
                {
                    applyEqualPowerPan(buffer, ir2PanParamSmoother.getCurrentValue() * 0.01f);
                }
                else
                {
                    applyEqualPowerPan(buffer, 0.f);
                }

                buffer.applyGain(juce::Decibels::decibelsToGain(9.f));
            }
            else if (irLoader1.isMuted() && irLoader2.isMuted())
            {
                buffer.applyGain(juce::Decibels::decibelsToGain(-100.f));
                return;
            }


            // Apply EQ to final buffer
            juce::dsp::AudioBlock<float> eqBlock(buffer);
            
            for (int ch {0}; ch < buffer.getNumChannels(); ++ch)
            {
                auto eqBlockCh = eqBlock.getSingleChannelBlock(ch);
                juce::dsp::ProcessContextReplacing<float> eqContextCh(eqBlockCh);
                irEQMonoChainArray[ch].process(eqContextCh);
            }
        }
        
        
        //========================    TONE STACK part    ========================
        if (eqBypassParam->get() == false)
        {
            juce::dsp::AudioBlock<float> toneStackBlock(buffer);

            for (int ch {0}; ch < buffer.getNumChannels(); ++ch)
            {
                auto toneBlock = toneStackBlock.getSingleChannelBlock(ch);
                juce::dsp::ProcessContextReplacing<float> context(toneBlock);
                toneStackMonoChainAray[ch].process(context);
            }
        }
        
        //========================    SATURATION part    ========================
        
        auto drive = saturationDriveParamSmoother.getCurrentValue();

        if (!saturationBypassParam->get() && drive > 0.f)
        {
            float mix = (saturationMixParamSmoother.getCurrentValue()) * 0.01f;
            saturationInstance.processBlock(buffer, drive, saturationModeParam->getIndex(), mix);
        }

        
        //========================    DELAY part    ========================

        if (!delayBypassParam->get())
        {
            if (! wasDelayActive)
                delayInstance.reset();
            wasDelayActive = true;
            bool delayIsMono = !outputIsStereo;
            delayInstance.setFeedback(delayFeedbackParamSmoother.getCurrentValue());
            delayInstance.setMix(delayMixParamSmoother.getCurrentValue());
            using Mode = DelayProcessor::Mode;
            delayInstance.setMode(delayModeParam->getIndex() == 0 ? Mode::Digital : Mode::Tape);
            bool isSync = delaySyncParam->get();
            delayInstance.setSyncEnabled(isSync);
            if (isSync)
            {
                delayInstance.setSubdivision(delayNoteParam->getIndex());
                if (auto* playHead  = getPlayHead())
                    if (const auto position = playHead->getPosition())
                        delayInstance.setHostBpm(position->getBpm().orFallback(120.0));
            }
            else
                delayInstance.setDelayTime(delayTimeParamSmoother.getCurrentValue());

            delayInstance.process(buffer, buffer.getNumSamples(), delayIsMono);
        }
        else
            wasDelayActive = false;


        //========================    OUTPUT GAIN part    ========================
        outputGain.setGainDecibels(outputGainParamSmoother.getCurrentValue());
        applyGain(buffer, outputGain);
        storeMaxLevel(outputLevelLeft, outputLevelRight, buffer);

        //========================    OUTPUT CLIP DETECTION    ========================
        if (clipDetection(buffer))
            clipFlagOut.store(true); // atomic flag to be safe for GUI thread
    }
    else
        wasDelayActive = false;
}

//==============================================================================
bool IRFxAudioProcessor::hasEditor() const
{
    return true; // (change this to false if you choose to not supply an editor)
}

juce::AudioProcessorEditor* IRFxAudioProcessor::createEditor()
{
    return new IRFxAudioProcessorEditor (*this);
}

//==============================================================================
void IRFxAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty("CurrentPresetName", currentPresetName, nullptr);
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary(*xml, destData);
}


void IRFxAudioProcessor::restoreIRsFromState()
{
    const juce::File ir1File (apvts.state.getProperty("IR1FilePath").toString());
    if (ir1File.existsAsFile())
        loadIR1(ir1File);
    else
        irLoader1.unload();

    const juce::File ir2File (apvts.state.getProperty("IR2FilePath").toString());
    if (ir2File.existsAsFile())
        loadIR2(ir2File);
    else
        irLoader2.unload();
}


void IRFxAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary(data, sizeInBytes));
    if (xml && xml->hasTagName(apvts.state.getType()))
    {
        juce::ValueTree state = juce::ValueTree::fromXml(*xml);
        apvts.replaceState(state);

        restoreIRsFromState();
        
        if (auto* presetNameProp = state.getPropertyPointer("CurrentPresetName"))
            currentPresetName = presetNameProp->toString(); // restore preset name
    }
}

void IRFxAudioProcessor::savePreset(const juce::File& file)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    if (xml) { xml->writeTo(file);}
}

void IRFxAudioProcessor::loadPreset(const juce::File& file)
{
    std::unique_ptr<juce::XmlElement> xml (juce::XmlDocument::parse(file));
    if (xml && xml->hasTagName(apvts.state.getType()))
    {
        juce::ValueTree state = juce::ValueTree::fromXml(*xml);
        if (auto* presetNameProp = state.getPropertyPointer("CurrentPresetName"))
            currentPresetName = presetNameProp->toString(); // restore preset name
        apvts.replaceState(state);
        restoreIRsFromState();
    }
}

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new IRFxAudioProcessor();
}
