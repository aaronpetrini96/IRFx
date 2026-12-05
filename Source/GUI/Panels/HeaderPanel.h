#pragma once

#include <JuceHeader.h>
#include <functional>
#include "../../PluginProcessor.h"
#include "../../Utils/PresetManager.h"
#include "../Components/BypassButton.h"
#include "../IRLook.h"

class HeaderPanel : public juce::Component
{
public:
    explicit HeaderPanel (IRFxAudioProcessor& processor);

    void paint (juce::Graphics& g) override;
    void resized() override;

    juce::DrawableButton& getResizeButton() { return resizeButton; }
    juce::ComboBox& getOutputMonoStereoBox() { return outputMonoStereoBox; }
    std::function<void()> onPresetSelected;

private:
    void selectAdjacentPreset (int indexOffset);

    IRFxAudioProcessor& audioProcessor;
    const int versionHint = 1;
    juce::Rectangle<float> logoBounds;

    PresetManager presetManager;
    juce::ComboBox presetBox;
    juce::DrawableButton savePresetButton {"Save preset", juce::DrawableButton::ImageFitted};
    juce::DrawableButton previousPresetButton {"Previous preset", juce::DrawableButton::ImageFitted};
    juce::DrawableButton nextPresetButton {"Next preset", juce::DrawableButton::ImageFitted};

    juce::ComboBox outputMonoStereoBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> outputMonoStereoAttachment;
    juce::DrawableButton resizeButton {"Resize UI", juce::DrawableButton::ImageFitted};
    BypassButton generalBypassButton {"General Bypass Button", audioProcessor.apvts, juce::ParameterID(ParamNames::getGeneralBypassNames().id, versionHint)};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HeaderPanel)
};
