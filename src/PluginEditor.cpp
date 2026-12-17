#include "PluginEditor.h"

//==============================================================================
// Local helpers
//==============================================================================
namespace
{
    juce::Font makeFont (float height, bool bold = false)
    {
       #if JUCE_MAJOR_VERSION >= 8
        return juce::Font (juce::FontOptions (height, bold ? juce::Font::bold : juce::Font::plain));
       #else
        return juce::Font (height, bold ? juce::Font::bold : juce::Font::plain);
       #endif
    }

    void drawPanel (juce::Graphics& g, juce::Rectangle<int> area, const juce::String& title,
                    juce::Colour accent, juce::Colour accent2)
    {
        const auto r = area.toFloat();

        g.setGradientFill (juce::ColourGradient (Palette::panel.brighter (0.06f), r.getX(), r.getY(),
                                                 Palette::panel.darker (0.25f), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, 14.0f);

        g.setGradientFill (juce::ColourGradient (accent.withAlpha (0.55f), r.getX(), r.getY(),
                                                 accent2.withAlpha (0.25f), r.getRight(), r.getBottom(), false));
        g.drawRoundedRectangle (r.reduced (0.5f), 14.0f, 1.2f);

        if (title.isNotEmpty())
        {
            g.setColour (accent.withAlpha (0.35f));
            g.fillEllipse (r.getX() + 14.0f, r.getY() + 13.0f, 16.0f, 16.0f);
            g.setColour (accent);
            g.fillEllipse (r.getX() + 18.0f, r.getY() + 17.0f, 8.0f, 8.0f);

            g.setColour (Palette::text);
            g.setFont (makeFont (14.5f, true));
            g.drawText (title, (int) r.getX() + 38, (int) r.getY() + 9, 300, 24, juce::Justification::centredLeft, false);
        }
    }
}

//==============================================================================
// Look & feel
//==============================================================================
StutterverbLookAndFeel::StutterverbLookAndFeel()
{
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff0f1730));
    setColour (juce::PopupMenu::textColourId, Palette::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, Palette::cyan.withAlpha (0.25f));
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour (juce::Label::textColourId, Palette::textDim);
    setColour (juce::ResizableWindow::backgroundColourId, Palette::bgTop);
}

void StutterverbLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                               float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                               juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (6.0f);
    const float diameter = juce::jmax (8.0f, juce::jmin (bounds.getWidth(), bounds.getHeight()));
    const auto area = juce::Rectangle<float> (diameter, diameter).withCentre (bounds.getCentre());
    const auto centre = area.getCentre();
    const float radius = diameter * 0.5f;
    const float thickness = juce::jmax (3.0f, radius * 0.11f);
    const float arcRadius = radius - thickness * 0.5f;
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    const auto accent  = slider.findColour (juce::Slider::rotarySliderFillColourId);
    const auto accent2 = juce::Colour (static_cast<juce::uint32> ((int) slider.getProperties().getWithDefault ("accent2", (int) accent.getARGB())));

    // soft ambient glow
    g.setColour (accent.withAlpha (0.05f));
    g.fillEllipse (area.expanded (2.0f));

    // track
    juce::Path track;
    track.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (juce::Colour (0xff1b2647));
    g.strokePath (track, juce::PathStrokeType (thickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // value arc
    if (sliderPos > 0.002f)
    {
        juce::Path value;
        value.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, rotaryStartAngle, angle, true);

        g.setColour (accent.withAlpha (0.22f));
        g.strokePath (value, juce::PathStrokeType (thickness * 2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        g.setGradientFill (juce::ColourGradient (accent, area.getX(), area.getBottom(),
                                                 accent2, area.getRight(), area.getY(), false));
        g.strokePath (value, juce::PathStrokeType (thickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // body
    const auto body = area.reduced (thickness * 2.0f + 2.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff25315f), body.getCentreX(), body.getY(),
                                             juce::Colour (0xff0b1228), body.getCentreX(), body.getBottom(), false));
    g.fillEllipse (body);
    g.setColour (juce::Colour (0xff3b4879).withAlpha (0.85f));
    g.drawEllipse (body, 1.0f);

    // pointer
    const float pl = body.getWidth() * 0.5f;
    juce::Path pointer;
    pointer.addRoundedRectangle (-1.8f, -pl + 3.0f, 3.6f, pl * 0.45f, 1.8f);
    g.setColour (accent.interpolatedWith (accent2, sliderPos));
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre));
}

void StutterverbLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                                   const juce::Colour& backgroundColour,
                                                   bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown)
{
    juce::ignoreUnused (backgroundColour);

    const auto b = button.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = button.getToggleState();
    const auto accent = button.findColour (juce::TextButton::buttonOnColourId);

    juce::Colour base = on ? accent.withAlpha (0.28f) : juce::Colour (0xff141c38);
    if (shouldDrawButtonAsHighlighted) base = base.brighter (0.12f);
    if (shouldDrawButtonAsDown)        base = base.brighter (0.20f);
    if (! button.isEnabled())          base = base.withMultipliedAlpha (0.5f);

    g.setColour (base);
    g.fillRoundedRectangle (b, 7.0f);

    g.setColour (on ? accent : juce::Colour (0xff2c3862));
    g.drawRoundedRectangle (b, 7.0f, on ? 1.5f : 1.0f);
}

void StutterverbLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& button,
                                             bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown)
{
    juce::ignoreUnused (shouldDrawButtonAsHighlighted, shouldDrawButtonAsDown);

    g.setFont (makeFont (12.5f, true));
    juce::Colour c = button.getToggleState() ? juce::Colours::white : Palette::text.withAlpha (0.85f);
    if (! button.isEnabled())
        c = c.withAlpha (0.35f);
    g.setColour (c);
    g.drawText (button.getButtonText(), button.getLocalBounds().reduced (4, 0), juce::Justification::centred, false);
}

void StutterverbLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                                               bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown)
{
    juce::ignoreUnused (shouldDrawButtonAsDown);

    const auto b = button.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = button.getToggleState();
    const auto accent = button.findColour (juce::ToggleButton::tickColourId);

    g.setColour (on ? accent.withAlpha (0.16f) : juce::Colour (0xff141c38));
    g.fillRoundedRectangle (b, 7.0f);

    juce::Colour edge = on ? accent.withAlpha (0.9f) : juce::Colour (0xff2c3862);
    if (shouldDrawButtonAsHighlighted) edge = edge.brighter (0.25f);
    g.setColour (edge);
    g.drawRoundedRectangle (b, 7.0f, 1.2f);

    const auto led = juce::Rectangle<float> (9.0f, 9.0f).withCentre ({ b.getX() + 15.0f, b.getCentreY() });
    if (on)
    {
        g.setColour (accent.withAlpha (0.35f));
        g.fillEllipse (led.expanded (4.0f));
    }
    g.setColour (on ? accent : juce::Colour (0xff3a456f));
    g.fillEllipse (led);

    g.setColour (on ? juce::Colours::white : Palette::textDim);
    g.setFont (makeFont (11.5f, true));
    g.drawText (button.getButtonText(), b.withTrimmedLeft (28.0f).toNearestInt(), juce::Justification::centredLeft, false);
}

//==============================================================================
// SegmentedControl
//==============================================================================
void SegmentedControl::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (juce::Colour (0xff0b1228));
    g.fillRoundedRectangle (b, 8.0f);
    g.setColour (juce::Colour (0xff2a3660));
    g.drawRoundedRectangle (b, 8.0f, 1.0f);

    const int n = items.size();
    if (n <= 0)
        return;

    const float segW = b.getWidth() / (float) n;

    for (int i = 0; i < n; ++i)
    {
        const auto seg = juce::Rectangle<float> (b.getX() + segW * (float) i, b.getY(), segW, b.getHeight()).reduced (3.0f);
        const bool on = (i == selected);

        if (on)
        {
            g.setColour (accent.withAlpha (0.25f));
            g.fillRoundedRectangle (seg.expanded (1.5f), 7.0f);
            g.setGradientFill (juce::ColourGradient (accent.withAlpha (0.75f), seg.getX(), seg.getY(),
                                                     accent.darker (0.5f).withAlpha (0.75f), seg.getX(), seg.getBottom(), false));
            g.fillRoundedRectangle (seg, 6.0f);
        }

        g.setColour (on ? juce::Colours::white : Palette::textDim);
        g.setFont (makeFont (12.0f, true));
        g.drawText (items[i], seg.toNearestInt(), juce::Justification::centred, false);
    }
}

//==============================================================================
// WaveformView
//==============================================================================
WaveformView::WaveformView (StutterverbAudioProcessor& p) : processor (p)
{
    startTimerHz (30);
}

