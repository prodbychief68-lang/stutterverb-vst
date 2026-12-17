#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

juce::AudioProcessorValueTreeState::ParameterLayout StutterVerbAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "rate", "Rate", juce::NormalisableRange<float> (1.0f, 32.0f, 0.01f), 16.80f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "gate", "Gate", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.53f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "stutterMix", "Stutter Mix", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.50f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "size", "Size", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.75f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "tone", "Tone", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.50f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "backverbMix", "Backverb Mix", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.50f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "morph", "Morph", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.50f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "dryWet", "Dry/Wet", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.50f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "output", "Output", juce::NormalisableRange<float> (0.0f, 2.0f, 0.001f), 1.00f));

    return { params.begin(), params.end() };
}

StutterVerbAudioProcessor::StutterVerbAudioProcessor()
    : AudioProcessor (BusesProperties()
#if ! JucePlugin_IsMidiEffect
#if ! JucePlugin_IsSynth
                      .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
#endif
                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
#endif
                      ),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

void StutterVerbAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate > 0.0 ? sampleRate : 44100.0;
    const int maxCaptureSamples = static_cast<int> (currentSampleRate * 4.0) + 1;
    captureBuffer.setSize (2, juce::jmax (1, maxCaptureSamples));
    captureBuffer.clear();
    captureWritePos = 0;
    previewPlayPos = 0;
    phaseAccumulator = 0.0;
    juce::ignoreUnused (samplesPerBlock);
}

void StutterVerbAudioProcessor::releaseResources()
{
}

bool StutterVerbAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
#if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
#else
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
        && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

#if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
#endif

    return true;
#endif
}

void StutterVerbAudioProcessor::startCapture()
{
    captureWritePos = 0;
    captureBuffer.clear();
    capturing.store (! capturing.load());
}

void StutterVerbAudioProcessor::triggerPlayPreview()
{
    capturing.store (false);
    previewPlayPos = 0;
    previewActive.store (true);
}

bool StutterVerbAudioProcessor::isCapturing() const noexcept
{
    return capturing.load();
}

void StutterVerbAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused (midiMessages);
    juce::ScopedNoDenormals noDenormals;

    const int totalNumInputChannels  = getTotalNumInputChannels();
    const int totalNumOutputChannels = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();

    for (int i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, numSamples);

    const float rateVal        = apvts.getRawParameterValue ("rate")->load();
    const float gateVal        = apvts.getRawParameterValue ("gate")->load();
    const float stutterMixVal  = apvts.getRawParameterValue ("stutterMix")->load();
    const float sizeVal        = apvts.getRawParameterValue ("size")->load();
    const float toneVal        = apvts.getRawParameterValue ("tone")->load();
    const float backverbMixVal = apvts.getRawParameterValue ("backverbMix")->load();
    const float morphVal       = apvts.getRawParameterValue ("morph")->load();
    const float dryWetVal      = apvts.getRawParameterValue ("dryWet")->load();
    const float outputVal      = apvts.getRawParameterValue ("output")->load();

    const int maxCap = captureBuffer.getNumSamples();

    for (int sample = 0; sample < numSamples; ++sample)
    {
        if (capturing.load() && maxCap > 0)
        {
            for (int ch = 0; ch < juce::jmin (2, totalNumInputChannels); ++ch)
            {
                const float inSample = buffer.getSample (ch, sample);
                captureBuffer.setSample (ch, captureWritePos, inSample);
            }

            ++captureWritePos;
            if (captureWritePos >= maxCap)
            {
                captureWritePos = 0;
                capturing.store (false);
            }
        }

        const double step = static_cast<double> (rateVal) / currentSampleRate;
        phaseAccumulator += step;
        if (phaseAccumulator >= 1.0)
            phaseAccumulator -= 1.0;

        const float gateEnv = (static_cast<float> (phaseAccumulator) < gateVal) ? 1.0f : 0.0f;

        for (int ch = 0; ch < totalNumOutputChannels; ++ch)
        {
            const float dry = (ch < totalNumInputChannels) ? buffer.getSample (ch, sample) : 0.0f;

            float capturedSample = 0.0f;
            if (previewActive.load() && maxCap > 0)
            {
                const int srcCh = juce::jmin (ch, captureBuffer.getNumChannels() - 1);
                capturedSample = captureBuffer.getSample (srcCh, previewPlayPos);
            }

            const float baseSignal = (capturedSample != 0.0f) ? capturedSample : dry;
            const float stutterSig = baseSignal * gateEnv * stutterMixVal;

            const int revIndex = (maxCap > 1)
                ? juce::jlimit (0, maxCap - 1, (maxCap - 1) - ((captureWritePos + sample) % maxCap))
                : 0;
            const int srcCh = juce::jmin (ch, captureBuffer.getNumChannels() - 1);
            const float backverbSig = captureBuffer.getSample (srcCh, revIndex)
                                    * (0.25f + 0.75f * sizeVal)
                                    * (0.4f + 0.6f * toneVal)
                                    * backverbMixVal;

            const float wetEngine = stutterSig * (1.0f - morphVal) + backverbSig * morphVal;
            const float mixed = dry * (1.0f - dryWetVal) + wetEngine * dryWetVal;
            buffer.setSample (ch, sample, mixed * outputVal);
        }

        if (previewActive.load() && maxCap > 0)
        {
            ++previewPlayPos;
            if (previewPlayPos >= maxCap)
            {
                previewPlayPos = 0;
                previewActive.store (false);
            }
        }
    }
}

bool StutterVerbAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* StutterVerbAudioProcessor::createEditor()
{
    return new StutterVerbAudioProcessorEditor (*this);
}

void StutterVerbAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void StutterVerbAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new StutterVerbAudioProcessor();
}
