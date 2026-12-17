#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

class StutterVerbAudioProcessor : public juce::AudioProcessor
{
public:
    StutterVerbAudioProcessor();
    ~StutterVerbAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "STUTTERVERB"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    void startCapture();
    void triggerPlayPreview();
    bool isCapturing() const { return capturing.load(); }

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    juce::AudioBuffer<float> captureBuffer;
    int captureWritePos = 0;
    int capturedLength = 0;
    std::atomic<bool> capturing { false };
    std::atomic<bool> playingPreview { false };
    int playReadPos = 0;

    juce::AudioBuffer<float> backverbBuffer;
    juce::dsp::Reverb reverb;
    juce::dsp::Reverb::Parameters reverbParams;

    double currentSampleRate = 44100.0;
    int stutterCounter = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StutterVerbAudioProcessor)
};