WaveformView::~WaveformView()
{
    stopTimer();
}

void WaveformView::timerCallback()
{
    phase += 0.05f;
    hoverAmt += (hoverTarget - hoverAmt) * 0.15f;
    repaint();
}

void WaveformView::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff0a1226), 0.0f, 0.0f,
                                             juce::Colour (0xff0d1733), 0.0f, bounds.getHeight(), false));
    g.fillRoundedRectangle (bounds, 10.0f);

    // grid
    g.setColour (juce::Colour (0xff1a2547).withAlpha (0.8f));
    for (int i = 1; i < 8; ++i)
        g.drawVerticalLine ((int) (bounds.getWidth() * (float) i / 8.0f), 6.0f, bounds.getHeight() - 6.0f);
    g.drawHorizontalLine ((int) bounds.getCentreY(), 6.0f, bounds.getWidth() - 6.0f);

    const int  length   = processor.getCaptureWritePos();
    const bool hasAudio = length > 64;
    const bool capturing = processor.isCapturing();

    const float left   = 10.0f;
    const float usable = bounds.getWidth() - 20.0f;
    const int   cols   = juce::jmax (8, (int) usable);

    colMin.assign ((size_t) cols, 0.0f);
    colMax.assign ((size_t) cols, 0.0f);

    float scale = 1.0f;

    if (hasAudio)
    {
        const auto& buf = processor.getCaptureBuffer();
        const float* l = buf.getReadPointer (0);
        const float* r = buf.getReadPointer (1);
        float peak = 0.0f;

        for (int c = 0; c < cols; ++c)
        {
            const int s0 = (int) (((double) c * (double) length) / (double) cols);
            const int s1 = juce::jmax (s0 + 1, (int) (((double) (c + 1) * (double) length) / (double) cols));
            const int step = juce::jmax (1, (s1 - s0) / 48);

            float mn = 0.0f, mx = 0.0f;
            for (int s = s0; s < s1 && s < length; s += step)
            {
                const float v = 0.5f * (l[s] + r[s]);
                mn = juce::jmin (mn, v);
                mx = juce::jmax (mx, v);
            }

            colMin[(size_t) c] = mn;
            colMax[(size_t) c] = mx;
            peak = juce::jmax (peak, juce::jmax (std::abs (mn), std::abs (mx)));
        }

        scale = juce::jlimit (1.0f, 10.0f, 0.92f / juce::jmax (peak, 0.02f));
    }
    else
    {
        // animated ghost wave (reacts to the mouse)
        for (int c = 0; c < cols; ++c)
        {
            const float t   = (float) c / (float) (cols - 1);
            const float env = std::pow (std::sin (juce::MathConstants<float>::pi * t), 0.7f);
            const float wob = 0.55f + 0.45f * std::sin (t * 41.0f + phase * 2.0f) * std::sin (t * 13.0f - phase);
            const float amp = (0.20f + 0.32f * hoverAmt) * env * std::abs (wob) + 0.015f;

            colMax[(size_t) c] = amp;
            colMin[(size_t) c] = -amp * (0.85f + 0.15f * std::sin (t * 29.0f + phase));
        }
    }

    const float cy    = bounds.getCentreY();
    const float halfH = bounds.getHeight() * 0.5f - 14.0f;
    const float alpha = hasAudio ? 0.92f : 0.45f;

    juce::Path wave;
    wave.startNewSubPath (left, cy);
    for (int c = 0; c < cols; ++c)
        wave.lineTo (left + (float) c, cy - juce::jlimit (-1.0f, 1.0f, colMax[(size_t) c] * scale) * halfH);
    for (int c = cols - 1; c >= 0; --c)
        wave.lineTo (left + (float) c, cy - juce::jlimit (-1.0f, 1.0f, colMin[(size_t) c] * scale) * halfH);
    wave.closeSubPath();

    g.setGradientFill (juce::ColourGradient (Palette::cyan.withAlpha (alpha), left, 0.0f,
                                             Palette::purple.withAlpha (alpha), left + usable, 0.0f, false));
    g.fillPath (wave);

    g.setGradientFill (juce::ColourGradient (Palette::cyan.brighter (0.4f), left, 0.0f,
                                             Palette::purple.brighter (0.4f), left + usable, 0.0f, false));
    g.strokePath (wave, juce::PathStrokeType (1.0f));

    // playhead
    if (hasAudio && processor.isPreviewPlaying())
    {
        const float px = left + usable * (float) processor.getPreviewPos() / (float) length;
        g.setColour (juce::Colours::white.withAlpha (0.25f));
        g.fillRect (px - 3.0f, 6.0f, 6.0f, bounds.getHeight() - 12.0f);
        g.setColour (juce::Colours::white);
        g.fillRect (px - 0.75f, 6.0f, 1.5f, bounds.getHeight() - 12.0f);
    }

    // overlays
    g.setFont (makeFont (12.0f, true));
    if (capturing)
    {
        const float pulse = 0.55f + 0.45f * std::sin (phase * 3.0f);
        g.setColour (Palette::rec.withAlpha (pulse));
        g.fillEllipse (16.0f, 14.0f, 10.0f, 10.0f);
        g.setColour (Palette::text);
        const double sr = processor.getSampleRate() > 0.0 ? processor.getSampleRate() : 44100.0;
        g.drawText ("REC  " + juce::String ((double) length / sr, 1) + " s", 32, 8, 160, 22, juce::Justification::centredLeft, false);
    }
    else if (hasAudio)
    {
        const double sr = processor.getSampleRate() > 0.0 ? processor.getSampleRate() : 44100.0;
        g.setColour (Palette::textDim);
        g.drawText (juce::String ((double) length / sr, 2) + " s", getLocalBounds().reduced (14, 8),
                    juce::Justification::topRight, false);
    }
    else
    {
        g.setColour (Palette::textDim);
        g.drawText ("NO CAPTURE YET  -  PRESS CAPTURE AND PLAY YOUR SOURCE",
                    getLocalBounds().reduced (14, 8), juce::Justification::bottomLeft, false);
    }
}

