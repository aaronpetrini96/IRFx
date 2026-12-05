/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
IRFxAudioProcessorEditor::IRFxAudioProcessorEditor (IRFxAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
//    startTimerHz(30);

//    HEADER
    addAndMakeVisible(headerPanel);
    headerPanel.onPresetSelected = [this] { restoreLoadedIRFiles(); };

//    IN-OUT GAIN
    addAndMakeVisible(inputGainSlider);
    addAndMakeVisible(outputGainSlider);
    addAndMakeVisible(inputLevelMeter);
    addAndMakeVisible(outputLevelMeter);

//    GROUP GENERAL SETTINGS
    IRGroup.setText("IR Loader");
    EQGroup.setText("Tone Stack");
    distGroup.setText("Saturation");
    delayGroup.setText("Delay");
    for (auto group : groupComponents)
        addAndMakeVisible(*group);


//  delay BUTTONS
    delaySyncButton.setClickingTogglesState(true);
    delaySyncButton.setLookAndFeel(ButtonLookAndFeel::get());

    delaySyncButton.onClick = [this]()
    {
        isSyncOn = delaySyncButton.getToggleState();
        audioProcessor.delaySyncParam->beginChangeGesture();
        audioProcessor.delaySyncParam->setValueNotifyingHost(isSyncOn);
        audioProcessor.delaySyncParam->endChangeGesture();
        updateDelaySyncState();
    };



//  DELAY BOXES

    delayModeBox.addItem("Digital", 1);
    delayModeBox.addItem("Tape", 2);
    delayModeBox.setSelectedId(1);
    delayModeBox.setLookAndFeel(ComboBoxLookAndFeel::get());
    delayModeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(audioProcessor.apvts, ParamNames::getDelayModeNames().id, delayModeBox);






//    MODE LABEL
    satModeLabel.setText("Mode", juce::dontSendNotification);
    satModeLabel.setJustificationType(juce::Justification::centred);
    satModeLabel.setColour(juce::Label::ColourIds::textColourId, IRColors::almostWhiteText);


//    IR Loaders Buttons General setup
    for (auto button : irLoaderButtons)
    {
        button->setLookAndFeel(ButtonLookAndFeel::get());
        button->setColour(juce::TextButton::ColourIds::textColourOffId, juce::Colours::white.withAlpha(0.5f));
    }

    irLoader1Button.onClick = [this](){loadIRFile(1);};
    irLoader2Button.onClick = [this](){loadIRFile(2);};

//    IR UNLOAD BUTTONS
    for(auto button : unloadIRButtons)
    {
        button -> setImages(false, true, true,
                            unloadIRImage, 1.f, IRColors::mutedText,
                            unloadIRImage, 1.f, IRColors::accentPink,
                            unloadIRImage, 1.f, IRColors::accentPink.darker(0.3f),
                            0.f);
    }
    unloadIR1Button.onClick = [this]
    {
        if (audioProcessor.irLoader1.isLoaded())
        {
            loadedIRFile1 = nullptr;
            audioProcessor.irLoader1.unload();
            audioProcessor.apvts.state.removeProperty("IR1FilePath", nullptr);
            irLoader1Button.setButtonText("Load IR1");
            irLoader1Button.setColour(juce::TextButton::ColourIds::textColourOffId, juce::Colours::white.withAlpha(0.5f));
            ir1LevelSlider.setVisible(false);
        }

    };
    unloadIR2Button.onClick = [this]
    {
        if (audioProcessor.irLoader2.isLoaded())
        {
            loadedIRFile2 = nullptr;
            audioProcessor.irLoader2.unload();
            audioProcessor.apvts.state.removeProperty("IR2FilePath", nullptr);
            irLoader2Button.setButtonText("Load IR2");
            irLoader2Button.setColour(juce::TextButton::ColourIds::textColourOffId, juce::Colours::white.withAlpha(0.5f));
            ir2LevelSlider.setVisible(false);
        }
    };

//    IR MUTE BUTTONS
    for(auto button : muteIRButtons)
    {
        button -> setClickingTogglesState(true);
        button -> setImages(false, true, true,
                            muteIRImage, 1.f, IRColors::mutedText,
                            muteIRImage, 1.f, IRColors::iconNormalColor,
                            muteIRImage, 1.f, IRColors::accentPink,
                            0.f);
    }
    muteIR1Button.onClick = [this]
    {
        audioProcessor.irLoader1.setMuted(! audioProcessor.irLoader1.isMuted());
    };
    muteIR2Button.onClick = [this]
    {
        audioProcessor.irLoader2.setMuted(! audioProcessor.irLoader2.isMuted());
    };


//   SAT MODE BUTTONS
    sat1Button.onClick = [this] () {setSaturationType(0);};
    sat2Button.onClick = [this] () {setSaturationType(1);};
    sat3Button.onClick = [this] () {setSaturationType(2);};
    sat1Button.setConnectedEdges(juce::Button::ConnectedOnRight);
    sat2Button.setConnectedEdges(juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight);
    sat3Button.setConnectedEdges(juce::Button::ConnectedOnLeft);
    for (auto button : satModeButtons)
    {
        button -> setClickingTogglesState(true);
        button -> setRadioGroupId(123);
        button -> setLookAndFeel(ButtonLookAndFeel::get());
        distGroup.addAndMakeVisible(*button);
    }


//    Add And Make Visible

    IRGroup.addAndMakeVisible(irBypassButton);
    IRGroup.addAndMakeVisible(irLoader1Button);
    IRGroup.addAndMakeVisible(irLoader2Button);
    IRGroup.addAndMakeVisible(unloadIR1Button);
    IRGroup.addAndMakeVisible(unloadIR2Button);
    IRGroup.addAndMakeVisible(muteIR1Button);
    IRGroup.addAndMakeVisible(muteIR2Button);
    IRGroup.addAndMakeVisible(ir1LevelSlider);
    IRGroup.addAndMakeVisible(ir2LevelSlider);
    IRGroup.addAndMakeVisible(ir1PanSlider);
    IRGroup.addAndMakeVisible(ir2PanSlider);

    IRGroup.addAndMakeVisible(lowCutSlider);
    IRGroup.addAndMakeVisible(highCutSlider);

    EQGroup.addAndMakeVisible(eqBypassButton);
    EQGroup.addAndMakeVisible(lowEQGainSlider);
    EQGroup.addAndMakeVisible(midEQGainSlider);
    EQGroup.addAndMakeVisible(midEQFreqSlider);
    EQGroup.addAndMakeVisible(highEQGainSlider);

    distGroup.addAndMakeVisible(distBypassButton);
    distGroup.addAndMakeVisible(saturationKnob);
    distGroup.addAndMakeVisible(saturationMixKnob);
    distGroup.addAndMakeVisible(satModeLabel);

    delayGroup.addAndMakeVisible(delayBypassButton);
    delayGroup.addAndMakeVisible(delayMixKnob);
    delayGroup.addAndMakeVisible(delayFeedbackKnob);
    delayGroup.addAndMakeVisible(delayTimeKnob);
    delayGroup.addAndMakeVisible(delayNoteKnob);
    delayGroup.addAndMakeVisible(delaySyncButton);
    delayGroup.addAndMakeVisible(delayModeBox);


    ir1LevelSlider.setVisible(false);
    ir2LevelSlider.setVisible(false);
    delayNoteKnob.setVisible(false);
    restoreLoadedIRFiles();
    updateDelaySyncState();

    startTimerHz(60);

//    UI SIZE POPUP
    addChildComponent(modalBlocker);
    addChildComponent(resizeOptionsPopup);
    resizeOptionsPopup.addComponentListener(this);
    headerPanel.getResizeButton().onClick = [this]
    {
        togglePopup(resizeOptionsPopup, [this] { resizeOptionsPopup.updateItems(); });
    };
    resizeOptionsPopup.onSizeChanged = [this]
    {
        updateEditorSize();
        uiResize.makeCurrentSizeDefault();
    };

    addMouseListener(this, true);
    updateEditorSize();
}

