#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>

class StutterVerbAudioProcessor : public juce::AudioProcessor
{
public:
    StutterVerbAudioProcessor();
    ~StutterVerbAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int index) override { return index == 0 ? "Default" : ""; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    void startCapture();
    void triggerPlayPreview();
    bool isCapturing() const noexcept;

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    double currentSampleRate = 44100.0;
    double phaseAccumulator = 0.0;

    juce::AudioBuffer<float> captureBuffer;
    int captureWritePos = 0;
    int previewPlayPos = 0;

    std::atomic<bool> capturing { false };
    std::atomic<bool> previewActive { false };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StutterVerbAudioProcessor)
};
