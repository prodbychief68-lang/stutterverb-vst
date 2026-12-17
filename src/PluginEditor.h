#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

class StutterVerbAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    StutterVerbAudioProcessorEditor (StutterVerbAudioProcessor&);
    ~StutterVerbAudioProcessorEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    StutterVerbAudioProcessor& audioProcessor;

    juce::TextButton captureBtn { "CAPTURE" };
    juce::TextButton playBtn    { "PLAY" };
    juce::TextButton previewBtn { "PREVIEW" };

    juce::Slider rateSlider, gateSlider, stutterMixSlider;
    juce::Slider sizeSlider, toneSlider, backverbMixSlider;
    juce::Slider morphSlider, dryWetSlider, outputSlider;

    using Attachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<Attachment> rateAtt, gateAtt, stutterMixAtt;
    std::unique_ptr<Attachment> sizeAtt, toneAtt, backverbMixAtt;
    std::unique_ptr<Attachment> morphAtt, dryWetAtt, outputAtt;

    void setupKnob (juce::Slider& slider, juce::Colour color);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StutterVerbAudioProcessorEditor)
};
