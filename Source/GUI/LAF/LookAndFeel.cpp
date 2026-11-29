#include "LookAndFeel.h"
#include "../IRLook.h"

const juce::Typeface::Ptr Fonts::typeface = juce::Typeface::createSystemTypefaceFor(BinaryData::LatoMedium_ttf, BinaryData::LatoMedium_ttfSize);

juce::Font Fonts::getFont(float height)
{
    return juce::Font(typeface).withHeight(height);
}
/* For juce 8 onwards
 juce::Font Fonts::getFont(float height)
 {
     return juce::FontOptions(typeface).withMetricsKind(juce::TypefaceMetricsKind::legacy).withHeight(height);
 }

 */

RotaryKnobLookAndFeel::RotaryKnobLookAndFeel()
{
    setColour(juce::Label::textColourId, Colors::Knob::label);
    setColour(juce::Slider::textBoxTextColourId, Colors::Knob::label);
    setColour(juce::Slider::rotarySliderFillColourId, Colors::Knob::trackActive);
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour(juce::CaretComponent::caretColourId, Colors::Knob::caret);
}

juce::Font RotaryKnobLookAndFeel::getLabelFont([[maybe_unused]] juce::Label& label)
{
    return IRFonts::plexMedium(14.f);
}

void RotaryKnobLookAndFeel::drawRotarySlider(juce::Graphics &g, int x, int y, int width, int height, float sliderPos, float rotaryStartAngle, float rotaryEndAngle, juce::Slider &slider)
{
    auto bounds = juce::Rectangle<int>(x, y, width, width).toFloat();
    auto knobRect = bounds.reduced(10.f, 10.f);

    auto path = juce::Path();
    path.addEllipse(knobRect);
    dropShadow.drawForPath(g, path);

    g.setColour(Colors::Knob::outline);
    g.fillEllipse(knobRect);

    auto innerRect = knobRect.reduced(2.f, 2.f);
    auto gradient = juce::ColourGradient(Colors::Knob::gradientTop, 0.f, innerRect.getY(),
                                         Colors::Knob::gradientBottom, 0.f, innerRect.getBottom(), false);
    g.setGradientFill(gradient);
    g.fillEllipse(innerRect);

    auto center = bounds.getCentre();
    auto radius = bounds.getWidth()/2.f;
    auto lineWidth = 3.f;
    auto arcRadius = radius - lineWidth/2.f;

    juce::Path backgroundArc;
    backgroundArc.addCentredArc(center.x, center.y, arcRadius, arcRadius, 0.f, rotaryStartAngle, rotaryEndAngle, true);
    auto strokeType = juce::PathStrokeType(lineWidth, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    g.setColour(Colors::Knob::trackBackground);
    g.strokePath(backgroundArc, strokeType);

    auto dialRadius = innerRect.getHeight() / 2.f - lineWidth;
    auto toAngle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    juce::Point<float> dialStart (center.x + 10.f * std::sin(toAngle), center.y - 10 * std::cos(toAngle));
    juce::Point<float> dialEnd(center.x + dialRadius * std::sin(toAngle),
                               center.y - dialRadius*std::cos(toAngle));
    juce::Path dialPath; //creating path for line between dial start and end points
    dialPath.startNewSubPath(dialStart);
    dialPath.lineTo(dialEnd);
    g.setColour(Colors::Knob::dial);
    g.strokePath(dialPath, strokeType);

    //Adding the fill as the knob moves
    if (slider.isEnabled())
    {
        float fromAngle = rotaryStartAngle;
        if (slider.getProperties()["drawFromMiddle"])
            fromAngle += (rotaryEndAngle - rotaryStartAngle)/2.0f;
        juce::Path valueArc;
        valueArc.addCentredArc(center.x, center.y, arcRadius, arcRadius, 0.f, fromAngle, toAngle,true);
        g.setColour(slider.findColour(juce::Slider::rotarySliderFillColourId));
        g.strokePath(valueArc, strokeType);
    }
}

void RotaryKnobLookAndFeel::fillTextEditorBackground(juce::Graphics& g,[[maybe_unused]] int width, [[maybe_unused]] int height, juce::TextEditor& textEditor)
{
    g.setColour(Colors::Knob::textBoxBackground);
    g.fillRoundedRectangle(textEditor.getLocalBounds().reduced(4, 0).toFloat(), 4.f);
}

class RotaryKnobLabel : public juce::Label
{
public:
    RotaryKnobLabel() : juce::Label() {}

    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override {}

    std::unique_ptr<juce::AccessibilityHandler>createAccessibilityHandler() override
    {
        return createIgnoredAccessibilityHandler(*this);
    }

    juce::TextEditor* createEditorComponent() override
    {
        auto* ed = new juce::TextEditor(getName());
        ed-> applyFontToAllText(getLookAndFeel().getLabelFont(*this));
        copyAllExplicitColoursTo(*ed);

        ed->setBorder(juce::BorderSize<int>());
        ed->setIndents(2, 1);
        ed->setJustification(juce::Justification::centredTop);
        ed->setPopupMenuEnabled(false);
        ed->setInputRestrictions(8);

        return ed;
    }
};

juce::Label* RotaryKnobLookAndFeel::createSliderTextBox(juce::Slider & slider)
{
    auto l = new RotaryKnobLabel();
    l->setJustificationType(juce::Justification::centred);
    l->setKeyboardType(juce::TextInputTarget::decimalKeyboard);
    l->setColour(juce::Label::textColourId, slider.findColour(juce::Slider::textBoxTextColourId));
    l->setColour(juce::TextEditor::textColourId, Colors::Knob::value);
    l->setColour(juce::TextEditor::highlightedTextColourId, Colors::Knob::value);
    l->setColour(juce::TextEditor::highlightColourId, slider.findColour(juce::Slider::rotarySliderFillColourId));
    l->setColour(juce::TextEditor::backgroundColourId, Colors::Knob::textBoxBackground);

    return l;
}


MainLookAndFeel::MainLookAndFeel()
{
    setColour(juce::GroupComponent::textColourId, Colors::Group::label);
    setColour(juce::GroupComponent::outlineColourId, Colors::Group::outline);
}

juce::Font MainLookAndFeel::getLabelFont([[maybe_unused]] juce::Label& label)
{
    return Fonts::getFont();
}

ButtonLookAndFeel::ButtonLookAndFeel()
{
    setColour(juce::TextButton::textColourOffId, IRColors::mutedText);
    setColour(juce::TextButton::textColourOnId, juce::Colours::white);
    setColour(juce::TextButton::buttonColourId, IRColors::insetFill);
    setColour(juce::TextButton::buttonOnColourId, IRColors::accentPink);
}

void ButtonLookAndFeel::drawButtonBackground(juce::Graphics &g, juce::Button &button, const juce::Colour &backgroundColour,
                                             bool shouldDrawButtonAsHighlighted, [[maybe_unused]] bool shouldDrawButtonAsDown)
{
    const auto boundsF = button.getLocalBounds().toFloat().reduced(0.5f);
    const auto isConnectedLeft = button.isConnectedOnLeft();
    const auto isConnectedRight = button.isConnectedOnRight();
    const auto isSegment = isConnectedLeft || isConnectedRight;
    const auto cornerSize = isSegment ? boundsF.getHeight() * 0.5f : 3.f;
    const auto isOn = button.getToggleState();

    juce::Path buttonPath;
    buttonPath.addRoundedRectangle(boundsF.getX(), boundsF.getY(), boundsF.getWidth(), boundsF.getHeight(),
                                   cornerSize, cornerSize, ! isConnectedLeft, ! isConnectedRight, ! isConnectedLeft, ! isConnectedRight);

    g.setColour(shouldDrawButtonAsHighlighted && ! isOn ? backgroundColour.brighter(0.2f) : backgroundColour);
    g.fillPath(buttonPath);

    g.setColour(isOn ? backgroundColour : IRColors::insetOutline);
    g.strokePath(buttonPath, juce::PathStrokeType(1.f));
}

void ButtonLookAndFeel::drawButtonText(juce::Graphics &g, juce::TextButton &button, [[maybe_unused]] bool shouldDrawButtonAsHighlighted, [[maybe_unused]] bool shouldDrawButtonAsDown)
{
    const auto boundsF = button.getLocalBounds().toFloat();
    const auto textBounds = boundsF.reduced(boundsF.getHeight() * 0.3f, 0.f);

    g.setColour(button.findColour(button.getToggleState() ? juce::TextButton::textColourOnId : juce::TextButton::textColourOffId));
    g.setFont(IRFonts::plexMedium(boundsF.getHeight() * 0.45f));
    g.drawText(button.getButtonText(), textBounds, juce::Justification::centred);
}

ComboBoxLookAndFeel::ComboBoxLookAndFeel()
{
    setColour(juce::ComboBox::ColourIds::backgroundColourId, IRColors::presetBoxBackground);
    setColour(juce::ComboBox::ColourIds::textColourId, IRColors::sectionTitleText);
    setColour(juce::ComboBox::ColourIds::outlineColourId, IRColors::presetBoxOutline);
    setColour(juce::ComboBox::ColourIds::arrowColourId, IRColors::iconNormalColor);

    setColour(juce::PopupMenu::backgroundColourId, IRColors::popupBackground);
    setColour(juce::PopupMenu::textColourId, IRColors::sectionTitleText);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, IRColors::presetBoxBackground);
    setColour(juce::PopupMenu::highlightedTextColourId, IRColors::accentPink);
}

