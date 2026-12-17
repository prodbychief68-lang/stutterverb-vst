#include "PluginEditor.h"
#include <cmath>

StutterVerbAudioProcessorEditor::StutterVerbAudioProcessorEditor (StutterVerbAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    const auto cyan   = juce::Colour (0xff00d2ff);
    const auto purple = juce::Colour (0xffb24bf3);
    const auto white  = juce::Colours::white;

    setupKnob (rateSlider,       rateLabel,       "RATE",         cyan);
    setupKnob (gateSlider,       gateLabel,       "GATE",         cyan);
    setupKnob (stutterMixSlider, stutterMixLabel, "STUTTER MIX",  cyan);

    setupKnob (sizeSlider,        sizeLabel,        "SIZE",         purple);
    setupKnob (toneSlider,        toneLabel,        "TONE",         purple);
    setupKnob (backverbMixSlider, backverbMixLabel, "BACKVERB MIX", purple);

    setupKnob (morphSlider,  morphLabel,  "MORPH",   cyan.interpolatedWith (purple, 0.5f));
    setupKnob (dryWetSlider, dryWetLabel, "DRY/WET", white);
    setupKnob (outputSlider, outputLabel, "OUTPUT",  white);

    rateAtt        = std::make_unique<Attachment> (audioProcessor.apvts, "rate", rateSlider);
    gateAtt        = std::make_unique<Attachment> (audioProcessor.apvts, "gate", gateSlider);
    stutterMixAtt  = std::make_unique<Attachment> (audioProcessor.apvts, "stutterMix", stutterMixSlider);

    sizeAtt        = std::make_unique<Attachment> (audioProcessor.apvts, "size", sizeSlider);
    toneAtt        = std::make_unique<Attachment> (audioProcessor.apvts, "tone", toneSlider);
    backverbMixAtt = std::make_unique<Attachment> (audioProcessor.apvts, "backverbMix", backverbMixSlider);

    morphAtt       = std::make_unique<Attachment> (audioProcessor.apvts, "morph", morphSlider);
    dryWetAtt      = std::make_unique<Attachment> (audioProcessor.apvts, "dryWet", dryWetSlider);
    outputAtt      = std::make_unique<Attachment> (audioProcessor.apvts, "output", outputSlider);

    sourceVocalBtn.setRadioGroupId (101);
    sourceInstrumentBtn.setRadioGroupId (101);
    sourceVocalBtn.setClickingTogglesState (true);
    sourceInstrumentBtn.setClickingTogglesState (true);
    sourceVocalBtn.setToggleState (true, juce::dontSendNotification);
    sourceVocalBtn.setColour (juce::TextButton::buttonOnColourId, purple);
    sourceInstrumentBtn.setColour (juce::TextButton::buttonOnColourId, cyan.darker (0.4f));
    addAndMakeVisible (sourceVocalBtn);
    addAndMakeVisible (sourceInstrumentBtn);

    captureBtn.setColour (juce::TextButton::buttonColourId, purple);
    captureBtn.onClick = [this] { audioProcessor.startCapture(); };
    addAndMakeVisible (captureBtn);

    playBtn.setColour (juce::TextButton::buttonColourId, cyan.darker (0.4f));
    playBtn.onClick = [this] { audioProcessor.triggerPlayPreview(); };
    addAndMakeVisible (playBtn);

    previewBtn.setColour (juce::TextButton::buttonColourId, cyan.darker (0.6f));
    previewBtn.onClick = [this] { audioProcessor.triggerPlayPreview(); };
    addAndMakeVisible (previewBtn);

    dragToDawBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff232836));
    dragToDawBtn.onClick = [this] { audioProcessor.triggerPlayPreview(); };
    addAndMakeVisible (dragToDawBtn);

    setSize (780, 560);
    startTimerHz (30);
}

void StutterVerbAudioProcessorEditor::setupKnob (juce::Slider& slider, juce::Label& label,
                                                const juce::String& text, juce::Colour color)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 18);
    slider.setColour (juce::Slider::rotarySliderFillColourId, color);
    slider.setColour (juce::Slider::thumbColourId, color.brighter());
    addAndMakeVisible (slider);

    label.setText (text, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    label.setFont (juce::Font (11.0f, juce::Font::bold));
    addAndMakeVisible (label);
}

void StutterVerbAudioProcessorEditor::timerCallback()
{
    captureBtn.setButtonText (audioProcessor.isCapturing() ? "CAPTURING..." : "CAPTURE");
    repaint (waveformBounds);
}

