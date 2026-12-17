#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <vector>

//==============================================================================
// Helpers
//==============================================================================
namespace
{
    juce::AudioParameterFloatAttributes makeAttrs (const juce::String& suffix, float displayScale = 1.0f, int decimals = 0)
    {
        return juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([suffix, displayScale, decimals] (float v, int)
                                          { return juce::String (v * displayScale, decimals) + suffix; })
            .withValueFromStringFunction ([displayScale] (const juce::String& t)
                                          { return t.getFloatValue() / displayScale; });
    }

    const char* const kPresetNames[] = { "INIT PRESET", "VOCAL SWELL", "GLITCH CUT", "ROLL WASH", "FROZEN SPACE" };
    constexpr int kNumPresets = (int) (sizeof (kPresetNames) / sizeof (kPresetNames[0]));
}

//==============================================================================
// Parameter layout
//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout StutterverbAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    auto pid = [] (const char* id) { return juce::ParameterID { id, 1 }; };
    using Range = juce::NormalisableRange<float>;

    // ---------------- Stutter engine
    layout.add (std::make_unique<juce::AudioParameterInt> (pid (ParamIDs::repeats), "Repeats", 1, 16, 4));

    layout.add (std::make_unique<juce::AudioParameterFloat> (pid (ParamIDs::rate), "Rate",
                    Range (1.0f, 32.0f, 0.01f, 0.5f), 8.0f, makeAttrs ("x", 1.0f, 1)));

    layout.add (std::make_unique<juce::AudioParameterFloat> (pid (ParamIDs::fadeIn), "Fade In",
                    Range (0.0f, 500.0f, 0.1f, 0.5f), 8.0f, makeAttrs (" ms", 1.0f, 0)));

    layout.add (std::make_unique<juce::AudioParameterFloat> (pid (ParamIDs::pan), "Pan",
                    Range (-1.0f, 1.0f, 0.001f), 0.0f,
                    juce::AudioParameterFloatAttributes()
                        .withStringFromValueFunction ([] (float v, int)
                        {
                            if (std::abs (v) < 0.01f)
                                return juce::String ("C");
                            return juce::String (juce::roundToInt (std::abs (v) * 100.0f)) + (v < 0.0f ? " L" : " R");
                        })
                        .withValueFromStringFunction ([] (const juce::String& t)
                        {
                            const auto s = t.trim().toUpperCase();
                            if (s == "C")
                                return 0.0f;
                            float amount = s.getFloatValue() / 100.0f;
                            if (s.contains ("L"))
                                amount = -amount;
                            return juce::jlimit (-1.0f, 1.0f, amount);
                        })));

    layout.add (std::make_unique<juce::AudioParameterFloat> (pid (ParamIDs::gate), "Gate",
                    Range (0.05f, 1.0f, 0.001f), 1.0f, makeAttrs (" %", 100.0f, 0)));

    layout.add (std::make_unique<juce::AudioParameterFloat> (pid (ParamIDs::stutterMix), "Stutter Mix",
                    Range (0.0f, 1.0f, 0.001f), 0.5f, makeAttrs (" %", 100.0f, 0)));

    layout.add (std::make_unique<juce::AudioParameterBool> (pid (ParamIDs::quantized), "Quantized", true));
    layout.add (std::make_unique<juce::AudioParameterBool> (pid (ParamIDs::syncFree),  "Sync / Free", false));

    layout.add (std::make_unique<juce::AudioParameterChoice> (pid (ParamIDs::stutterMode), "Stutter Mode",
                    juce::StringArray { "CHOP", "GLITCH", "ROLL" }, 0));

    // ---------------- Backverb engine
    layout.add (std::make_unique<juce::AudioParameterFloat> (pid (ParamIDs::length), "Length",
                    Range (100.0f, 2000.0f, 1.0f, 0.5f), 500.0f, makeAttrs (" ms", 1.0f, 0)));

    layout.add (std::make_unique<juce::AudioParameterFloat> (pid (ParamIDs::size), "Size",
                    Range (0.0f, 1.0f, 0.001f), 0.6f, makeAttrs (" %", 100.0f, 0)));

    layout.add (std::make_unique<juce::AudioParameterFloat> (pid (ParamIDs::tone), "Tone",
                    Range (0.0f, 1.0f, 0.001f), 0.7f, makeAttrs (" %", 100.0f, 0)));

    layout.add (std::make_unique<juce::AudioParameterFloat> (pid (ParamIDs::width), "Width",
                    Range (0.0f, 1.0f, 0.001f), 1.0f, makeAttrs (" %", 100.0f, 0)));

    layout.add (std::make_unique<juce::AudioParameterFloat> (pid (ParamIDs::tremolo), "Tremolo",
                    Range (0.0f, 1.0f, 0.001f), 0.0f,
                    juce::AudioParameterFloatAttributes()
                        .withStringFromValueFunction ([] (float v, int)
                        {
                            if (v < 0.005f)
                                return juce::String ("OFF");
                            return juce::String (juce::roundToInt (v * 100.0f)) + " %";
                        })
                        .withValueFromStringFunction ([] (const juce::String& t)
                        {
                            if (t.trim().toUpperCase() == "OFF")
                                return 0.0f;
                            return juce::jlimit (0.0f, 1.0f, t.getFloatValue() / 100.0f);
                        })));

    layout.add (std::make_unique<juce::AudioParameterFloat> (pid (ParamIDs::lowCut), "Low Cut",
                    Range (20.0f, 1000.0f, 1.0f, 0.4f), 120.0f, makeAttrs (" Hz", 1.0f, 0)));

    layout.add (std::make_unique<juce::AudioParameterFloat> (pid (ParamIDs::feedback), "Feedback",
                    Range (0.0f, 0.9f, 0.001f), 0.2f, makeAttrs (" %", 100.0f, 0)));

    layout.add (std::make_unique<juce::AudioParameterFloat> (pid (ParamIDs::backverbMix), "Backverb Mix",
                    Range (0.0f, 1.0f, 0.001f), 0.5f, makeAttrs (" %", 100.0f, 0)));

    layout.add (std::make_unique<juce::AudioParameterBool> (pid (ParamIDs::reverseMode), "Reverse", true));

    layout.add (std::make_unique<juce::AudioParameterBool> (pid (ParamIDs::tailOnly),   "Tail Only", true));
    layout.add (std::make_unique<juce::AudioParameterBool> (pid (ParamIDs::freezeMode), "Freeze", false));

    // ---------------- Morph & master
    layout.add (std::make_unique<juce::AudioParameterFloat> (pid (ParamIDs::morph), "Morph",
                    Range (0.0f, 1.0f, 0.001f), 0.5f,
                    juce::AudioParameterFloatAttributes()
                        .withStringFromValueFunction ([] (float v, int)
                        {
                            if (v < 0.02f) return juce::String ("STUTTER");
                            if (v > 0.98f) return juce::String ("BACKVERB");
                            return juce::String (juce::roundToInt (v * 100.0f)) + " %";
                        })
                        .withValueFromStringFunction ([] (const juce::String& t)
                        {
                            const auto s = t.trim().toUpperCase();
                            if (s.startsWith ("STUT")) return 0.0f;
                            if (s.startsWith ("BACK")) return 1.0f;
                            return juce::jlimit (0.0f, 1.0f, s.getFloatValue() / 100.0f);
                        })));

    layout.add (std::make_unique<juce::AudioParameterFloat> (pid (ParamIDs::dryWet), "Dry/Wet",
                    Range (0.0f, 1.0f, 0.001f), 1.0f, makeAttrs (" %", 100.0f, 0)));

    layout.add (std::make_unique<juce::AudioParameterFloat> (pid (ParamIDs::output), "Output",
                    Range (-24.0f, 12.0f, 0.1f), 0.0f, makeAttrs (" dB", 1.0f, 1)));

    layout.add (std::make_unique<juce::AudioParameterFloat> (pid (ParamIDs::stereoWidth), "Stereo Width",
                    Range (0.0f, 2.0f, 0.001f), 1.0f, makeAttrs (" %", 100.0f, 0)));

    layout.add (std::make_unique<juce::AudioParameterFloat> (pid (ParamIDs::matched), "Matched",
                    Range (0.0f, 1.0f, 0.001f), 0.0f,
                    juce::AudioParameterFloatAttributes()
                        .withStringFromValueFunction ([] (float v, int)
                        {
                            if (v < 0.005f)
                                return juce::String ("OFF");
                            return juce::String (juce::roundToInt (v * 100.0f)) + " %";
                        })
                        .withValueFromStringFunction ([] (const juce::String& t)
                        {
                            if (t.trim().toUpperCase() == "OFF")
                                return 0.0f;
                            return juce::jlimit (0.0f, 1.0f, t.getFloatValue() / 100.0f);
                        })));

    layout.add (std::make_unique<juce::AudioParameterBool> (pid (ParamIDs::limiterOn), "Limiter", true));

    return layout;
}

