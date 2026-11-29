#include "HeaderPanel.h"

HeaderPanel::HeaderPanel (IRFxAudioProcessor& processor)
    : audioProcessor (processor), presetManager (processor, presetBox)
{
//  PRESET BUTTONS
    AAUITools::setIconButtonImages(savePresetButton, BinaryData::saveIcon2_svg, BinaryData::saveIcon2_svgSize, IRColors::iconSVGColor, IRColors::iconNormalColor, IRColors::iconOverColor, IRColors::accentPink);
    AAUITools::setIconButtonImages(previousPresetButton, BinaryData::leftChevronArrow_svg, BinaryData::leftChevronArrow_svgSize, IRColors::iconSVGColor, IRColors::iconNormalColor, IRColors::iconOverColor, IRColors::accentPink);
    AAUITools::setIconButtonImages(nextPresetButton, BinaryData::rightChevronArrow_svg, BinaryData::rightChevronArrow_svgSize, IRColors::iconSVGColor, IRColors::iconNormalColor, IRColors::iconOverColor, IRColors::accentPink);
    savePresetButton.onClick = [this]
    {
        presetManager.savePreset();
    };
    previousPresetButton.onClick = [this] { selectAdjacentPreset(-1); };
    nextPresetButton.onClick = [this] { selectAdjacentPreset(1); };

//  PRESET DROPDOWN MENU
    presetBox.setTextWhenNothingSelected("Select Preset");
    presetBox.setLookAndFeel(ComboBoxLookAndFeel::get());
    presetBox.onChange = [this]()
    {
        presetManager.presetSelected();
        if (onPresetSelected)
            onPresetSelected();
    };
    presetManager.refreshPresetList();
    auto presetName = audioProcessor.getCurrentPresetName();
    if (presetName.isNotEmpty())
    {
        int id = presetManager.getItemIdForText(presetBox, presetName);
        if (id != 0)
        {
            presetBox.setSelectedId(id, juce::dontSendNotification);
        }
    }

//    OUTPUT MONO/STEREO
    outputMonoStereoBox.addItem("Mono", 1);
    outputMonoStereoBox.addItem("Stereo", 2);
    outputMonoStereoBox.setSelectedId(2);
    outputMonoStereoBox.setLookAndFeel(ComboBoxLookAndFeel::get());
    outputMonoStereoBox.onChange = [this]()
    {
        audioProcessor.outputMonoStereoParam->beginChangeGesture();
        audioProcessor.outputMonoStereoParam->setValueNotifyingHost(static_cast<float>(outputMonoStereoBox.getSelectedId() - 1));
        audioProcessor.outputMonoStereoParam->endChangeGesture();
    };

//    RESIZE BUTTON
    AAUITools::setIconButtonImages(resizeButton, BinaryData::resizeLines_svg, BinaryData::resizeLines_svgSize, IRColors::iconSVGColor, IRColors::iconNormalColor, IRColors::iconOverColor, IRColors::accentPink);
    resizeButton.setToggleable(true);
    resizeButton.setClickingTogglesState(false);

    for (auto* component : std::initializer_list<juce::Component*> {&previousPresetButton, &presetBox, &nextPresetButton, &savePresetButton,
                                                                     &outputMonoStereoBox, &resizeButton, &generalBypassButton})
        addAndMakeVisible(component);
}

void HeaderPanel::paint (juce::Graphics& g)
{
    g.fillAll(IRColors::almostBlack);

    const auto logoFontHeight = getHeight() * 0.42f;
    juce::AttributedString logoText;
    logoText.setJustification(juce::Justification::centredLeft);
    logoText.append("IR", IRFonts::montserratSemiBold(logoFontHeight), juce::Colours::white.withAlpha(0.9f));
    logoText.append("Fx", IRFonts::montserratSemiBold(logoFontHeight), IRColors::accentPink);
    logoText.append("  v1.0", IRFonts::plexMedium(logoFontHeight * 0.5f), IRColors::mutedText);
    logoText.draw(g, logoBounds);
}

void HeaderPanel::resized()
{
    const auto boundsF = getLocalBounds().toFloat();
    const auto boundsFWidth = boundsF.getWidth();
    const auto boundsFHeight = boundsF.getHeight();
    const auto margin = boundsFWidth * 0.013f;
    const auto gap = margin * 0.5f;
    const auto iconSize = boundsFHeight * 0.54f;
    const auto controlHeight = boundsFHeight * 0.56f;
    const auto iconGap = boundsFHeight * 0.23f;
    const auto arrowWidth = iconSize * 0.85f;
    const auto centreY = boundsFHeight * 0.5f;
    const auto iconY = centreY - iconSize * 0.5f;
    const auto controlY = centreY - controlHeight * 0.5f;

    const auto bypassX = boundsFWidth - margin * 2.f - iconSize;
    const auto resizeX = bypassX - iconGap - iconSize;
    const auto monoStereoWidth = boundsFWidth * 0.126f;
    const auto monoStereoX = resizeX - iconGap - monoStereoWidth;
    const auto saveX = monoStereoX - iconGap - iconSize;
    const auto nextArrowX = saveX - iconGap - arrowWidth;
    const auto presetBoxWidth = boundsFWidth * 0.29f;
    const auto presetBoxX = nextArrowX - gap - presetBoxWidth;
    const auto previousArrowX = presetBoxX - gap - arrowWidth;

    logoBounds = juce::Rectangle<float>(margin * 2.f, 0.f, previousArrowX - margin * 4.f, boundsFHeight);
    generalBypassButton.setBounds(juce::Rectangle<float>(bypassX, iconY, iconSize, iconSize).toNearestInt());
    resizeButton.setBounds(juce::Rectangle<float>(resizeX, iconY, iconSize, iconSize).toNearestInt());
    outputMonoStereoBox.setBounds(juce::Rectangle<float>(monoStereoX, controlY, monoStereoWidth, controlHeight).toNearestInt());
    savePresetButton.setBounds(juce::Rectangle<float>(saveX, iconY, iconSize, iconSize).toNearestInt());
    nextPresetButton.setBounds(juce::Rectangle<float>(nextArrowX, iconY, arrowWidth, iconSize).toNearestInt());
    presetBox.setBounds(juce::Rectangle<float>(presetBoxX, controlY, presetBoxWidth, controlHeight).toNearestInt());
    previousPresetButton.setBounds(juce::Rectangle<float>(previousArrowX, iconY, arrowWidth, iconSize).toNearestInt());
}

void HeaderPanel::selectAdjacentPreset (int indexOffset)
{
    const auto numberOfPresets = presetBox.getNumItems();
    if (numberOfPresets == 0)
        return;

    const auto currentIndex = presetBox.getSelectedItemIndex();
    const auto firstIndexToSelect = indexOffset > 0 ? 0 : numberOfPresets - 1;
    const auto newIndex = currentIndex < 0 ? firstIndexToSelect : (currentIndex + indexOffset + numberOfPresets) % numberOfPresets;
    presetBox.setSelectedItemIndex(newIndex, juce::sendNotificationSync);
}