//==============================================================================
// Editor
//==============================================================================
StutterverbAudioProcessorEditor::StutterverbAudioProcessorEditor (StutterverbAudioProcessor& p)
    : juce::AudioProcessorEditor (&p),
      audioProcessor (p),
      waveform (p),

      repeatsKnob (p.apvts, ParamIDs::repeats, "REPEATS",  Palette::cyan, juce::Colour (0xff4d9bff)),
      rateKnob    (p.apvts, ParamIDs::rate,    "RATE",     Palette::cyan, juce::Colour (0xff4d9bff)),
      fadeInKnob  (p.apvts, ParamIDs::fadeIn,  "FADE IN",  Palette::cyan, juce::Colour (0xff4d9bff)),
      panKnob     (p.apvts, ParamIDs::pan,     "PAN",      Palette::cyan, juce::Colour (0xff4d9bff)),
      gateKnob    (p.apvts, ParamIDs::gate,    "GATE",     Palette::cyan, juce::Colour (0xff4d9bff)),
      stutterModeSeg (p.apvts, ParamIDs::stutterMode, juce::StringArray { "CHOP", "GLITCH", "ROLL" }, Palette::cyan),
      syncFreeSeg    (p.apvts, ParamIDs::syncFree,    juce::StringArray { "SYNC", "FREE" }, Palette::cyan),
      quantizedToggle (p.apvts, ParamIDs::quantized, "QUANTIZED", Palette::cyan),

      lengthKnob   (p.apvts, ParamIDs::length,   "LENGTH",   Palette::purple, juce::Colour (0xff7a6bff)),
      sizeKnob     (p.apvts, ParamIDs::size,     "SIZE",     Palette::purple, juce::Colour (0xff7a6bff)),
      toneKnob     (p.apvts, ParamIDs::tone,     "TONE",     Palette::purple, juce::Colour (0xff7a6bff)),
      widthKnob    (p.apvts, ParamIDs::width,    "WIDTH",    Palette::purple, juce::Colour (0xff7a6bff)),
      tremoloKnob  (p.apvts, ParamIDs::tremolo,  "TREMOLO",  Palette::purple, juce::Colour (0xff7a6bff)),
      lowCutKnob   (p.apvts, ParamIDs::lowCut,   "LOW CUT",  Palette::purple, juce::Colour (0xff7a6bff)),
      feedbackKnob (p.apvts, ParamIDs::feedback, "FEEDBACK", Palette::purple, juce::Colour (0xff7a6bff)),
      reverseModeSeg (p.apvts, ParamIDs::reverseMode, juce::StringArray { "REVERSE", "FORWARD", "PING-PONG" }, Palette::purple),
      tailOnlyToggle (p.apvts, ParamIDs::tailOnly,   "TAIL ONLY", Palette::purple),
      freezeToggle   (p.apvts, ParamIDs::freezeMode, "FREEZE",    Palette::purple),

      morphKnob (p.apvts, ParamIDs::morph, "MORPH", Palette::cyan, Palette::purple),

      stutterMixKnob  (p.apvts, ParamIDs::stutterMix,  "STUTTER MIX",  Palette::cyan,   Palette::purple),
      backverbMixKnob (p.apvts, ParamIDs::backverbMix, "BACKVERB MIX", Palette::purple, Palette::cyan),
      dryWetKnob      (p.apvts, ParamIDs::dryWet,      "DRY / WET",    Palette::cyan,   Palette::purple),
      outputKnob      (p.apvts, ParamIDs::output,      "OUTPUT",       Palette::cyan,   Palette::purple),
      stereoWidthKnob (p.apvts, ParamIDs::stereoWidth, "STEREO WIDTH", Palette::cyan,   Palette::purple),
      limiterToggle   (p.apvts, ParamIDs::limiterOn,   "LIMITER",      Palette::cyan)
{
    setLookAndFeel (&lookAndFeel);

    addAndMakeVisible (waveform);

    // ---- top bar
    for (auto* b : { &prevButton, &nextButton, &presetButton })
    {
        b->setColour (juce::TextButton::buttonOnColourId, Palette::cyan);
        addAndMakeVisible (*b);
    }
    prevButton.onClick   = [this] { stepPreset (-1); };
    nextButton.onClick   = [this] { stepPreset (1); };
    presetButton.onClick = [this] { showPresetMenu(); };

    // ---- source
    vocalButton.setClickingTogglesState (true);
    instrumentButton.setClickingTogglesState (true);
    vocalButton.setRadioGroupId (1001);
    instrumentButton.setRadioGroupId (1001);
    vocalButton.setColour (juce::TextButton::buttonOnColourId, Palette::cyan);
    instrumentButton.setColour (juce::TextButton::buttonOnColourId, Palette::purple);
    vocalButton.setToggleState (audioProcessor.getSourceMode() == 0, juce::dontSendNotification);
    instrumentButton.setToggleState (audioProcessor.getSourceMode() != 0, juce::dontSendNotification);
    vocalButton.onClick      = [this] { if (vocalButton.getToggleState())      audioProcessor.setSourceMode (0); };
    instrumentButton.onClick = [this] { if (instrumentButton.getToggleState()) audioProcessor.setSourceMode (1); };
    addAndMakeVisible (vocalButton);
    addAndMakeVisible (instrumentButton);

    captureButton.setColour (juce::TextButton::buttonOnColourId, Palette::rec);
    playButton.setColour    (juce::TextButton::buttonOnColourId, Palette::cyan);
    previewButton.setColour (juce::TextButton::buttonOnColourId, Palette::purple);
    dragButton.setColour    (juce::TextButton::buttonOnColourId, Palette::cyan);

    captureButton.onClick = [this]
    {
        if (audioProcessor.isCapturing())
            audioProcessor.stopCapture();
        else
            audioProcessor.startCapture();
    };

    playButton.onClick = [this]
    {
        if (audioProcessor.isPreviewPlaying() && audioProcessor.isPreviewProcessed())
            audioProcessor.stopPreview();
        else
            audioProcessor.triggerPlayPreview (true);
    };

    previewButton.onClick = [this]
    {
        if (audioProcessor.isPreviewPlaying() && ! audioProcessor.isPreviewProcessed())
            audioProcessor.stopPreview();
        else
            audioProcessor.triggerPlayPreview (false);
    };

    dragButton.onDragStart = [this] { startDragToDaw(); };

    addAndMakeVisible (captureButton);
    addAndMakeVisible (playButton);
    addAndMakeVisible (previewButton);
    addAndMakeVisible (dragButton);

    // ---- stutter
    for (auto* k : { &repeatsKnob, &rateKnob, &fadeInKnob, &panKnob, &gateKnob })
        addAndMakeVisible (*k);
    addAndMakeVisible (stutterModeSeg);
    addAndMakeVisible (syncFreeSeg);
    addAndMakeVisible (quantizedToggle);

    // ---- backverb
    for (auto* k : { &lengthKnob, &sizeKnob, &toneKnob, &widthKnob, &tremoloKnob, &lowCutKnob, &feedbackKnob })
        addAndMakeVisible (*k);
    addAndMakeVisible (reverseModeSeg);
    addAndMakeVisible (tailOnlyToggle);
    addAndMakeVisible (freezeToggle);

    // ---- morph
    addAndMakeVisible (morphKnob);

    // ---- master
    for (auto* k : { &stutterMixKnob, &backverbMixKnob, &dryWetKnob, &outputKnob, &stereoWidthKnob })
        addAndMakeVisible (*k);
    addAndMakeVisible (limiterToggle);

    matchedButton.setClickingTogglesState (true);
    matchedButton.setColour (juce::TextButton::buttonOnColourId, Palette::cyan);
    addAndMakeVisible (matchedButton);

    // MATCHED = both mix knobs move together
    stutterMixKnob.slider.onValueChange = [this]
    {
        if (matchedButton.getToggleState() && ! linkingMixes)
        {
            linkingMixes = true;
            backverbMixKnob.slider.setValue (stutterMixKnob.slider.getValue(), juce::sendNotificationSync);
            linkingMixes = false;
        }
    };

    backverbMixKnob.slider.onValueChange = [this]
    {
        if (matchedButton.getToggleState() && ! linkingMixes)
        {
            linkingMixes = true;
            stutterMixKnob.slider.setValue (backverbMixKnob.slider.getValue(), juce::sendNotificationSync);
            linkingMixes = false;
        }
    };

    setSize (1120, 800);
    startTimerHz (20);
}