IRFxAudioProcessorEditor::~IRFxAudioProcessorEditor()
{
}

//==============================================================================
void IRFxAudioProcessorEditor::paint (juce::Graphics& g)
{
    // (Our component is opaque, so we must completely fill the background with a solid colour)
    g.fillAll (juce::Colours::black);
    g.setColour(IRColors::footerFill);
    g.fillRect(footerBounds);

    clipLight(g);
}

void IRFxAudioProcessorEditor::resized()
{
    const auto boundsF = getLocalBounds().toFloat();
    const auto boundsFWidth = boundsF.getWidth();
    const auto boundsFHeight = boundsF.getHeight();
    const auto margin = boundsFWidth * 0.013f;
    const auto gap = margin * 0.5f;

//   HEADER
    const auto headerHeight = boundsFHeight * 0.074f;
    headerPanel.setBounds(boundsF.withHeight(headerHeight).toNearestInt());

//   PANELS
    const auto panelWidth = (boundsFWidth - margin * 2.f - gap) * 0.5f;
    const auto panelHeight = boundsFHeight * 0.372f;
    const auto panelsTop = headerHeight + gap;
    const auto rightColumnX = margin + panelWidth + gap;
    const auto bottomRowY = panelsTop + panelHeight + gap;

    IRGroup.setBounds(juce::Rectangle<float>(margin, panelsTop, panelWidth, panelHeight).toNearestInt());
    EQGroup.setBounds(juce::Rectangle<float>(rightColumnX, panelsTop, panelWidth, panelHeight).toNearestInt());
    distGroup.setBounds(juce::Rectangle<float>(margin, bottomRowY, panelWidth, panelHeight).toNearestInt());
    delayGroup.setBounds(juce::Rectangle<float>(rightColumnX, bottomRowY, panelWidth, panelHeight).toNearestInt());

//   PANEL CONTENT (coordinates relative to each panel)
    const auto contentTop = panelHeight * 0.15f;
    const auto rowGap = panelHeight * 0.02f;
    const auto leftColumnCentreX = panelWidth * 0.27f;
    const auto rightColumnCentreX = panelWidth * 0.73f;
    const auto knobWidth = panelWidth * 0.34f;
    const auto knobHeight = panelHeight * 0.385f;
    const auto firstRowCentreY = contentTop + knobHeight * 0.5f;
    const auto secondRowCentreY = contentTop + knobHeight * 1.5f + rowGap;
    const auto knobBoundsAt = [] (float centreX, float centreY, float width, float height)
    {
        return juce::Rectangle<float>(width, height).withCentre({centreX, centreY}).toNearestInt();
    };

    const auto bypassSize = panelHeight * 0.085f;
    const auto panelBypassBounds = juce::Rectangle<float>(panelWidth - bypassSize - panelWidth * 0.05f, (panelHeight * 0.14f - bypassSize) * 0.5f, bypassSize, bypassSize).toNearestInt();
    irBypassButton.setBounds(panelBypassBounds);
    eqBypassButton.setBounds(panelBypassBounds);
    distBypassButton.setBounds(panelBypassBounds);
    delayBypassButton.setBounds(panelBypassBounds);

//    IR GROUP
    const auto slotLeft = panelWidth * 0.05f;
    const auto loaderWidth = panelWidth * 0.5f;
    const auto loaderHeight = panelHeight * 0.1f;
    const auto levelSliderWidth = panelWidth * 0.7f;
    const auto levelSliderHeight = panelHeight * 0.085f;
    const auto slotHeight = loaderHeight + levelSliderHeight + 2.f;
    const auto firstSlotTop = contentTop + panelHeight * 0.015f;
    const auto secondSlotTop = firstSlotTop + slotHeight + panelHeight * 0.025f;
    const auto unloadSize = loaderHeight * 0.9f;
    const auto muteSize = loaderHeight;
    const auto unloadX = slotLeft + loaderWidth + panelWidth * 0.02f;
    const auto muteX = unloadX + unloadSize + 4.f;
    const auto panSize = loaderHeight * 1.3f;
    const auto panX = muteX + muteSize + 8.f;
    const auto irKnobsCentreY = secondSlotTop + slotHeight + rowGap + knobHeight * 0.5f;

    irLoader1Button.setBounds(juce::Rectangle<float>(slotLeft, firstSlotTop, loaderWidth, loaderHeight).toNearestInt());
    unloadIR1Button.setBounds(juce::Rectangle<float>(unloadX, firstSlotTop + (loaderHeight - unloadSize) * 0.5f, unloadSize, unloadSize).toNearestInt());
    muteIR1Button.setBounds(juce::Rectangle<float>(muteX, firstSlotTop, muteSize, muteSize).toNearestInt());
    ir1PanSlider.setBounds(juce::Rectangle<float>(panX, firstSlotTop + (loaderHeight - panSize) * 0.5f, panSize, panSize).toNearestInt());
    ir1LevelSlider.setBounds(juce::Rectangle<float>(slotLeft, firstSlotTop + loaderHeight + 2.f, levelSliderWidth, levelSliderHeight).toNearestInt());

    irLoader2Button.setBounds(juce::Rectangle<float>(slotLeft, secondSlotTop, loaderWidth, loaderHeight).toNearestInt());
    unloadIR2Button.setBounds(juce::Rectangle<float>(unloadX, secondSlotTop + (loaderHeight - unloadSize) * 0.5f, unloadSize, unloadSize).toNearestInt());
    muteIR2Button.setBounds(juce::Rectangle<float>(muteX, secondSlotTop, muteSize, muteSize).toNearestInt());
    ir2PanSlider.setBounds(juce::Rectangle<float>(panX, secondSlotTop + (loaderHeight - panSize) * 0.5f, panSize, panSize).toNearestInt());
    ir2LevelSlider.setBounds(juce::Rectangle<float>(slotLeft, secondSlotTop + loaderHeight + 2.f, levelSliderWidth, levelSliderHeight).toNearestInt());

    lowCutSlider.setBounds(knobBoundsAt(leftColumnCentreX, irKnobsCentreY, knobWidth, knobHeight));
    highCutSlider.setBounds(knobBoundsAt(rightColumnCentreX, irKnobsCentreY, knobWidth, knobHeight));

//    EQ GROUP
    lowEQGainSlider.setBounds(knobBoundsAt(leftColumnCentreX, firstRowCentreY, knobWidth, knobHeight));
    highEQGainSlider.setBounds(knobBoundsAt(rightColumnCentreX, firstRowCentreY, knobWidth, knobHeight));
    midEQGainSlider.setBounds(knobBoundsAt(leftColumnCentreX, secondRowCentreY, knobWidth, knobHeight));
    midEQFreqSlider.setBounds(knobBoundsAt(rightColumnCentreX, secondRowCentreY, knobWidth, knobHeight));

//    DIST GROUP
    const auto saturationKnobWidth = panelWidth * 0.4f;
    const auto saturationKnobHeight = panelHeight * 0.5f;
    const auto saturationKnobsCentreY = contentTop + saturationKnobHeight * 0.5f + panelHeight * 0.005f;
    const auto satModeLabelTop = panelHeight * 0.7f;
    const auto satModeLabelHeight = panelHeight * 0.06f;
    const auto satModeButtonWidth = panelWidth * 0.17f;
    const auto satModeButtonHeight = panelHeight * 0.105f;
    const auto satModeButtonsX = (panelWidth - satModeButtonWidth * 3.f) * 0.5f;
    const auto satModeButtonsTop = satModeLabelTop + satModeLabelHeight + 2.f;

    saturationMixKnob.setBounds(knobBoundsAt(leftColumnCentreX, saturationKnobsCentreY, saturationKnobWidth, saturationKnobHeight));
    saturationKnob.setBounds(knobBoundsAt(rightColumnCentreX, saturationKnobsCentreY, saturationKnobWidth, saturationKnobHeight));
    satModeLabel.setFont(IRFonts::plexMedium(satModeLabelHeight * 0.75f));
    satModeLabel.setBounds(juce::Rectangle<float>(satModeButtonsX, satModeLabelTop, satModeButtonWidth * 3.f, satModeLabelHeight).toNearestInt());
    sat1Button.setBounds(juce::Rectangle<float>(satModeButtonsX, satModeButtonsTop, satModeButtonWidth, satModeButtonHeight).toNearestInt());
    sat2Button.setBounds(juce::Rectangle<float>(satModeButtonsX + satModeButtonWidth - 1.f, satModeButtonsTop, satModeButtonWidth + 1.f, satModeButtonHeight).toNearestInt());
    sat3Button.setBounds(juce::Rectangle<float>(satModeButtonsX + satModeButtonWidth * 2.f - 1.f, satModeButtonsTop, satModeButtonWidth + 1.f, satModeButtonHeight).toNearestInt());

//    DELAY GROUP
    const auto settingsButtonWidth = panelWidth * 0.38f;
    const auto settingsButtonHeight = panelHeight * 0.1f;
    const auto settingsButtonGap = panelHeight * 0.03f;
    const auto settingsTop = secondRowCentreY - (settingsButtonHeight * 2.f + settingsButtonGap) * 0.5f;

    delayTimeKnob.setBounds(knobBoundsAt(leftColumnCentreX, firstRowCentreY, knobWidth, knobHeight));
    delayNoteKnob.setBounds(knobBoundsAt(leftColumnCentreX, firstRowCentreY, knobWidth, knobHeight));
    delayFeedbackKnob.setBounds(knobBoundsAt(rightColumnCentreX, firstRowCentreY, knobWidth, knobHeight));
    delayMixKnob.setBounds(knobBoundsAt(leftColumnCentreX, secondRowCentreY, knobWidth, knobHeight));
    delaySyncButton.setBounds(juce::Rectangle<float>(rightColumnCentreX - settingsButtonWidth * 0.5f, settingsTop, settingsButtonWidth, settingsButtonHeight).toNearestInt());
    delayModeBox.setBounds(juce::Rectangle<float>(rightColumnCentreX - settingsButtonWidth * 0.5f, settingsTop + settingsButtonHeight + settingsButtonGap, settingsButtonWidth, settingsButtonHeight).toNearestInt());

//    FOOTER
    const auto footerTop = bottomRowY + panelHeight + gap;
    const auto footerHeight = boundsFHeight - footerTop - margin;
    footerBounds = juce::Rectangle<float>(margin, footerTop, boundsFWidth - margin * 2.f, footerHeight);

    const auto footerPadding = footerBounds.getWidth() * 0.02f;
    const auto meterWidth = footerHeight * 0.4f;
    const auto meterHeight = footerHeight * 0.88f;
    const auto gainSliderWidth = footerBounds.getWidth() * 0.37f;
    const auto gainSliderHeight = footerHeight * 0.56f;
    const auto footerCentreY = footerBounds.getCentreY();
    const auto inputMeterX = footerBounds.getX() + footerPadding;
    const auto inputSliderX = inputMeterX + meterWidth + gap;
    const auto outputMeterX = footerBounds.getRight() - footerPadding - meterWidth;
    const auto outputSliderX = outputMeterX - gap - gainSliderWidth;

    inputLevelMeter.setBounds(juce::Rectangle<float>(inputMeterX, footerCentreY - meterHeight * 0.5f, meterWidth, meterHeight).toNearestInt());
    inputGainSlider.setBounds(juce::Rectangle<float>(inputSliderX, footerCentreY - gainSliderHeight * 0.5f, gainSliderWidth, gainSliderHeight).toNearestInt());
    outputGainSlider.setBounds(juce::Rectangle<float>(outputSliderX, footerCentreY - gainSliderHeight * 0.5f, gainSliderWidth, gainSliderHeight).toNearestInt());
    outputLevelMeter.setBounds(juce::Rectangle<float>(outputMeterX, footerCentreY - meterHeight * 0.5f, meterWidth, meterHeight).toNearestInt());
    clipLightBounds = juce::Rectangle<float>(inputSliderX + gainSliderWidth, footerTop, outputSliderX - (inputSliderX + gainSliderWidth), footerHeight);

//    POPUPS
    const auto resizeButtonBounds = headerPanel.getResizeButton().getBounds().toFloat();
    const auto popupRowHeight = boundsFHeight * IRLook::rowPOH;
    const auto sizeOptionsWidth = boundsFWidth * 0.2f;
    const auto sizeOptionsHeight = popupRowHeight * resizeOptionsPopup.getNumRows();
    resizeOptionsPopup.setBounds(juce::Rectangle<float>(resizeButtonBounds.getRight() - sizeOptionsWidth, headerHeight, sizeOptionsWidth, sizeOptionsHeight).toNearestInt());
    modalBlocker.setBounds(boundsF.withTop(headerHeight).toNearestInt());
}