//==============================================================================
// StutterverbEngine
//==============================================================================
void StutterverbEngine::prepare (double newSampleRate, int maxBlockSize)
{
    sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;
    maxBlock   = juce::jmax (16, maxBlockSize);

    ringSize = (int) (sampleRate * 6.0) + 8;
    sliceCap = (int) (sampleRate * 5.0);
    ring.setSize (2, ringSize);
    slice.setSize (2, sliceCap);

    bvCap = (int) (sampleRate * 2.0) + 64;
    for (auto& b : bvBuf)
        b.setSize (2, bvCap);

    scratch.setSize (8, maxBlock);

    reverb.setSampleRate (sampleRate);

    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) maxBlock, 2 };
    limiter.prepare (spec);
    limiter.setThreshold (-0.5f);
    limiter.setRelease (80.0f);

    outGainSm.reset (sampleRate, 0.03);
    dryWetSm.reset (sampleRate, 0.03);

    envCoef  = 1.0f - (float) std::exp (-1.0 / (0.25 * sampleRate));
    gainCoef = 1.0f - (float) std::exp (-1.0 / (0.08 * sampleRate));

    reset();
}

void StutterverbEngine::reset()
{
    ring.clear();
    slice.clear();
    for (auto& b : bvBuf)
        b.clear();
    scratch.clear();

    ringPos = 0;
    sliceLen = 0;
    stutterActive = false;
    repeatIndex = repeatLen = repeatPos = 0;
    readRate = 1.0;
    repeatReversed = false;

    iRec = 0; iPrevRec = 1; iW = 2; iPrevW = 3;
    bvN = bvPos = nPrevRec = nPrevW = 0;
    dirRec = dirPrevRec = dirW = dirPrevW = true;
    pingState = false;

    reverb.reset();
    lpL.reset(); lpR.reset(); hpL.reset(); hpR.reset();
    lastLpFreq = lastHpFreq = -1.0;
    lfoPhase = 0.0;

    limiter.reset();
    smoothersReady = false;
    envDry = envWet = 0.0f;
    matchGain = 1.0f;
}