StutterverbAudioProcessorEditor::~StutterverbAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

//==============================================================================
void StutterverbAudioProcessorEditor::timerCallback()
{
    const bool capturing = audioProcessor.isCapturing();
    const bool playing   = audioProcessor.isPreviewPlaying();
    const bool processed = audioProcessor.isPreviewProcessed();
    const bool hasAudio  = audioProcessor.getCaptureWritePos() > 64;

    captureButton.setButtonText (capturing ? "STOP" : "CAPTURE");
    captureButton.setToggleState (capturing, juce::dontSendNotification);

    playButton.setButtonText (playing && processed ? "STOP" : "PLAY");
    playButton.setToggleState (playing && processed, juce::dontSendNotification);

    previewButton.setButtonText (playing && ! processed ? "STOP" : "PREVIEW");
    previewButton.setToggleState (playing && ! processed, juce::dontSendNotification);

    playButton.setEnabled (hasAudio && ! capturing);
    previewButton.setEnabled (hasAudio && ! capturing);
    dragButton.setEnabled (hasAudio && ! capturing);

    const auto presetText = audioProcessor.getProgramName (audioProcessor.getCurrentProgram()) + "  v";
    if (presetButton.getButtonText() != presetText)
        presetButton.setButtonText (presetText);
}

void StutterverbAudioProcessorEditor::showPresetMenu()
{
    juce::PopupMenu menu;
    const int current = audioProcessor.getCurrentProgram();

    for (int i = 0; i < audioProcessor.getNumPrograms(); ++i)
        menu.addItem (i + 1, audioProcessor.getProgramName (i), true, i == current);

    juce::Component::SafePointer<StutterverbAudioProcessorEditor> safeThis (this);

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&presetButton),
                        [safeThis] (int result)
                        {
                            if (safeThis != nullptr && result > 0)
                            {
                                safeThis->audioProcessor.setCurrentProgram (result - 1);
                                safeThis->timerCallback();
                            }
                        });
}