void IRFxAudioProcessorEditor::paintOverChildren (juce::Graphics& g)
{
    if (! isAnyPopupVisible())
        return;

    for (const auto* popup : popups)
    {
        if (popup->isVisible())
            g.excludeClipRegion(popup->getBounds());
    }

    g.setColour(IRColors::almostBlack.withAlpha(0.3f));
    g.fillRect(modalBlocker.getBounds());
}

void IRFxAudioProcessorEditor::mouseDown (const juce::MouseEvent& event)
{
    popupClosedOnMouseDown = nullptr;

    for (auto* popup : popups)
    {
        const auto isClickInside = event.eventComponent == popup || popup->isParentOf(event.eventComponent);

        if (popup->isVisible() && ! isClickInside)
        {
            popup->setVisible(false);
            popupClosedOnMouseDown = popup;
        }
    }
}

void IRFxAudioProcessorEditor::componentVisibilityChanged (juce::Component& component)
{
    if (&component == &resizeOptionsPopup)
        headerPanel.getResizeButton().setToggleState(resizeOptionsPopup.isVisible(), juce::dontSendNotification);

    modalBlocker.setVisible(isAnyPopupVisible());
    repaint();
}



void IRFxAudioProcessorEditor::loadIRFile(int irIndex)
{
    fileChooser = std::make_unique<juce::FileChooser> ("Select IR", juce::File::getSpecialLocation(juce::File::userDesktopDirectory), "*.wav");

    auto fileChooserFlags = juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles;

    fileChooser->launchAsync (fileChooserFlags, [this, irIndex] (const juce::FileChooser& fileChooser)
    {
        juce::File selectedFile = fileChooser.getResult();

        if (selectedFile.existsAsFile())
        {
            if (irIndex == 1)
            {
                loadedIRFile1 = std::make_unique<juce::File>(selectedFile);
                audioProcessor.loadIR1(*loadedIRFile1);
                irLoader1Button.setButtonText(loadedIRFile1->getFileName());
                irLoader1Button.setColour(juce::TextButton::ColourIds::textColourOffId, juce::Colours::white);
                ir1LevelSlider.setVisible(true);
            }
            else if (irIndex == 2)
            {
                loadedIRFile2 = std::make_unique<juce::File>(selectedFile);
                audioProcessor.loadIR2(*loadedIRFile2);
                irLoader2Button.setButtonText(loadedIRFile2->getFileName());
                irLoader2Button.setColour(juce::TextButton::ColourIds::textColourOffId, juce::Colours::white);
                ir2LevelSlider.setVisible(true);
            }
        }
        else
        {
            juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "Error", "File Could Not Be Loaded");
        }
    });
}

