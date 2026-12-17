#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

#include <array>
#include <atomic>
#include <cmath>

//==============================================================================
// Parameter IDs (APVTS)
//==============================================================================
namespace ParamIDs
{
    // Stutter engine
    inline constexpr const char* repeats     = "repeats";
    inline constexpr const char* rate        = "rate";
    inline constexpr const char* fadeIn      = "fadeIn";
    inline constexpr const char* pan         = "pan";
    inline constexpr const char* gate        = "gate";
    inline constexpr const char* stutterMix  = "stutterMix";
    inline constexpr const char* quantized   = "quantized";
    inline constexpr const char* syncFree    = "syncFree";     // false = SYNC, true = FREE
    inline constexpr const char* stutterMode = "stutterMode";  // 0 CHOP, 1 GLITCH, 2 ROLL

    // Backverb engine
    inline constexpr const char* length      = "length";
    inline constexpr const char* size        = "size";
    inline constexpr const char* tone        = "tone";
    inline constexpr const char* width       = "width";
    inline constexpr const char* tremolo     = "tremolo";
    inline constexpr const char* lowCut      = "lowCut";
    inline constexpr const char* feedback    = "feedback";
    inline constexpr const char* backverbMix = "backverbMix";
    inline constexpr const char* reverseMode = "reverseMode";  // bool: true = REVERSE, false = FORWARD
    inline constexpr const char* tailOnly    = "tailOnly";
    inline constexpr const char* freezeMode  = "freezeMode";

    // Morph & master
    inline constexpr const char* morph       = "morph";
    inline constexpr const char* dryWet      = "dryWet";
    inline constexpr const char* output      = "output";
    inline constexpr const char* stereoWidth = "stereoWidth";
    inline constexpr const char* matched     = "matched";      // loudness-match amount (auto gain)
    inline constexpr const char* limiterOn   = "limiterOn";
}

//==============================================================================
// Tiny RBJ biquad (no dependency on juce::dsp::IIR so it is trivial to compile)
//==============================================================================
struct Biquad
{
    void reset() noexcept { z1 = 0.0f; z2 = 0.0f; }

    void setLowPass (double sampleRate, double freq, double q = 0.70710678) noexcept
    {
        freq = juce::jlimit (10.0, sampleRate * 0.45, freq);
        const double w0    = juce::MathConstants<double>::twoPi * freq / sampleRate;
        const double cw    = std::cos (w0);
        const double alpha = std::sin (w0) / (2.0 * q);
        const double a0    = 1.0 + alpha;
        setCoefficients (((1.0 - cw) * 0.5) / a0, (1.0 - cw) / a0, ((1.0 - cw) * 0.5) / a0,
                         (-2.0 * cw) / a0, (1.0 - alpha) / a0);
    }

    void setHighPass (double sampleRate, double freq, double q = 0.70710678) noexcept
    {
        freq = juce::jlimit (10.0, sampleRate * 0.45, freq);
        const double w0    = juce::MathConstants<double>::twoPi * freq / sampleRate;
        const double cw    = std::cos (w0);
        const double alpha = std::sin (w0) / (2.0 * q);
        const double a0    = 1.0 + alpha;
        setCoefficients (((1.0 + cw) * 0.5) / a0, (-(1.0 + cw)) / a0, ((1.0 + cw) * 0.5) / a0,
                         (-2.0 * cw) / a0, (1.0 - alpha) / a0);
    }

    float process (float x) noexcept
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }

private:
    void setCoefficients (double nb0, double nb1, double nb2, double na1, double na2) noexcept
    {
        b0 = (float) nb0; b1 = (float) nb1; b2 = (float) nb2;
        a1 = (float) na1; a2 = (float) na2;
    }

    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
    float z1 = 0.0f, z2 = 0.0f;
};

//==============================================================================
// Snapshot of all parameters (so the DSP engine never touches the APVTS)
//==============================================================================
struct StutterParams
{
    int   repeats   = 4;
    float rate      = 8.0f;
    float fadeInMs  = 8.0f;
    float pan       = 0.0f;
    float gate      = 1.0f;
    float mix       = 0.5f;
    bool  quantized = true;
    bool  freeMode  = false;   // false = tempo-synced, true = free running (Hz)
    int   mode      = 0;       // 0 CHOP, 1 GLITCH, 2 ROLL
};

struct BackverbParams
{
    float lengthMs    = 500.0f;
    float size        = 0.6f;
    float tone        = 0.7f;
    float width       = 1.0f;
    float tremolo     = 0.0f;
    float lowCutHz    = 120.0f;
    float feedback    = 0.2f;
    float mix         = 0.5f;
    int   reverseMode = 0;     // 0 REVERSE, 1 FORWARD, 2 PING-PONG
    bool  tailOnly    = true;
    bool  freeze      = false;
};

struct MasterParams
{
    float morph       = 0.5f;
    float dryWet      = 1.0f;
    float outputDb    = 0.0f;
    float stereoWidth = 1.0f;
    float matched     = 0.0f;
    bool  limiterOn   = true;
};

struct EngineParams
{
    StutterParams  stutter;
    BackverbParams backverb;
    MasterParams   master;
    double         bpm = 120.0;
};