void StutterverbAudioProcessorEditor::stepPreset (int delta)
{
    const int num = audioProcessor.getNumPrograms();
    if (num <= 0)
        return;

    const int next = (audioProcessor.getCurrentProgram() + delta + num) % num;
    audioProcessor.setCurrentProgram (next);
    timerCallback();
}

void StutterverbAudioProcessorEditor::startDragToDaw()
{
    if (audioProcessor.isCapturing() || audioProcessor.getCaptureWritePos() <= 64)
        return;

    auto folder = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("STUTTERVERB");
    folder.createDirectory();

    const auto name = "STUTTERVERB_" + juce::Time::getCurrentTime().formatted ("%H%M%S") + ".wav";
    const auto file = folder.getChildFile (name);

    if (! audioProcessor.exportCaptureToWav (file, true))
        return;

    juce::StringArray files;
    files.add (file.getFullPathName());
    juce::DragAndDropContainer::performExternalDragDropOfFiles (files, false, this);
}

//==============================================================================
void StutterverbAudioProcessorEditor::paint (juce::Graphics& g)
{
    // background
    g.setGradientFill (juce::ColourGradient (Palette::bgTop, 0.0f, 0.0f,
                                             Palette::bgBottom, 0.0f, (float) getHeight(), false));
    g.fillAll();

    g.setGradientFill (juce::ColourGradient (Palette::cyan.withAlpha (0.10f), 120.0f, 20.0f,
                                             juce::Colours::transparentBlack, 120.0f, 460.0f, true));
    g.fillRect (getLocalBounds());
    g.setGradientFill (juce::ColourGradient (Palette::purple.withAlpha (0.12f), (float) getWidth() - 120.0f, 20.0f,
                                             juce::Colours::transparentBlack, (float) getWidth() - 120.0f, 480.0f, true));
    g.fillRect (getLocalBounds());

    // ---- top bar
    {
        const auto r = topBarArea.toFloat();
        g.setColour (Palette::panel.withAlpha (0.85f));
        g.fillRoundedRectangle (r, 14.0f);
        g.setGradientFill (juce::ColourGradient (Palette::cyan.withAlpha (0.55f), r.getX(), r.getY(),
                                                 Palette::purple.withAlpha (0.55f), r.getRight(), r.getY(), false));
        g.drawRoundedRectangle (r.reduced (0.5f), 14.0f, 1.2f);

        const float tx = r.getX() + 20.0f;

        g.setGradientFill (juce::ColourGradient (Palette::cyan, tx, 0.0f, Palette::purple, tx + 250.0f, 0.0f, false));
        g.setFont (makeFont (28.0f, true));
        g.drawText ("STUTTERVERB", (int) tx, (int) r.getY() + 3, 300, 34, juce::Justification::centredLeft, false);

        g.setColour (Palette::textDim);
        g.setFont (makeFont (11.5f, true));
        g.drawText ("VOCAL REVERSE REVERB & STUTTER ENGINE", (int) tx + 2, (int) r.getY() + 34, 420, 16,
                    juce::Justification::centredLeft, false);
    }

    // ---- panels
    drawPanel (g, sourceArea,   "SOURCE",          Palette::cyan,   Palette::purple);
    drawPanel (g, stutterArea,  "STUTTER ENGINE",  Palette::cyan,   juce::Colour (0xff4d9bff));
    drawPanel (g, morphArea,    "MORPH / BLEND",   Palette::cyan,   Palette::purple);
    drawPanel (g, backverbArea, "BACKVERB ENGINE", Palette::purple, juce::Colour (0xff7a6bff));
    drawPanel (g, masterArea,   "MASTER",          Palette::cyan,   Palette::purple);

    // ---- morph decorations
    {
        const auto m = morphArea;

        g.setFont (makeFont (13.0f, true));
        g.setColour (Palette::cyan);
        g.drawText ("STUTTER", m.getX() + 24, m.getBottom() - 38, 110, 22, juce::Justification::centredLeft, false);
        g.setColour (Palette::purple);
        g.drawText ("BACKVERB", m.getRight() - 134, m.getBottom() - 38, 110, 22, juce::Justification::centredRight, false);

        const auto bar = juce::Rectangle<float> ((float) m.getX() + 24.0f, (float) m.getBottom() - 14.0f,
                                                 (float) m.getWidth() - 48.0f, 4.0f);
        g.setGradientFill (juce::ColourGradient (Palette::cyan, bar.getX(), 0.0f, Palette::purple, bar.getRight(), 0.0f, false));
        g.fillRoundedRectangle (bar, 2.0f);

        const float morphValue = (float) morphKnob.slider.valueToProportionOfLength (morphKnob.slider.getValue());
        const float mx = bar.getX() + bar.getWidth() * morphValue;
        g.setColour (juce::Colours::white);
        g.fillEllipse (mx - 5.0f, bar.getCentreY() - 5.0f, 10.0f, 10.0f);
    }
}

void StutterverbAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (16, 12);

    topBarArea = area.removeFromTop (56);
    area.removeFromTop (12);
    sourceArea = area.removeFromTop (210);
    area.removeFromTop (12);
    auto engines = area.removeFromTop (340);
    area.removeFromTop (12);
    masterArea = area;

    stutterArea = engines.removeFromLeft (340);
    engines.removeFromLeft (12);
    morphArea = engines.removeFromLeft (300);
    engines.removeFromLeft (12);
    backverbArea = engines;

    // ---- top bar buttons
    {
        auto tb = topBarArea.reduced (12, 10);
        nextButton.setBounds (tb.removeFromRight (36));
        tb.removeFromRight (6);
        presetButton.setBounds (tb.removeFromRight (220));
        tb.removeFromRight (6);
        prevButton.setBounds (tb.removeFromRight (36));
    }

    // ---- source
    {
        const auto s = sourceArea;
        vocalButton.setBounds (s.getX() + 130, s.getY() + 8, 90, 26);
        instrumentButton.setBounds (s.getX() + 226, s.getY() + 8, 110, 26);

        auto content = s.withTrimmedTop (42).reduced (16, 0).withTrimmedBottom (14);
        auto buttons = content.removeFromRight (176);
        content.removeFromRight (16);
        waveform.setBounds (content);

        captureButton.setBounds (buttons.removeFromTop (32));
        buttons.removeFromTop (8);
        playButton.setBounds (buttons.removeFromTop (32));
        buttons.removeFromTop (8);
        previewButton.setBounds (buttons.removeFromTop (32));
        buttons.removeFromTop (8);
        dragButton.setBounds (buttons.removeFromTop (32));
    }

    // ---- stutter engine
    {
        const auto st = stutterArea;
        stutterModeSeg.setBounds (st.getX() + 14, st.getY() + 42, st.getWidth() - 28, 30);

        const int gx = st.getX() + 14, gy = st.getY() + 84, cw = 104, ch = 124;
        KnobControl* knobs[] = { &repeatsKnob, &rateKnob, &fadeInKnob, &panKnob, &gateKnob };
        for (int i = 0; i < 5; ++i)
            knobs[i]->setBounds (gx + (i % 3) * cw, gy + (i / 3) * ch, cw, ch);

        const auto cell = juce::Rectangle<int> (gx + 2 * cw, gy + ch, cw, ch).reduced (4, 0);
        syncFreeSeg.setBounds (cell.getX(), cell.getY() + 22, cell.getWidth(), 30);
        quantizedToggle.setBounds (cell.getX(), cell.getY() + 64, cell.getWidth(), 30);
    }

    // ---- morph
    morphKnob.setBounds (morphArea.getX() + 30, morphArea.getY() + 46, 240, 250);

    // ---- backverb engine
    {
        const auto bv = backverbArea;
        reverseModeSeg.setBounds (bv.getX() + 14, bv.getY() + 42, bv.getWidth() - 28, 30);

        const int gx = bv.getX() + 12, gy = bv.getY() + 84, cw = 100, ch = 124;
        KnobControl* knobs[] = { &lengthKnob, &sizeKnob, &toneKnob, &widthKnob, &tremoloKnob, &lowCutKnob, &feedbackKnob };
        for (int i = 0; i < 7; ++i)
            knobs[i]->setBounds (gx + (i % 4) * cw, gy + (i / 4) * ch, cw, ch);

        const auto cell = juce::Rectangle<int> (gx + 3 * cw, gy + ch, cw, ch).reduced (4, 0);
        tailOnlyToggle.setBounds (cell.getX(), cell.getY() + 22, cell.getWidth(), 30);
        freezeToggle.setBounds (cell.getX(), cell.getY() + 62, cell.getWidth(), 30);
    }

    // ---- master
    {
        const auto m = masterArea;
        matchedButton.setBounds (m.getX() + 150, m.getY() + 8, 96, 26);

        const int cellW = 150;
        const int knobsW = 5 * cellW;
        const int totalW = knobsW + 30 + 140;
        const int startX = m.getX() + (m.getWidth() - totalW) / 2;

        KnobControl* knobs[] = { &stutterMixKnob, &backverbMixKnob, &dryWetKnob, &outputKnob, &stereoWidthKnob };
        for (int i = 0; i < 5; ++i)
            knobs[i]->setBounds (startX + i * cellW, m.getY() + 34, cellW, 96);

        limiterToggle.setBounds (startX + knobsW + 30, m.getY() + 68, 140, 32);
    }
}
