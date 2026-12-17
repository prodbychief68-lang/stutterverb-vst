#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

class StutterVerbAudioProcessorEditor : public juce::AudioProcessorEditor,
                                        private juce::Timer
{
public:
    StutterVerbAudioProcessorEditor (StutterVerbAudioProcessor&);
    ~StutterVerbAudioProcessorEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

private:
    StutterVerbAudioProcessor& audioProcessor;

    juce::Rectangle<int> waveformBounds;

    juce::TextButton sourceVocalBtn      { "VOCAL" };
    juce::TextButton sourceInstrumentBtn { "INSTRUMENT" };

    juce::TextButton captureBtn   { "CAPTURE" };
    juce::TextButton playBtn      { "PLAY" };
    juce::TextButton previewBtn   { "PREVIEW" };
    juce::TextButton dragToDawBtn { "DRAG TO DAW" };

    juce::Slider rateSlider, gateSlider, stutterMixSlider;
    juce::Slider sizeSlider, toneSlider, backverbMixSlider;
    juce::Slider morphSlider, dryWetSlider, outputSlider;

    juce::Label rateLabel, gateLabel, stutterMixLabel;
    juce::Label sizeLabel, toneLabel, backverbMixLabel;
    juce::Label morphLabel, dryWetLabel, outputLabel;

    using Attachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<Attachment> rateAtt, gateAtt, stutterMixAtt;
    std::unique_ptr<Attachment> sizeAtt, toneAtt, backverbMixAtt;
    std::unique_ptr<Attachment> morphAtt, dryWetAtt, outputAtt;

    void setupKnob (juce::Slider& slider, juce::Label& label, const juce::String& text, juce::Colour color);
    void drawWaveform (juce::Graphics& g, juce::Rectangle<int> area);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StutterVerbAudioProcessorEditor)
};