void IRFxAudioProcessorEditor::restoreLoadedIRFiles()
{
    loadedIRFile1.reset();
    loadedIRFile2.reset();
    irLoader1Button.setButtonText("Load IR1");
    irLoader2Button.setButtonText("Load IR2");
    irLoader1Button.setColour(juce::TextButton::ColourIds::textColourOffId, juce::Colours::white.withAlpha(0.5f));
    irLoader2Button.setColour(juce::TextButton::ColourIds::textColourOffId, juce::Colours::white.withAlpha(0.5f));
    ir1LevelSlider.setVisible(false);
    ir2LevelSlider.setVisible(false);

    auto ir1Path = audioProcessor.apvts.state.getProperty("IR1FilePath", "").toString();
    if (ir1Path.isNotEmpty())
    {
        juce::File file(ir1Path);
        if (file.existsAsFile())
        {
            loadedIRFile1 = std::make_unique<juce::File>(file);
            irLoader1Button.setButtonText(loadedIRFile1->getFileName());
            irLoader1Button.setColour(juce::TextButton::ColourIds::textColourOffId, juce::Colours::white);
            ir1LevelSlider.setVisible(true);
        }
    }

    auto ir2Path = audioProcessor.apvts.state.getProperty("IR2FilePath", "").toString();
    if (ir2Path.isNotEmpty())
    {
        juce::File file(ir2Path);
        if (file.existsAsFile())
        {
            loadedIRFile2 = std::make_unique<juce::File>(file);
            irLoader2Button.setButtonText(loadedIRFile2->getFileName());
            irLoader2Button.setColour(juce::TextButton::ColourIds::textColourOffId, juce::Colours::white);
            ir2LevelSlider.setVisible(true);
        }
    }
}



