/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "GUI/Components/ImageKnob.h"
#include "GUI/Components/BypassButton.h"
#include "GUI/Components/HorizontalSlider.h"
#include "GUI/Components/GainSlider.h"
#include "GUI/Components/LevelMeter.h"
#include "GUI/IRLook.h"
#include "GUI/Panels/HeaderPanel.h"
#include "GUI/Panels/SectionPanel.h"
#include "GUI/PopupPanels/UISizeOptionsPanel.h"
#include "ParamNames.h"


//==============================================================================
/**
*/

class IRFxAudioProcessorEditor  : public juce::AudioProcessorEditor, private juce::Timer, private juce::ComponentListener
{
public:
    IRFxAudioProcessorEditor (IRFxAudioProcessor&);
    ~IRFxAudioProcessorEditor() override;


    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;
    void paintOverChildren (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& event) override;
    void componentVisibilityChanged (juce::Component& component) override;
    void loadIRFile(int);
    void clipLight(juce::Graphics& g);
    void setSaturationType (int);


private:
    // This reference is provided as a quick way for your editor to
    // access the processor object that created it.
    IRFxAudioProcessor& audioProcessor;
    const int versionHint = 1;
    void timerCallback() override;
    void updateEditorSize();
    void togglePopup (juce::Component& popup, const std::function<void()>& prepareContent);
    bool isAnyPopupVisible() const;

//    EDITOR CONSTANTS
    const int guiWidth = 620;
    const int guiHeight = 704;

//    HEADER
    HeaderPanel headerPanel {audioProcessor};

    juce::Rectangle<float> footerBounds, clipLightBounds;

    SectionPanel IRGroup, EQGroup, distGroup, delayGroup;
    std::vector<juce::GroupComponent*> groupComponents
    {
        &IRGroup, &EQGroup, &distGroup, &delayGroup
    };

//    IR Loader Buttons
    juce::TextButton irLoader1Button{"Load IR1"};
    juce::TextButton irLoader2Button{"Load IR2"};
    std::vector<juce::TextButton*> irLoaderButtons
    {
        &irLoader1Button, &irLoader2Button
    };

    std::unique_ptr<juce::File> loadedIRFile1 {nullptr}, loadedIRFile2 {nullptr};
    std::unique_ptr<juce::FileChooser> fileChooser;

    HorizontalSlider ir1LevelSlider {"IR1 Level", audioProcessor.apvts, juce::ParameterID(ParamNames::getIR1LevelNames().id, versionHint), " dB"};
    HorizontalSlider ir2LevelSlider {"IR2 Level", audioProcessor.apvts, juce::ParameterID(ParamNames::getIR2LevelNames().id, versionHint), " dB"};

    void restoreLoadedIRFiles();

//    knobImage Dials
    const juce::Image knobImage {juce::ImageCache::getFromMemory(BinaryData::whiteKnob2_png, BinaryData::whiteKnob2_pngSize)};

    ImageKnob lowCutSlider{"Low Cut", audioProcessor.apvts, juce::ParameterID(ParamNames::getIRLowCutNames().id, versionHint), knobImage, " Hz", 80};
    ImageKnob highCutSlider{"High Cut", audioProcessor.apvts, juce::ParameterID(ParamNames::getIRHighCutNames().id, versionHint), knobImage, " Hz", 80};
    ImageKnob ir1PanSlider{"IR1 Pan", audioProcessor.apvts, juce::ParameterID(ParamNames::getIR1PanNames().id, versionHint), knobImage, " %", 35, true, false};
    ImageKnob ir2PanSlider{"IR2 Pan", audioProcessor.apvts, juce::ParameterID(ParamNames::getIR2PanNames().id, versionHint), knobImage, " %", 35, true, false};

    ImageKnob lowEQGainSlider{"Bass", audioProcessor.apvts, juce::ParameterID(ParamNames::getEQLowGainNames().id, versionHint), knobImage, " dB", 80, true};
    ImageKnob midEQGainSlider{"Mid", audioProcessor.apvts, juce::ParameterID(ParamNames::getEQMidGainNames().id, versionHint), knobImage, " dB", 80, true};
    ImageKnob midEQFreqSlider{"Mid Freq", audioProcessor.apvts, juce::ParameterID(ParamNames::getEQMidFreqNames().id, versionHint), knobImage, " Hz", 80, false};
    ImageKnob highEQGainSlider{"Treble", audioProcessor.apvts, juce::ParameterID(ParamNames::getEQHighGainNames().id, versionHint), knobImage, " dB", 80, true};

    ImageKnob saturationKnob{"Drive", audioProcessor.apvts, juce::ParameterID(ParamNames::getDistDriveNames().id, versionHint), knobImage, "", 110};
    ImageKnob saturationMixKnob{"Mix", audioProcessor.apvts, juce::ParameterID(ParamNames::getDistMixNames().id, versionHint), knobImage, " %", 110};