void StutterverbEngine::process (juce::AudioBuffer<float>& buffer, const EngineParams& params)
{
    if (buffer.getNumChannels() <= 0 || buffer.getNumSamples() <= 0 || ringSize <= 0)
        return;

    const int total = buffer.getNumSamples();
    int offset = 0;

    while (offset < total)
    {
        const int n = juce::jmin (maxBlock, total - offset);
        processSubBlock (buffer, offset, n, params);
        offset += n;
    }
}

void StutterverbEngine::processSubBlock (juce::AudioBuffer<float>& buffer, int startSample, int n, const EngineParams& p)
{
    const int numCh = buffer.getNumChannels();

    float* dL = scratch.getWritePointer (0);
    float* dR = scratch.getWritePointer (1);
    float* sL = scratch.getWritePointer (2);
    float* sR = scratch.getWritePointer (3);
    float* bL = scratch.getWritePointer (4);
    float* bR = scratch.getWritePointer (5);

    const float* inL = buffer.getReadPointer (0, startSample);
    const float* inR = numCh > 1 ? buffer.getReadPointer (1, startSample) : inL;

    juce::FloatVectorOperations::copy (dL, inL, n);
    juce::FloatVectorOperations::copy (dR, inR, n);
    juce::FloatVectorOperations::copy (sL, inL, n);
    juce::FloatVectorOperations::copy (sR, inR, n);

    // --- the two engines (both fed from the same dry signal)
    processStutter (sL, sR, n, p.stutter, p.bpm);
    processBackverb (dL, dR, bL, bR, n, p.backverb);

    // --- morph + master
    const float targetGain = juce::Decibels::decibelsToGain (juce::jlimit (-24.0f, 12.0f, p.master.outputDb));
    const float targetWet  = juce::jlimit (0.0f, 1.0f, p.master.dryWet);

    if (! smoothersReady)
    {
        outGainSm.setCurrentAndTargetValue (targetGain);
        dryWetSm.setCurrentAndTargetValue (targetWet);
        smoothersReady = true;
    }
    outGainSm.setTargetValue (targetGain);
    dryWetSm.setTargetValue (targetWet);

    const float morph = juce::jlimit (0.0f, 1.0f, p.master.morph);
    const float bvMix = juce::jlimit (0.0f, 1.0f, p.backverb.mix);
    const float width = juce::jlimit (0.0f, 2.0f, p.master.stereoWidth);

    for (int i = 0; i < n; ++i)
    {
        const float sl = sL[i];
        const float sr = sR[i];
        const float bl = dL[i] + bL[i] * bvMix;
        const float br = dR[i] + bR[i] * bvMix;

        float wl = sl + (bl - sl) * morph;
        float wr = sr + (br - sr) * morph;

        // MATCHED: automatic loudness match of the wet bus to the dry signal
        if (p.master.matched > 0.001f)
        {
            const float dryPow = 0.5f * (dL[i] * dL[i] + dR[i] * dR[i]);
            const float wetPow = 0.5f * (wl * wl + wr * wr);
            envDry += envCoef * (dryPow - envDry);
            envWet += envCoef * (wetPow - envWet);

            float target = 1.0f;
            if (envDry > 1.0e-7f && envWet > 1.0e-9f)
                target = juce::jlimit (0.25f, 4.0f, std::sqrt (envDry / envWet));

            matchGain += gainCoef * (target - matchGain);
            const float comp = 1.0f + juce::jlimit (0.0f, 1.0f, p.master.matched) * (matchGain - 1.0f);
            wl *= comp;
            wr *= comp;
        }

        const float dw = dryWetSm.getNextValue();
        const float ol = dL[i] + (wl - dL[i]) * dw;
        const float orr = dR[i] + (wr - dR[i]) * dw;

        const float mid  = 0.5f * (ol + orr);
        const float side = 0.5f * (ol - orr) * width;
        const float g    = outGainSm.getNextValue();

        sL[i] = (mid + side) * g;
        sR[i] = (mid - side) * g;
    }

    if (p.master.limiterOn)
    {
        float* chans[2] = { sL, sR };
        juce::dsp::AudioBlock<float> block (chans, 2, (size_t) n);
        juce::dsp::ProcessContextReplacing<float> context (block);
        limiter.process (context);

        for (int i = 0; i < n; ++i)
        {
            sL[i] = juce::jlimit (-0.999f, 0.999f, sL[i]);
            sR[i] = juce::jlimit (-0.999f, 0.999f, sR[i]);
        }
    }

    // --- write back
    float* outL = buffer.getWritePointer (0, startSample);
    if (numCh > 1)
    {
        juce::FloatVectorOperations::copy (outL, sL, n);
        juce::FloatVectorOperations::copy (buffer.getWritePointer (1, startSample), sR, n);
    }
    else
    {
        for (int i = 0; i < n; ++i)
            outL[i] = 0.5f * (sL[i] + sR[i]);
    }
}