void ComboBoxLookAndFeel::drawComboBox(juce::Graphics &g, int width, int height, bool, int, int, int, int, juce::ComboBox &box)
{
    const auto boundsF = juce::Rectangle<float>(0.f, 0.f, (float) width, (float) height);

    g.setColour(box.findColour(juce::ComboBox::backgroundColourId));
    g.fillRect(boundsF);

    g.setColour(box.findColour(juce::ComboBox::outlineColourId));
    g.drawRect(boundsF, 1.f);

    const auto arrowSize = boundsF.getHeight() * 0.14f;
    const auto arrowCentre = juce::Point<float>(boundsF.getRight() - boundsF.getHeight() * 0.5f, boundsF.getCentreY());
    juce::Path arrow;
    arrow.startNewSubPath(arrowCentre.x - arrowSize, arrowCentre.y - arrowSize * 0.5f);
    arrow.lineTo(arrowCentre.x, arrowCentre.y + arrowSize * 0.5f);
    arrow.lineTo(arrowCentre.x + arrowSize, arrowCentre.y - arrowSize * 0.5f);
    g.setColour(box.findColour(juce::ComboBox::arrowColourId));
    g.strokePath(arrow, juce::PathStrokeType(1.6f));
}

juce::Font ComboBoxLookAndFeel::getLabelFont(juce::Label& label)
{
    return IRFonts::plexMedium(label.getHeight() * 0.5f);
}

void ComboBoxLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (1, 1,
                     box.getWidth() - box.getHeight(),
                     box.getHeight() - 2);

    label.setFont (getComboBoxFont (box));
    label.setJustificationType(juce::Justification::centred);
}