void IRFxAudioProcessorEditor::timerCallback()
{
//    SAT TYPE
    auto currentSatMode = audioProcessor.saturationModeParam->getIndex();
    sat1Button.setToggleState(currentSatMode == 0, juce::dontSendNotification);
    sat2Button.setToggleState(currentSatMode == 1, juce::dontSendNotification);
    sat3Button.setToggleState(currentSatMode == 2, juce::dontSendNotification);


    if (headerPanel.getOutputMonoStereoBox().getSelectedId() == 2)
    {
        ir1PanSlider.setVisible(true);
        ir2PanSlider.setVisible(true);
    }
    else if (headerPanel.getOutputMonoStereoBox().getSelectedId() == 1)
    {
        ir1PanSlider.setVisible(false);
        ir2PanSlider.setVisible(false);
    }




// === Clipping light logic ===

    bool inClipping = audioProcessor.clipFlagIn.exchange(false);
    bool outClipping = audioProcessor.clipFlagOut.exchange(false);
    if (inClipping)
        inputGainSlider.setClippingStatus(true);
    if (outClipping)
        outputGainSlider.setClippingStatus(true);

    if (inClipping == true || outClipping == true)
    {
        isClippingLightOn = true;
        clipLightHoldCounter = 15; // light stays on for 15 ticks
        clipPopScale = 1.3f;       // pop to 1.3x size when clipping
    }

    if (clipLightHoldCounter > 0)
    {
        --clipLightHoldCounter;

        // Gradually shrink pop effect back to normal
        clipPopScale -= 0.02f;
        if (clipPopScale < 1.0f)
            clipPopScale = 1.0f;
    }
    else
    {
        inputGainSlider.setClippingStatus(false);
        outputGainSlider.setClippingStatus(false);
        isClippingLightOn = false;
        clipPopScale = 1.0f;
    }

    repaint(clipLightBounds.toNearestInt()); // triggers paint() to draw updated light
}