//------------------------------------------------------------------------------
// Stutter
//------------------------------------------------------------------------------
void StutterverbEngine::startStutterCycle (const StutterParams& sp, double bpm)
{
    double rate = juce::jmax (0.25, (double) sp.rate);
    if (sp.quantized)
        rate = std::pow (2.0, std::round (std::log2 (rate)));

    double lengthSamples;
    if (sp.freeMode)
        lengthSamples = sampleRate / rate;
    else
        lengthSamples = (4.0 / rate) * (60.0 / juce::jmax (20.0, bpm)) * sampleRate;

    const int maxLen = juce::jmin (sliceCap, ringSize - 1);
    sliceLen = juce::jlimit (64, maxLen, (int) lengthSamples);

    int src = ringPos - sliceLen;
    if (src < 0)
        src += ringSize;

    const float* rl = ring.getReadPointer (0);
    const float* rr = ring.getReadPointer (1);
    float* sl = slice.getWritePointer (0);
    float* sr = slice.getWritePointer (1);

    for (int k = 0; k < sliceLen; ++k)
    {
        sl[k] = rl[src];
        sr[k] = rr[src];
        if (++src >= ringSize)
            src = 0;
    }
}

void StutterverbEngine::beginStutterRepeat (const StutterParams& sp)
{
    repeatPos      = 0;
    repeatReversed = false;
    readRate       = 1.0;
    repeatLen      = sliceLen;

    switch (sp.mode)
    {
        case 1: // GLITCH: random direction / speed per repeat
        {
            repeatReversed = rng.nextFloat() < 0.4f;
            const float r = rng.nextFloat();
            readRate = r < 0.2f ? 2.0 : (r < 0.4f ? 0.5 : 1.0);
            break;
        }
        case 2: // ROLL: every repeat is shorter than the previous one
            repeatLen = juce::jmax (128, (int) ((double) sliceLen * std::pow (0.8, (double) repeatIndex)));
            break;
        default: // CHOP
            break;
    }
}

void StutterverbEngine::processStutter (float* left, float* right, int numSamples, const StutterParams& sp, double bpm)
{
    float* ringL = ring.getWritePointer (0);
    float* ringR = ring.getWritePointer (1);
    const float* sliceL = slice.getReadPointer (0);
    const float* sliceR = slice.getReadPointer (1);

    const float  mix = juce::jlimit (0.0f, 1.0f, sp.mix);
    const double fadeInSamples = juce::jmax (0.0005 * sampleRate, (double) sp.fadeInMs * 0.001 * sampleRate);
    const double rampSamples   = juce::jmax (1.0, 0.002 * sampleRate);
    const float  panAmount     = juce::jlimit (-1.0f, 1.0f, sp.pan);
    const int    numRepeats    = juce::jmax (1, sp.repeats);

    for (int i = 0; i < numSamples; ++i)
    {
        const float dryL = left[i];
        const float dryR = right[i];

        ringL[ringPos] = dryL;
        ringR[ringPos] = dryR;
        if (++ringPos >= ringSize)
            ringPos = 0;

        if (mix < 0.0005f)
        {
            stutterActive = false;
            continue;
        }

        if (! stutterActive)
        {
            stutterActive = true;
            repeatIndex = numRepeats;   // force a new cycle
            repeatPos = 0;
            repeatLen = 0;
        }

        if (repeatPos >= repeatLen)
        {
            ++repeatIndex;
            if (repeatIndex >= numRepeats)
            {
                startStutterCycle (sp, bpm);
                repeatIndex = 0;
            }
            beginStutterRepeat (sp);
        }

        // read position inside the frozen slice
        double readIdx = (double) repeatPos * readRate;
        readIdx -= std::floor (readIdx / (double) sliceLen) * (double) sliceLen;
        if (repeatReversed)
            readIdx = juce::jmax (0.0, (double) (sliceLen - 1) - readIdx);

        const int   i0   = juce::jlimit (0, sliceLen - 1, (int) readIdx);
        const int   i1   = (i0 + 1 >= sliceLen) ? 0 : i0 + 1;
        const float frac = (float) (readIdx - (double) i0);

        const float wetL = sliceL[i0] + frac * (sliceL[i1] - sliceL[i0]);
        const float wetR = sliceR[i0] + frac * (sliceR[i1] - sliceR[i0]);

        // envelope: fade-in + gate + short release
        const double pos     = (double) repeatPos;
        const double gateLen = juce::jmax (1.0, (double) juce::jlimit (0.02f, 1.0f, sp.gate) * (double) repeatLen);
        float env = (float) juce::jmin (1.0, pos / fadeInSamples);
        env *= (float) juce::jlimit (0.0, 1.0, (gateLen - pos) / rampSamples);

        // ping-pong pan
        const float p  = panAmount * ((repeatIndex & 1) != 0 ? 1.0f : -1.0f);
        const float gl = p > 0.0f ? 1.0f - p : 1.0f;
        const float gr = p < 0.0f ? 1.0f + p : 1.0f;

        left[i]  = dryL + (wetL * env * gl - dryL) * mix;
        right[i] = dryR + (wetR * env * gr - dryR) * mix;

        ++repeatPos;
    }
}

