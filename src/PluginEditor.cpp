#include "PluginEditor.h"

StutterVerbAudioProcessorEditor::StutterVerbAudioProcessorEditor (StutterVerbAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    const auto cyan   = juce::Colour (0xff00d2ff);
    const auto purple = juce::Colour (0xffb24bf3);
    const auto white  = juce::Colours::white;

    setupKnob (rateSlider, cyan);
    setupKnob (gateSlider, cyan);
    setupKnob (stutterMixSlider, cyan);

    setupKnob (sizeSlider, purple);
    setupKnob (toneSlider, purple);
    setupKnob (backverbMixSlider, purple);

    setupKnob (morphSlider, cyan.interpolatedWith (purple, 0.5f));
    setupKnob (dryWetSlider, white);
    setupKnob (outputSlider, white);

    rateAtt        = std::make_unique<Attachment> (audioProcessor.apvts, "rate", rateSlider);
    gateAtt        = std::make_unique<Attachment> (audioProcessor.apvts, "gate", gateSlider);
    stutterMixAtt  = std::make_unique<Attachment> (audioProcessor.apvts, "stutterMix", stutterMixSlider);

    sizeAtt        = std::make_unique<Attachment> (audioProcessor.apvts, "size", sizeSlider);
    toneAtt        = std::make_unique<Attachment> (audioProcessor.apvts, "tone", toneSlider);
    backverbMixAtt = std::make_unique<Attachment> (audioProcessor.apvts, "backverbMix", backverbMixSlider);

    morphAtt       = std::make_unique<Attachment> (audioProcessor.apvts, "morph", morphSlider);
    dryWetAtt      = std::make_unique<Attachment> (audioProcessor.apvts, "dryWet", dryWetSlider);
    outputAtt      = std::make_unique<Attachment> (audioProcessor.apvts, "output", outputSlider);

    captureBtn.setColour (juce::TextButton::buttonColourId, purple);
    captureBtn.onClick = [this] { audioProcessor.startCapture(); };
    addAndMakeVisible (captureBtn);

    playBtn.setColour (juce::TextButton::buttonColourId, cyan.darker (0.4f));
    playBtn.onClick = [this] { audioProcessor.triggerPlayPreview(); };
    addAndMakeVisible (playBtn);

    previewBtn.setColour (juce::TextButton::buttonColourId, cyan.darker (0.6f));
    previewBtn.onClick = [this] { audioProcessor.triggerPlayPreview(); };
    addAndMakeVisible (previewBtn);

    setSize (760, 440);
}

void StutterVerbAudioProcessorEditor::setupKnob (juce::Slider& slider, juce::Colour color)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 56, 18);
    slider.setColour (juce::Slider::rotarySliderFillColourId, color);
    slider.setColour (juce::Slider::thumbColourId, color.brighter());
    addAndMakeVisible (slider);
}

void StutterVerbAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff0e1015));

    g.setColour (juce::Colours::white);
    g.setFont (juce::Font (22.0f, juce::Font::bold));
    g.drawText ("STUTTERVERB", 24, 16, 300, 30, juce::Justification::left);

    g.setFont (juce::Font (12.0f));
    g.setColour (juce::Colours::grey);
    g.drawText ("VOCAL REVERSE REVERB & STUTTER ENGINE", 24, 42, 400, 18, juce::Justification::left);

    g.setColour (juce::Colour (0xff171a22));
    g.fillRoundedRectangle (20, 120, 230, 290, 10.0f);
    g.fillRoundedRectangle (265, 120, 230, 290, 10.0f);
    g.fillRoundedRectangle (510, 120, 230, 290, 10.0f);

    g.setColour (juce::Colour (0xff00d2ff));
    g.setFont (juce::Font (14.0f, juce::Font::bold));
    g.drawText ("STUTTER ENGINE", 35, 132, 200, 20, juce::Justification::left);

    g.setColour (juce::Colour (0xffb24bf3));
    g.drawText ("BACKVERB ENGINE", 280, 132, 200, 20, juce::Justification::left);

    g.setColour (juce::Colours::lightgrey);
    g.drawText ("MORPH / MASTER", 525, 132, 200, 20, juce::Justification::left);
}

void StutterVerbAudioProcessorEditor::resized()
{
    captureBtn.setBounds (20, 74, 110, 34);
    playBtn.setBounds (140, 74, 110, 34);
    previewBtn.setBounds (260, 74, 110, 34);

    rateSlider.setBounds (35, 165, 95, 95);
    gateSlider.setBounds (140, 165, 95, 95);
    stutterMixSlider.setBounds (87, 280, 95, 95);

    sizeSlider.setBounds (280, 165, 95, 95);
    toneSlider.setBounds (385, 165, 95, 95);
    backverbMixSlider.setBounds (332, 280, 95, 95);

    morphSlider.setBounds (575, 165, 100, 100);
    dryWetSlider.setBounds (525, 280, 95, 95);
    outputSlider.setBounds (630, 280, 95, 95);
}