void StutterVerbAudioProcessorEditor::drawWaveform (juce::Graphics& g, juce::Rectangle<int> area)
{
    g.setColour (juce::Colour (0xff12151e));
    g.fillRoundedRectangle (area.toFloat(), 8.0f);

    g.setColour (juce::Colour (0xff2c3347));
    g.drawRoundedRectangle (area.toFloat().reduced (0.5f), 8.0f, 1.0f);

    auto inner = area.reduced (14, 10);
    float midY = inner.getCentreY();
    float halfH = inner.getHeight() * 0.44f;

    // خط الوسط
    g.setColour (juce::Colour (0xff252b3d));
    g.drawHorizontalLine (static_cast<int> (midY), static_cast<float> (inner.getX()), static_cast<float> (inner.getRight()));

    // موجة جمالية/تفاعلية كتعكس حالة Capture/Preview
    const int numPoints = 140;
    juce::Path waveTop, waveBottom;
    float phaseShift = audioProcessor.isCapturing() ? 0.35f : 0.0f;

    for (int i = 0; i <= numPoints; ++i)
    {
        float normX = static_cast<float> (i) / static_cast<float> (numPoints);
        float x = inner.getX() + normX * inner.getWidth();

        float env = std::sin (normX * juce::MathConstants<float>::pi);
        float amp = env * (0.25f + 0.65f * std::abs (std::sin (normX * 19.0f + phaseShift)))
                        * (sourceVocalBtn.getToggleState() ? 1.0f : 0.78f);

        float yTop = midY - amp * halfH;
        float yBot = midY + amp * halfH;

        if (i == 0)
        {
            waveTop.startNewSubPath (x, yTop);
            waveBottom.startNewSubPath (x, yBot);
        }
        else
        {
            waveTop.lineTo (x, yTop);
            waveBottom.lineTo (x, yBot);
        }
    }

    g.setColour (juce::Colour (0xff00d2ff));
    g.strokePath (waveTop, juce::PathStrokeType (2.0f));

    g.setColour (juce::Colour (0xffb24bf3));
    g.strokePath (waveBottom, juce::PathStrokeType (2.0f));
}

void StutterVerbAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff0e1015));

    // العنوان الفوقاني
    g.setColour (juce::Colours::white);
    g.setFont (juce::Font (22.0f, juce::Font::bold));
    g.drawText ("STUTTERVERB", 24, 14, 300, 28, juce::Justification::left);

    g.setFont (juce::Font (11.0f));
    g.setColour (juce::Colour (0xff8e95a8));
    g.drawText ("VOCAL REVERSE REVERB & STUTTER ENGINE", 24, 40, 420, 16, juce::Justification::left);

    g.setFont (juce::Font (11.0f, juce::Font::bold));
    g.drawText ("SOURCE:", 24, 66, 65, 22, juce::Justification::left);

    // شاشة الـ Waveform
    drawWaveform (g, waveformBounds);

    // بطاقات الأقسام الثلاثة لتحت
    g.setColour (juce::Colour (0xff171a22));
    g.fillRoundedRectangle (20, 242, 236, 296, 10.0f);
    g.fillRoundedRectangle (272, 242, 236, 296, 10.0f);
    g.fillRoundedRectangle (524, 242, 236, 296, 10.0f);

    g.setFont (juce::Font (13.0f, juce::Font::bold));
    g.setColour (juce::Colour (0xff00d2ff));
    g.drawText ("STUTTER ENGINE", 34, 252, 210, 20, juce::Justification::left);

    g.setColour (juce::Colour (0xffb24bf3));
    g.drawText ("BACKVERB ENGINE", 286, 252, 210, 20, juce::Justification::left);

    g.setColour (juce::Colours::lightgrey);
    g.drawText ("MORPH / MASTER", 538, 252, 210, 20, juce::Justification::left);
}

void StutterVerbAudioProcessorEditor::resized()
{
    sourceVocalBtn.setBounds (92, 65, 76, 24);
    sourceInstrumentBtn.setBounds (174, 65, 96, 24);

    waveformBounds = juce::Rectangle<int> (20, 96, 740, 92);

    captureBtn.setBounds (20, 196, 130, 34);
    playBtn.setBounds (245, 196, 110, 34);
    previewBtn.setBounds (365, 196, 110, 34);
    dragToDawBtn.setBounds (630, 196, 130, 34);

    // STUTTER ENGINE (3 knobs + labels)
    rateSlider.setBounds (34, 278, 92, 86);
    rateLabel.setBounds (34, 384, 92, 16);

    gateSlider.setBounds (148, 278, 92, 86);
    gateLabel.setBounds (148, 384, 92, 16);

    stutterMixSlider.setBounds (92, 412, 92, 86);
    stutterMixLabel.setBounds (86, 516, 104, 16);

    // BACKVERB ENGINE (3 knobs + labels)
    sizeSlider.setBounds (286, 278, 92, 86);
    sizeLabel.setBounds (286, 384, 92, 16);

    toneSlider.setBounds (400, 278, 92, 86);
    toneLabel.setBounds (400, 384, 92, 16);

    backverbMixSlider.setBounds (344, 412, 92, 86);
    backverbMixLabel.setBounds (334, 516, 112, 16);

    // MORPH / MASTER (3 knobs + labels)
    morphSlider.setBounds (594, 276, 96, 88);
    morphLabel.setBounds (594, 384, 96, 16);

    dryWetSlider.setBounds (538, 412, 92, 86);
    dryWetLabel.setBounds (538, 516, 92, 16);

    outputSlider.setBounds (654, 412, 92, 86);
    outputLabel.setBounds (654, 516, 92, 16);
}