//------------------------------------------------------------------------------
// Backverb (true reverse reverb: record -> reverse -> reverb -> reverse)
//------------------------------------------------------------------------------
void StutterverbEngine::backverbBoundary (const BackverbParams& bp, int newLength)
{
    if (bvN > 0)
    {
        // reverb output buffer that has just been completed becomes the playback buffer
        std::swap (iW, iPrevW);
        nPrevW  = bvN;
        dirPrevW = dirW;

        // freshly recorded chunk becomes the reverb input (unless frozen)
        if (! bp.freeze)
        {
            std::swap (iRec, iPrevRec);
            nPrevRec   = bvN;
            dirPrevRec = dirRec;
        }
    }

    bvN   = newLength;
    bvPos = 0;
    dirW  = dirPrevRec;

    switch (bp.reverseMode)
    {
        case 1:  dirRec = false; break;
        case 2:  pingState = ! pingState; dirRec = pingState; break;
        default: dirRec = true; break;
    }
}

void StutterverbEngine::processBackverb (const float* inL, const float* inR, float* outL, float* outR,
                                         int numSamples, const BackverbParams& bp)
{
    const int newLength = juce::jlimit (64, bvCap, (int) ((double) bp.lengthMs * 0.001 * sampleRate));

    // --- filters (only recompute when needed)
    const double lpFreq = 500.0 * std::pow (36.0, (double) juce::jlimit (0.0f, 1.0f, bp.tone));
    if (std::abs (lpFreq - lastLpFreq) > 0.5)
    {
        lpL.setLowPass (sampleRate, lpFreq);
        lpR.setLowPass (sampleRate, lpFreq);
        lastLpFreq = lpFreq;
    }
    const double hpFreq = (double) juce::jlimit (20.0f, 1000.0f, bp.lowCutHz);
    if (std::abs (hpFreq - lastHpFreq) > 0.25)
    {
        hpL.setHighPass (sampleRate, hpFreq);
        hpR.setHighPass (sampleRate, hpFreq);
        lastHpFreq = hpFreq;
    }

    // --- reverb
    juce::Reverb::Parameters rp;
    rp.roomSize   = 0.2f + 0.78f * juce::jlimit (0.0f, 1.0f, bp.size);
    rp.damping    = 0.35f;
    rp.wetLevel   = 0.33f;
    rp.dryLevel   = bp.tailOnly ? 0.0f : 0.5f;
    rp.width      = juce::jlimit (0.0f, 1.0f, bp.width);
    rp.freezeMode = 0.0f;
    reverb.setParameters (rp);

    const float  fb      = juce::jlimit (0.0f, 0.9f, bp.feedback);
    const float  trem    = juce::jlimit (0.0f, 1.0f, bp.tremolo);
    const double lfoInc  = juce::MathConstants<double>::twoPi * 5.0 / sampleRate;

    float* tmpL = scratch.getWritePointer (6);
    float* tmpR = scratch.getWritePointer (7);

    int done = 0;
    while (done < numSamples)
    {
        if (bvPos >= bvN)
            backverbBoundary (bp, newLength);

        const int seg = juce::jmin (numSamples - done, bvN - bvPos);

        // ---- stage 3: playback of the previous reverb output (reversed again)
        {
            const float* wl = bvBuf[(size_t) iPrevW].getReadPointer (0);
            const float* wr = bvBuf[(size_t) iPrevW].getReadPointer (1);

            for (int i = 0; i < seg; ++i)
            {
                float l = 0.0f, r = 0.0f;
                if (nPrevW > 0)
                {
                    const int k   = (bvPos + i) % nPrevW;
                    const int idx = dirPrevW ? (nPrevW - 1 - k) : k;
                    l = wl[idx];
                    r = wr[idx];
                }

                l = hpL.process (lpL.process (l));
                r = hpR.process (lpR.process (r));

                const float g = 1.0f - trem * 0.5f * (1.0f + (float) std::sin (lfoPhase));
                lfoPhase += lfoInc;
                if (lfoPhase > juce::MathConstants<double>::twoPi)
                    lfoPhase -= juce::MathConstants<double>::twoPi;

                outL[done + i] = l * g;
                outR[done + i] = r * g;
            }
        }

        // ---- stage 1: record the live input (plus feedback) unless frozen
        if (! bp.freeze)
        {
            float* rl = bvBuf[(size_t) iRec].getWritePointer (0);
            float* rr = bvBuf[(size_t) iRec].getWritePointer (1);

            for (int i = 0; i < seg; ++i)
            {
                float xl = inL[done + i] + fb * outL[done + i];
                float xr = inR[done + i] + fb * outR[done + i];
                if (fb > 0.01f)
                {
                    xl = std::tanh (xl);
                    xr = std::tanh (xr);
                }
                rl[bvPos + i] = xl;
                rr[bvPos + i] = xr;
            }
        }

        // ---- stage 2: feed the previous chunk (reversed) into the reverb
        {
            const float* pl = bvBuf[(size_t) iPrevRec].getReadPointer (0);
            const float* pr = bvBuf[(size_t) iPrevRec].getReadPointer (1);

            for (int i = 0; i < seg; ++i)
            {
                if (nPrevRec > 0)
                {
                    const int k   = (bvPos + i) % nPrevRec;
                    const int idx = dirPrevRec ? (nPrevRec - 1 - k) : k;
                    tmpL[i] = pl[idx];
                    tmpR[i] = pr[idx];
                }
                else
                {
                    tmpL[i] = 0.0f;
                    tmpR[i] = 0.0f;
                }
            }

            reverb.processStereo (tmpL, tmpR, seg);

            float* wl = bvBuf[(size_t) iW].getWritePointer (0);
            float* wr = bvBuf[(size_t) iW].getWritePointer (1);
            for (int i = 0; i < seg; ++i)
            {
                wl[bvPos + i] = tmpL[i];
                wr[bvPos + i] = tmpR[i];
            }
        }

        bvPos += seg;
        done  += seg;
    }
}