void IRFxAudioProcessorEditor::updateDelaySyncState()
{
    isSyncOn = audioProcessor.delaySyncParam->get();
    delaySyncButton.setToggleState(isSyncOn, juce::dontSendNotification);
    delayTimeKnob.setVisible(!isSyncOn);
    delayNoteKnob.setVisible(isSyncOn);
}

void IRFxAudioProcessorEditor::clipLight(juce::Graphics& g)
{
    const auto lampDiameter = clipLightBounds.getWidth() * 0.3f * clipPopScale;
    const auto lampCentre = clipLightBounds.getCentre().translated(0.f, -clipLightBounds.getHeight() * 0.08f);
    const auto lampBounds = juce::Rectangle<float>(lampDiameter, lampDiameter).withCentre(lampCentre);
    const auto labelBounds = clipLightBounds.withHeight(clipLightBounds.getHeight() * 0.2f).withCentre(clipLightBounds.getCentre().translated(0.f, clipLightBounds.getHeight() * 0.14f));

    g.setColour(isClippingLightOn ? IRColors::clipRed : IRColors::clipRed.withMultipliedBrightness(0.25f));
    g.fillEllipse(lampBounds);

    g.setColour(isClippingLightOn ? IRColors::clipRed : IRColors::mutedText);
    g.setFont(IRFonts::plexMedium(clipLightBounds.getHeight() * 0.1f));
    g.drawText("CLIP", labelBounds, juce::Justification::centred);
}


void IRFxAudioProcessorEditor::setSaturationType(int type)
{
    audioProcessor.saturationModeParam->beginChangeGesture();
    audioProcessor.saturationModeParam->setValueNotifyingHost(audioProcessor.saturationModeParam->convertTo0to1(type));
    audioProcessor.saturationModeParam->endChangeGesture();
}

void IRFxAudioProcessorEditor::updateEditorSize()
{
    const auto editorSize = uiResize.getEditorSize(getScreenBounds());
    setSize(editorSize.getWidth(), editorSize.getHeight());
}

void IRFxAudioProcessorEditor::togglePopup (juce::Component& popup, const std::function<void()>& prepareContent)
{
    if (std::exchange(popupClosedOnMouseDown, nullptr) == &popup)
        return;

    popup.toFront(false);
    popup.setVisible(true);
    prepareContent();
    resized();
}

bool IRFxAudioProcessorEditor::isAnyPopupVisible() const
{
    return std::any_of(popups.begin(), popups.end(), [] (const auto* popup) { return popup->isVisible(); });
}


