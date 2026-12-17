#include "PluginProcessor.h"
#include "PluginEditor.h"

StutterVerbAudioProcessor::StutterVerbAudioProcessor()
    : AudioProcessor (BusesProperties()
        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout StutterVerbAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterInt> ("repeats", "Repeats", 1, 16, 4));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("rate", "Rate (Hz)", 1.0f, 32.0f, 8.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("gate", "Gate", 0.05f, 1.0f, 0.7f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("stutterMix", "Stutter Mix", 0.0f, 1.0f, 0.5f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> ("size", "Verb Size", 0.0f, 1.0f, 0.75f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("tone", "Verb Tone", 0.0f, 1.0f, 0.5f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("width", "Verb Width", 0.0f, 1.0f, 1.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("backverbMix", "Backverb Mix", 0.0f, 1.0f, 0.5f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> ("morph", "Morph Blend", 0.0f, 1.0f, 0.5f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("dryWet", "Dry / Wet", 0.0f, 1.0f, 0.5f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("output", "Output Gain", 0.0f, 2.0f, 1.0f));

    return { params.begin(), params.end() };
}

void StutterVerbAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    const int maxSamples = static_cast<int> (sampleRate * 4.0);

    captureBuffer.setSize (2, maxSamples);
    captureBuffer.clear();
    backverbBuffer.setSize (2, maxSamples);
    backverbBuffer.clear();

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32> (samplesPerBlock);
    spec.numChannels = 2;
    reverb.prepare (spec);
}

bool StutterVerbAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void StutterVerbAudioProcessor::startCapture()
{
    captureBuffer.clear();
    captureWritePos = 0;
    capturedLength = 0;
    capturing.store (true);
}

void StutterVerbAudioProcessor::triggerPlayPreview()
{
    if (capturedLength <= 0) return;

    backverbBuffer.clear();
    for (int ch = 0; ch < 2; ++ch)
    {
        for (int i = 0; i < capturedLength; ++i)
            backverbBuffer.setSample (ch, i, captureBuffer.getSample (ch, capturedLength - 1 - i));
    }

    reverbParams.roomSize = apvts.getRawParameterValue ("size")->load();
    reverbParams.damping  = 1.0f - apvts.getRawParameterValue ("tone")->load();
    reverbParams.width    = apvts.getRawParameterValue ("width")->load();
    reverbParams.wetLevel = 1.0f;
    reverbParams.dryLevel = 0.0f;
    reverb.setParameters (reverbParams);

    juce::dsp::AudioBlock<float> block (backverbBuffer);
    auto subBlock = block.getSubBlock (0, static_cast<size_t> (capturedLength));
    juce::dsp::ProcessContextReplacing<float> context (subBlock);
    reverb.process (context);

    for (int ch = 0; ch < 2; ++ch)
    {
        float* data = backverbBuffer.getWritePointer (ch);
        std::reverse (data, data + capturedLength);
    }

    playReadPos = 0;
    stutterCounter = 0;
    playingPreview.store (true);
}

void StutterVerbAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numChannels = juce::jmin (2, buffer.getNumChannels());

    const float rate       = apvts.getRawParameterValue ("rate")->load();
    const float gate       = apvts.getRawParameterValue ("gate")->load();
    const float stutterMix = apvts.getRawParameterValue ("stutterMix")->load();
    const float backMix    = apvts.getRawParameterValue ("backverbMix")->load();
    const float morph      = apvts.getRawParameterValue ("morph")->load();
    const float dryWet     = apvts.getRawParameterValue ("dryWet")->load();
    const float outGain    = apvts.getRawParameterValue ("output")->load();

    const int sliceLength = juce::jmax (1, static_cast<int> (currentSampleRate / rate));

    for (int i = 0; i < numSamples; ++i)
    {
        if (capturing.load())
        {
            if (captureWritePos < captureBuffer.getNumSamples())
            {
                for (int ch = 0; ch < numChannels; ++ch)
                    captureBuffer.setSample (ch, captureWritePos, buffer.getSample (ch, i));
                ++captureWritePos;
                capturedLength = captureWritePos;
            }
            else
            {
                capturing.store (false);
            }
        }

        if (playingPreview.load() && capturedLength > 0)
        {
            const int slicePos = stutterCounter % sliceLength;
            const bool gateOpen = slicePos < static_cast<int> (sliceLength * gate);
            ++stutterCounter;

            for (int ch = 0; ch < numChannels; ++ch)
            {
                float dry = buffer.getSample (ch, i);
                float stutSample = gateOpen ? captureBuffer.getSample (ch, slicePos % capturedLength) : 0.0f;
                float backSample = backverbBuffer.getSample (ch, playReadPos);

                float wet = (stutSample * stutterMix * (1.0f - morph))
                          + (backSample * backMix * morph);

                buffer.setSample (ch, i, (dry * (1.0f - dryWet) + wet * dryWet) * outGain);
            }

            if (++playReadPos >= capturedLength)
                playingPreview.store (false);
        }
        else
        {
            for (int ch = 0; ch < numChannels; ++ch)
                buffer.setSample (ch, i, buffer.getSample (ch, i) * outGain);
        }
    }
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
    if (xmlState && xmlState->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessorEditor* StutterVerbAudioProcessor::createEditor()
{
    return new StutterVerbAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new StutterVerbAudioProcessor();
}