//==============================================================================
// DSP engine: Stutter + Backverb (reverse reverb) + Morph + Master
//==============================================================================
class StutterverbEngine
{
public:
    StutterverbEngine() = default;

    void prepare (double newSampleRate, int maxBlockSize);
    void reset();
    void process (juce::AudioBuffer<float>& buffer, const EngineParams& params);

private:
    void processSubBlock (juce::AudioBuffer<float>& buffer, int startSample, int numSamples, const EngineParams& params);

    // stutter
    void processStutter (float* left, float* right, int numSamples, const StutterParams& sp, double bpm);
    void startStutterCycle (const StutterParams& sp, double bpm);
    void beginStutterRepeat (const StutterParams& sp);

    // backverb
    void processBackverb (const float* inL, const float* inR, float* outL, float* outR,
                          int numSamples, const BackverbParams& bp);
    void backverbBoundary (const BackverbParams& bp, int newLength);

    double sampleRate = 44100.0;
    int    maxBlock   = 512;

    // scratch (0-1 dry, 2-3 stutter, 4-5 backverb wet, 6-7 reverb temp)
    juce::AudioBuffer<float> scratch;

    // --- stutter state
    juce::AudioBuffer<float> ring, slice;
    int    ringSize = 0, ringPos = 0, sliceCap = 0, sliceLen = 0;
    bool   stutterActive = false;
    int    repeatIndex = 0, repeatLen = 0, repeatPos = 0;
    double readRate = 1.0;
    bool   repeatReversed = false;
    juce::Random rng;

    // --- backverb state (4 buffers: rec -> prevRec -> reverb W -> prevW)
    std::array<juce::AudioBuffer<float>, 4> bvBuf;
    int  iRec = 0, iPrevRec = 1, iW = 2, iPrevW = 3;
    int  bvCap = 0, bvN = 0, bvPos = 0, nPrevRec = 0, nPrevW = 0;
    bool dirRec = true, dirPrevRec = true, dirW = true, dirPrevW = true, pingState = false;
    juce::Reverb reverb;
    Biquad lpL, lpR, hpL, hpR;
    double lastLpFreq = -1.0, lastHpFreq = -1.0;
    double lfoPhase = 0.0;

    // --- master
    juce::dsp::Limiter<float> limiter;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> outGainSm, dryWetSm;
    bool smoothersReady = false;

    // loudness matching (MATCHED knob)
    float envDry = 0.0f, envWet = 0.0f, matchGain = 1.0f;
    float envCoef = 0.001f, gainCoef = 0.001f;
};

//==============================================================================
// Processor
//==============================================================================
class StutterverbAudioProcessor : public juce::AudioProcessor
{
public:
    StutterverbAudioProcessor();
    ~StutterverbAudioProcessor() override;

    //==========================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override
    {
        const auto& out = layouts.getMainOutputChannelSet();
        if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
            return false;
        return out == layouts.getMainInputChannelSet();
    }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "STUTTERVERB"; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }

    //==========================================================================
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==========================================================================
    // Public API used by the editor
    void startCapture();
    void stopCapture();
    bool isCapturing() const noexcept { return capturing.load(); }

    const juce::AudioBuffer<float>& getCaptureBuffer() const noexcept { return captureBuffer; }
    int getCaptureWritePos() const noexcept { return captureWritePos.load(); }

    void triggerPlayPreview (bool processed = true);
    void stopPreview();
    bool isPreviewPlaying() const noexcept   { return previewActive.load(); }
    bool isPreviewProcessed() const noexcept { return previewProcessed.load(); }
    int  getPreviewPos() const noexcept      { return previewPos.load(); }

    void resetToInitPreset();

    float getOutputLevel (int channel) const noexcept { return channel == 0 ? outLevelL.load() : outLevelR.load(); }

    void setSourceMode (int mode) noexcept { sourceMode.store (mode); }
    int  getSourceMode() const noexcept    { return sourceMode.load(); }

    // Renders the captured audio (optionally through the FX chain) to a 24-bit stereo WAV.
    bool exportCaptureToWav (const juce::File& destination, bool processed);

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    juce::AudioProcessorValueTreeState apvts;

private:
    EngineParams readParams() const;
    void applyPreset (int index);

    static constexpr int    kCaptureCapacity   = 96000 * 10;
    static constexpr double kMaxCaptureSeconds = 10.0;

    StutterverbEngine engine;

    juce::AudioBuffer<float> captureBuffer;
    std::atomic<bool> capturing        { false };
    std::atomic<int>  captureWritePos  { 0 };
    int               captureLimit     = kCaptureCapacity;

    std::atomic<bool> previewActive    { false };
    std::atomic<bool> previewProcessed { true };
    std::atomic<int>  previewPos       { 0 };

    std::atomic<int>  sourceMode       { 0 };   // 0 = VOCAL, 1 = INSTRUMENT
    std::atomic<float> outLevelL       { 0.0f };
    std::atomic<float> outLevelR       { 0.0f };
    std::array<Biquad, 2> captureHighPass;

    double currentSampleRate = 44100.0;
    int    currentProgram    = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StutterverbAudioProcessor)
};