//==============================================================================
// StutterverbAudioProcessor
//==============================================================================
StutterverbAudioProcessor::StutterverbAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STUTTERVERB", createParameterLayout())
{
    captureBuffer.setSize (2, kCaptureCapacity);
    captureBuffer.clear();
}

StutterverbAudioProcessor::~StutterverbAudioProcessor() = default;

void StutterverbAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    engine.prepare (sampleRate, juce::jmax (16, samplesPerBlock));

    captureLimit = juce::jmin (kCaptureCapacity, (int) (sampleRate * kMaxCaptureSeconds));
    for (auto& f : captureHighPass)
    {
        f.setHighPass (sampleRate, 70.0);
        f.reset();
    }
}

void StutterverbAudioProcessor::releaseResources()
{
}

EngineParams StutterverbAudioProcessor::readParams() const
{
    auto get = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };

    EngineParams p;

    p.stutter.repeats   = juce::roundToInt (get (ParamIDs::repeats));
    p.stutter.rate      = get (ParamIDs::rate);
    p.stutter.fadeInMs  = get (ParamIDs::fadeIn);
    p.stutter.pan       = get (ParamIDs::pan);
    p.stutter.gate      = get (ParamIDs::gate);
    p.stutter.mix       = get (ParamIDs::stutterMix);
    p.stutter.quantized = get (ParamIDs::quantized) > 0.5f;
    p.stutter.freeMode  = get (ParamIDs::syncFree) > 0.5f;
    p.stutter.mode      = juce::roundToInt (get (ParamIDs::stutterMode));

    p.backverb.lengthMs    = get (ParamIDs::length);
    p.backverb.size        = get (ParamIDs::size);
    p.backverb.tone        = get (ParamIDs::tone);
    p.backverb.width       = get (ParamIDs::width);
    p.backverb.tremolo     = get (ParamIDs::tremolo);
    p.backverb.lowCutHz    = get (ParamIDs::lowCut);
    p.backverb.feedback    = get (ParamIDs::feedback);
    p.backverb.mix         = get (ParamIDs::backverbMix);
    p.backverb.reverseMode = get (ParamIDs::reverseMode) > 0.5f ? 0 : 1;
    p.backverb.tailOnly    = get (ParamIDs::tailOnly) > 0.5f;
    p.backverb.freeze      = get (ParamIDs::freezeMode) > 0.5f;

    p.master.morph       = get (ParamIDs::morph);
    p.master.dryWet      = get (ParamIDs::dryWet);
    p.master.outputDb    = get (ParamIDs::output);
    p.master.stereoWidth = get (ParamIDs::stereoWidth);
    p.master.matched     = get (ParamIDs::matched);
    p.master.limiterOn   = get (ParamIDs::limiterOn) > 0.5f;

    return p;
}

void StutterverbAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused (midiMessages);
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numIn      = getTotalNumInputChannels();
    const int numOut     = getTotalNumOutputChannels();

    for (int ch = numIn; ch < numOut; ++ch)
        buffer.clear (ch, 0, numSamples);

    if (numSamples <= 0 || buffer.getNumChannels() <= 0)
        return;

    EngineParams params = readParams();

    if (auto* host = getPlayHead())
        if (auto position = host->getPosition())
            if (auto bpm = position->getBpm())
                params.bpm = juce::jlimit (20.0, 400.0, *bpm);

    // ---------------------------------------------------------------- capture
    if (capturing.load())
    {
        int writePos = captureWritePos.load();
        const int toCopy = juce::jmin (numSamples, captureLimit - writePos);

        if (toCopy > 0)
        {
            const bool vocal = sourceMode.load() == 0;

            for (int ch = 0; ch < 2; ++ch)
            {
                const int srcCh = juce::jmin (ch, buffer.getNumChannels() - 1);
                const float* src = buffer.getReadPointer (srcCh);
                float* dst = captureBuffer.getWritePointer (ch, writePos);

                for (int i = 0; i < toCopy; ++i)
                    dst[i] = vocal ? captureHighPass[(size_t) ch].process (src[i]) : src[i];
            }

            writePos += toCopy;
            captureWritePos.store (writePos);
        }

        if (writePos >= captureLimit)
            capturing.store (false);
    }

    // ---------------------------------------------------------------- preview
    bool runEngine = true;

    if (previewActive.load())
    {
        buffer.clear();

        const int length = captureWritePos.load();
        int pos = previewPos.load();
        const int num = juce::jmin (numSamples, length - pos);

        if (num > 0)
        {
            for (int ch = 0; ch < juce::jmin (2, buffer.getNumChannels()); ++ch)
                buffer.copyFrom (ch, 0, captureBuffer, ch, pos, num);

            pos += num;
            previewPos.store (pos);
        }

        if (pos >= length)
            previewActive.store (false);

        runEngine = previewProcessed.load();
    }

    if (runEngine)
        engine.process (buffer, params);

    // output meters (used by the LIMITER display)
    for (int ch = 0; ch < 2; ++ch)
    {
        const float peak = buffer.getMagnitude (juce::jmin (ch, buffer.getNumChannels() - 1), 0, numSamples);
        auto& level = (ch == 0) ? outLevelL : outLevelR;
        level.store (juce::jmax (peak, level.load() * 0.85f));
    }
}

//==============================================================================
// Capture / preview / export
//==============================================================================
void StutterverbAudioProcessor::startCapture()
{
    previewActive.store (false);
    captureWritePos.store (0);
    capturing.store (true);
}

void StutterverbAudioProcessor::stopCapture()
{
    capturing.store (false);
}

void StutterverbAudioProcessor::triggerPlayPreview (bool processed)
{
    if (capturing.load() || captureWritePos.load() <= 0)
        return;

    previewProcessed.store (processed);
    previewPos.store (0);
    previewActive.store (true);
}

void StutterverbAudioProcessor::stopPreview()
{
    previewActive.store (false);
}

bool StutterverbAudioProcessor::exportCaptureToWav (const juce::File& destination, bool processed)
{
    const int length = captureWritePos.load();
    if (length <= 0 || capturing.load())
        return false;

    const double sr = currentSampleRate > 0.0 ? currentSampleRate : 44100.0;
    const EngineParams params = readParams();

    int tail = 0;
    if (processed)
        tail = (int) (sr * juce::jmin (12.0, 2.0 * (double) params.backverb.lengthMs * 0.001 + 3.0));

    const int total = length + tail;

    juce::AudioBuffer<float> out (2, total);
    out.clear();
    for (int ch = 0; ch < 2; ++ch)
        out.copyFrom (ch, 0, captureBuffer, ch, 0, length);

    if (processed)
    {
        StutterverbEngine offline;
        offline.prepare (sr, 512);

        for (int pos = 0; pos < total; pos += 512)
        {
            const int n = juce::jmin (512, total - pos);
            juce::AudioBuffer<float> view (out.getArrayOfWritePointers(), 2, pos, n);
            offline.process (view, params);
        }
    }

    // ---- write a 24-bit PCM stereo WAV by hand (no extra JUCE module needed)
    destination.deleteFile();
    juce::FileOutputStream stream (destination);
    if (! stream.openedOk())
        return false;

    const int numChannels = 2;
    const int bytesPerSample = 3;
    const juce::uint32 dataBytes = (juce::uint32) total * (juce::uint32) numChannels * (juce::uint32) bytesPerSample;

    stream.write ("RIFF", 4);
    stream.writeInt ((int) (36u + dataBytes));
    stream.write ("WAVE", 4);
    stream.write ("fmt ", 4);
    stream.writeInt (16);
    stream.writeShort (1);
    stream.writeShort ((short) numChannels);
    stream.writeInt ((int) sr);
    stream.writeInt ((int) sr * numChannels * bytesPerSample);
    stream.writeShort ((short) (numChannels * bytesPerSample));
    stream.writeShort (24);
    stream.write ("data", 4);
    stream.writeInt ((int) dataBytes);

    std::vector<juce::uint8> bytes ((size_t) dataBytes);
    size_t w = 0;
    const float* l = out.getReadPointer (0);
    const float* r = out.getReadPointer (1);

    for (int i = 0; i < total; ++i)
    {
        const float s[2] = { l[i], r[i] };
        for (int ch = 0; ch < 2; ++ch)
        {
            const int v = juce::roundToInt (juce::jlimit (-1.0f, 1.0f, s[ch]) * 8388607.0f);
            bytes[w++] = (juce::uint8) (v & 0xff);
            bytes[w++] = (juce::uint8) ((v >> 8) & 0xff);
            bytes[w++] = (juce::uint8) ((v >> 16) & 0xff);
        }
    }

    stream.write (bytes.data(), bytes.size());
    stream.flush();
    return true;
}

