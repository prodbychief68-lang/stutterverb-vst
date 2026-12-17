#pragma once

#include "PluginProcessor.h"

#include <functional>
#include <memory>
#include <vector>

//==============================================================================
// Palette
//==============================================================================
namespace Palette
{
    inline const juce::Colour bgTop     { 0xff0a0f1f };
    inline const juce::Colour bgBottom  { 0xff131c38 };
    inline const juce::Colour panel     { 0xff0f1730 };
    inline const juce::Colour panelEdge { 0xff202c52 };
    inline const juce::Colour cyan      { 0xff00d2ff };   // #00d2ff
    inline const juce::Colour purple    { 0xffb24bf3 };   // #b24bf3
    inline const juce::Colour text      { 0xffe8edff };
    inline const juce::Colour textDim   { 0xff8c99c2 };
    inline const juce::Colour rec       { 0xffff3b5c };
}

//==============================================================================
// Look & feel (rotary knobs, pill buttons, LED toggles)
//==============================================================================
class StutterverbLookAndFeel : public juce::LookAndFeel_V4
{
public:
    StutterverbLookAndFeel();

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider& slider) override;

    void drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

    void drawButtonText (juce::Graphics& g, juce::TextButton& button,
                         bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                           bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
};

//==============================================================================
// Rotary knob + caption, attached to an APVTS parameter
//==============================================================================
class KnobControl : public juce::Component
{
public:
    KnobControl (juce::AudioProcessorValueTreeState& state, const juce::String& paramID,
                 const juce::String& labelText, juce::Colour accent, juce::Colour accent2)
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 90, 18);
        slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f,
                                    juce::MathConstants<float>::pi * 2.8f, true);
        slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
        slider.setColour (juce::Slider::textBoxTextColourId, Palette::text);
        slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        slider.getProperties().set ("accent2", (int) accent2.getARGB());
        addAndMakeVisible (slider);

        label.setText (labelText, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setColour (juce::Label::textColourId, Palette::textDim);
        label.setInterceptsMouseClicks (false, false);
        addAndMakeVisible (label);

        attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, paramID, slider);
    }

    void resized() override
    {
        auto r = getLocalBounds();
        label.setBounds (r.removeFromTop (16));
        slider.setBounds (r);
    }

    juce::Slider slider;
    juce::Label  label;

private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

//==============================================================================
// LED style toggle, attached to a bool parameter
//==============================================================================
class ToggleControl : public juce::ToggleButton
{
public:
    ToggleControl (juce::AudioProcessorValueTreeState& state, const juce::String& paramID,
                   const juce::String& buttonLabel, juce::Colour accent)
        : juce::ToggleButton (buttonLabel),
          attachment (state, paramID, *this)
    {
        setColour (juce::ToggleButton::tickColourId, accent);
    }

private:
    juce::AudioProcessorValueTreeState::ButtonAttachment attachment;
};

//==============================================================================
// Segmented selector bound to a choice / bool parameter
//==============================================================================
class SegmentedControl : public juce::Component
{
public:
    SegmentedControl (juce::AudioProcessorValueTreeState& state, const juce::String& paramID,
                      const juce::StringArray& labels, juce::Colour accentColour)
        : items (labels),
          accent (accentColour),
          attachment (*state.getParameter (paramID),
                      [this] (float newValue) { selected = juce::roundToInt (newValue); repaint(); })
    {
        attachment.sendInitialUpdate();
    }

    void paint (juce::Graphics& g) override;

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (items.isEmpty())
            return;

        const int index = juce::jlimit (0, items.size() - 1, (e.x * items.size()) / juce::jmax (1, getWidth()));
        attachment.setValueAsCompleteGesture ((float) index);
    }

private:
    juce::StringArray items;
    juce::Colour accent;
    int selected = 0;
    juce::ParameterAttachment attachment;
};

//==============================================================================
// Button that starts an external drag & drop when dragged
//==============================================================================
class DragToDawButton : public juce::TextButton
{
public:
    explicit DragToDawButton (const juce::String& name) : juce::TextButton (name) {}

    std::function<void()> onDragStart;

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (! dragging && e.getDistanceFromDragStart() > 6 && isEnabled())
        {
            dragging = true;
            if (onDragStart)
                onDragStart();
            dragging = false;
        }
    }

private:
    bool dragging = false;
};

//==============================================================================
// Big waveform display (captured audio, or an animated ghost wave)
//==============================================================================
class WaveformView : public juce::Component, private juce::Timer
{
public:
    explicit WaveformView (StutterverbAudioProcessor& p);
    ~WaveformView() override;

    void paint (juce::Graphics& g) override;
    void mouseEnter (const juce::MouseEvent&) override { hoverTarget = 1.0f; }
    void mouseExit (const juce::MouseEvent&) override  { hoverTarget = 0.0f; }

private:
    void timerCallback() override;

    StutterverbAudioProcessor& processor;
    std::vector<float> colMin, colMax;
    float phase = 0.0f;
    float hoverAmt = 0.0f;
    float hoverTarget = 0.0f;
};

//==============================================================================
// Editor
//==============================================================================
class StutterverbAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit StutterverbAudioProcessorEditor (StutterverbAudioProcessor&);
    ~StutterverbAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void showPresetMenu();
    void stepPreset (int delta);
    void startDragToDaw();

    StutterverbAudioProcessor& audioProcessor;
    StutterverbLookAndFeel lookAndFeel;

    WaveformView waveform;

    // top bar
    juce::TextButton prevButton   { "<" };
    juce::TextButton nextButton   { ">" };
    juce::TextButton presetButton { "INIT PRESET  v" };

    // source
    juce::TextButton vocalButton      { "VOCAL" };
    juce::TextButton instrumentButton { "INSTRUMENT" };
    juce::TextButton captureButton    { "CAPTURE" };
    juce::TextButton playButton       { "PLAY" };
    juce::TextButton previewButton    { "PREVIEW" };
    DragToDawButton  dragButton       { "DRAG TO DAW" };

    // stutter engine
    KnobControl repeatsKnob, rateKnob, fadeInKnob, panKnob, gateKnob;
    SegmentedControl stutterModeSeg, syncFreeSeg;
    ToggleControl quantizedToggle;

    // backverb engine
    KnobControl lengthKnob, sizeKnob, toneKnob, widthKnob, tremoloKnob, lowCutKnob, feedbackKnob;
    SegmentedControl reverseModeSeg;
    ToggleControl tailOnlyToggle, freezeToggle;

    // morph
    KnobControl morphKnob;

    // master
    KnobControl stutterMixKnob, backverbMixKnob, dryWetKnob, outputKnob, stereoWidthKnob;
    ToggleControl limiterToggle;
    juce::TextButton matchedButton { "MATCHED" };
    bool linkingMixes = false;

    // layout rectangles (also used by paint)
    juce::Rectangle<int> topBarArea, sourceArea, stutterArea, morphArea, backverbArea, masterArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StutterverbAudioProcessorEditor)
};