    ImageKnob delayMixKnob{"Mix", audioProcessor.apvts, juce::ParameterID(ParamNames::getDelayMixNames().id, versionHint), knobImage, " %", 80};
    ImageKnob delayFeedbackKnob{"Feedback", audioProcessor.apvts, juce::ParameterID(ParamNames::getDelayFeedbackNames().id, versionHint), knobImage, " %", 80};
    ImageKnob delayTimeKnob{"Time", audioProcessor.apvts, juce::ParameterID(ParamNames::getDelayTimeNames().id, versionHint), knobImage, " ms", 80};
    ImageKnob delayNoteKnob{"Notes", audioProcessor.apvts, juce::ParameterID(ParamNames::getDelayNoteNames().id, versionHint), knobImage, "", 80};

    juce::Label satModeLabel {"Mode"};

//   Bypass Buttons
    BypassButton irBypassButton{"IR Bypass Button", audioProcessor.apvts, juce::ParameterID(ParamNames::getIRBypassNames().id,versionHint)};
    BypassButton eqBypassButton{"EQ Bypass Button", audioProcessor.apvts, juce::ParameterID(ParamNames::getEQBypassNames().id,versionHint)};
    BypassButton distBypassButton{"Dist Bypass Button", audioProcessor.apvts, juce::ParameterID(ParamNames::getDistBypassNames().id,versionHint)};
    BypassButton delayBypassButton{"Delay Bypass Button", audioProcessor.apvts, juce::ParameterID(ParamNames::getDelayBypassNames().id,versionHint)};

//  Unload IR Buttons
    juce::ImageButton unloadIR1Button, unloadIR2Button;
    std::vector<juce::ImageButton*> unloadIRButtons
    {
        &unloadIR1Button, &unloadIR2Button,
    };
    juce::Image unloadIRImage = juce::ImageCache::getFromMemory(BinaryData::CancelX_png, BinaryData::CancelX_pngSize);
//    Mute IR Buttons
    juce::ImageButton muteIR1Button, muteIR2Button;
    std::vector<juce::ImageButton*> muteIRButtons
    {
        &muteIR1Button, &muteIR2Button
    };
    juce::Image muteIRImage = juce::ImageCache::getFromMemory(BinaryData::Mute_png, BinaryData::Mute_pngSize);
    juce::AudioProcessorValueTreeState::ButtonAttachment muteIR1Attachment {audioProcessor.apvts, ParamNames::getIR1MuteNames().id, muteIR1Button};
    juce::AudioProcessorValueTreeState::ButtonAttachment muteIR2Attachment {audioProcessor.apvts, ParamNames::getIR2MuteNames().id, muteIR2Button};


//   SATURATION TYPE
    juce::TextButton sat1Button {"1"}, sat2Button {"2"}, sat3Button{"3"};
    std::vector<juce::TextButton*> satModeButtons
    {
        &sat1Button, &sat2Button, &sat3Button,
    };

//    DELAY Options
    juce::TextButton delaySyncButton {"Sync"};
    juce::ComboBox delayMonoStereoBox, delayModeBox;
    bool isSyncOn {false};
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> delayMonoStereoAttachment, delayModeAttachment;

    void updateDelaySyncState();


//    INPUT & OUTPUT GAIN SLIDERS
    GainSlider inputGainSlider {"Input Gain", audioProcessor.apvts, juce::ParameterID(ParamNames::getInGainNames().id, versionHint), " dB [IN]", juce::Slider::TextEntryBoxPosition::TextBoxRight};
    GainSlider outputGainSlider {"Output Gain", audioProcessor.apvts, juce::ParameterID(ParamNames::getOutGainNames().id, versionHint), " dB [OUT]", juce::Slider::TextEntryBoxPosition::TextBoxLeft};
    LevelMeter inputLevelMeter {audioProcessor.inputLevelLeft, audioProcessor.inputLevelRight};
    LevelMeter outputLevelMeter {audioProcessor.outputLevelLeft, audioProcessor.outputLevelRight};
    bool isClippingLightOn = false;
    int clipLightHoldCounter = 0; // counts down in timer ticks
    float clipPopScale = 1.0f;


//    UI SIZE
    float uiScale {0.0f};
    AAResizeUI uiResize {uiScale, guiWidth, guiHeight};
    UISizeOptionsPanel resizeOptionsPopup {uiResize};

//    POPUPS
    const std::array<juce::Component*, 1> popups {&resizeOptionsPopup};
    juce::Component* popupClosedOnMouseDown {nullptr};
    juce::Component modalBlocker;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (IRFxAudioProcessorEditor)
};