//==============================================================================
// Programs / presets
//==============================================================================
int StutterverbAudioProcessor::getNumPrograms()
{
    return kNumPresets;
}

int StutterverbAudioProcessor::getCurrentProgram()
{
    return currentProgram;
}

void StutterverbAudioProcessor::setCurrentProgram (int index)
{
    if (index < 0 || index >= kNumPresets)
        return;

    currentProgram = index;
    applyPreset (index);
}

const juce::String StutterverbAudioProcessor::getProgramName (int index)
{
    if (index < 0 || index >= kNumPresets)
        return {};

    return kPresetNames[index];
}

void StutterverbAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
    juce::ignoreUnused (index, newName);
}

void StutterverbAudioProcessor::resetToInitPreset()
{
    setCurrentProgram (0);
}

void StutterverbAudioProcessor::applyPreset (int index)
{
    // 1) everything back to its default
    for (auto* parameter : getParameters())
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (parameter))
            ranged->setValueNotifyingHost (ranged->getDefaultValue());

    // 2) overrides
    auto set = [this] (const char* id, float plainValue)
    {
        if (auto* parameter = apvts.getParameter (id))
            parameter->setValueNotifyingHost (parameter->convertTo0to1 (plainValue));
    };

    switch (index)
    {
        case 1: // VOCAL SWELL
            set (ParamIDs::morph, 0.8f);        set (ParamIDs::backverbMix, 0.75f);
            set (ParamIDs::length, 800.0f);     set (ParamIDs::size, 0.8f);
            set (ParamIDs::tone, 0.6f);         set (ParamIDs::feedback, 0.3f);
            set (ParamIDs::stutterMix, 0.2f);   set (ParamIDs::tailOnly, 1.0f);
            break;

        case 2: // GLITCH CUT
            set (ParamIDs::stutterMode, 1.0f);  set (ParamIDs::repeats, 8.0f);
            set (ParamIDs::rate, 16.0f);        set (ParamIDs::gate, 0.6f);
            set (ParamIDs::pan, 0.6f);          set (ParamIDs::stutterMix, 0.9f);
            set (ParamIDs::morph, 0.15f);       set (ParamIDs::backverbMix, 0.25f);
            break;

        case 3: // ROLL WASH
            set (ParamIDs::stutterMode, 2.0f);  set (ParamIDs::repeats, 12.0f);
            set (ParamIDs::rate, 4.0f);         set (ParamIDs::fadeIn, 0.0f);
            set (ParamIDs::stutterMix, 0.8f);   set (ParamIDs::morph, 0.5f);
            set (ParamIDs::backverbMix, 0.6f);  set (ParamIDs::size, 0.7f);
            break;

        case 4: // FROZEN SPACE
            set (ParamIDs::freezeMode, 1.0f);   set (ParamIDs::length, 1200.0f);
            set (ParamIDs::size, 0.9f);         set (ParamIDs::feedback, 0.5f);
            set (ParamIDs::tremolo, 0.4f);      set (ParamIDs::morph, 1.0f);
            set (ParamIDs::backverbMix, 0.8f);  set (ParamIDs::stutterMix, 0.0f);
            break;

        default: // INIT PRESET
            break;
    }
}

//==============================================================================
// State
//==============================================================================
void StutterverbAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void StutterverbAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

//==============================================================================
juce::AudioProcessorEditor* StutterverbAudioProcessor::createEditor()
{
    return new StutterverbAudioProcessorEditor (*this);
}

//==============================================================================
// This creates new instances of the plugin
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new StutterverbAudioProcessor();
}
