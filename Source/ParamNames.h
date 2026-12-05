#pragma once

#include <JuceHeader.h>

namespace ParamNames
{
    struct ParamName
    {
        juce::String id;
        juce::String name;
    };

    // === IR Loader ===
    inline ParamName getIRBypassNames() { return {"IRBypass", "IR Bypass"}; }
    inline ParamName getIRLowCutNames() { return {"IRLowCut", "IR Low Cut"}; }
    inline ParamName getIRHighCutNames() { return {"IRHighCut", "IR High Cut"}; }
    inline ParamName getIR1LevelNames() { return {"IR1Level", "IR1 Level"}; }
    inline ParamName getIR2LevelNames() { return {"IR2Level", "IR2 Level"}; }
    inline ParamName getIR1PanNames() { return {"IR1Pan", "IR1 Pan"}; }
    inline ParamName getIR2PanNames() { return {"IR2Pan", "IR2 Pan"}; }
    inline ParamName getIR1MuteNames() { return {"IR1Mute", "IR1 Mute"}; }
    inline ParamName getIR2MuteNames() { return {"IR2Mute", "IR2 Mute"}; }

    // === Tone Stack ===
    inline ParamName getEQBypassNames() { return {"EQBypass", "Tone Stack Bypass"}; }
    inline ParamName getEQLowGainNames() { return {"EQLowGain", "Bass"}; }
    inline ParamName getEQMidGainNames() { return {"EQMidGain", "Mid"}; }
    inline ParamName getEQMidFreqNames() { return {"EQMidFreq", "Mid Freq"}; }
    inline ParamName getEQHighGainNames() { return {"EQHighGain", "Treble"}; }

    // === Saturation ===
    inline ParamName getDistBypassNames() { return {"DistBypass", "Saturation Bypass"}; }
    inline ParamName getDistDriveNames() { return {"DistDrive", "Drive"}; }
    inline ParamName getDistMixNames() { return {"DistMix", "Saturation Mix"}; }
    inline ParamName getDistModeNames() { return {"DistMode", "Saturation Mode"}; }

    // === Delay ===
    inline ParamName getDelayBypassNames() { return {"DelayBypass", "Delay Bypass"}; }
    inline ParamName getDelayMixNames() { return {"DelayMix", "Delay Mix"}; }
    inline ParamName getDelayFeedbackNames() { return {"DelayFeedback", "Delay Feedback"}; }
    inline ParamName getDelayTimeNames() { return {"DelayTime", "Delay Time"}; }
    inline ParamName getDelayModeNames() { return {"DelayMode", "Delay Mode"}; }
    inline ParamName getDelaySyncNames() { return {"DelaySync", "Delay Sync"}; }
    inline ParamName getDelayNoteNames() { return {"DelayNote", "Delay Note"}; }

    // === In & Out Gain ===
    inline ParamName getInGainNames() { return {"InGain", "Input Gain"}; }
    inline ParamName getOutGainNames() { return {"OutGain", "Output Gain"}; }

    // === General ===
    inline ParamName getGeneralBypassNames() { return {"PluginBypass", "Plugin Bypass"}; }
    inline ParamName getOutputMonoStereoNames() { return {"OutputMonoStereo", "Output Mode"}; }
}
