#include "MixerPanel.h"

using namespace cp;

static const Theme& themeOf (const juce::Component& c)
{
    auto* lf = dynamic_cast<ChordpeggioLookAndFeel*> (&c.getLookAndFeel());
    return lf != nullptr ? lf->getTheme() : getThemes().front();
}

static juce::Colour sectionColour (const Theme& t, int s)
{
    switch (s)
    {
        case ArpSection: return t.arp;
        case ChordSection: return t.chord;
        case MelodySection: return t.melody;
        case BassSection: return t.bass;
        case CounterSection: return t.counter;
        case DrumsSection: return t.drums;
        default: return t.record;
    }
}

// ---------------------------------------------------------------------------
void LevelMeter::paint (juce::Graphics& g)
{
    auto& t = themeOf (*this);
    auto r = getLocalBounds().toFloat();
    g.setColour (t.grid);
    g.fillRoundedRectangle (r, 2.0f);
    if (reduction)
    {
        // 0..12 dB of gain reduction, growing down from the top
        float f = juce::jlimit (0.0f, 1.0f, level / 12.0f);
        g.setColour (juce::Colour (0xffe0a030));
        g.fillRoundedRectangle (r.withHeight (r.getHeight() * f), 2.0f);
        return;
    }
    // -60 .. +3 dB
    float db = level > 1e-6f ? 20.0f * std::log10 (level) : -100.0f;
    float f = juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 63.0f);
    auto bar = r.withTrimmedTop (r.getHeight() * (1.0f - f));
    juce::ColourGradient grad (accent, r.getX(), r.getBottom(), juce::Colour (0xffff4040), r.getX(), r.getY(), false);
    grad.addColour (0.80, juce::Colour (0xffe8d040));
    g.setGradientFill (grad);
    g.fillRoundedRectangle (bar, 2.0f);
    // 0 dB tick
    g.setColour (t.text.withAlpha (0.6f));
    float y0 = r.getY() + r.getHeight() * (1.0f - 60.0f / 63.0f);
    g.drawHorizontalLine ((int) y0, r.getX(), r.getRight());
}

// ---------------------------------------------------------------------------
MixerPanel::MixerPanel (ChordpeggioProcessor& p) : proc (p)
{
    auto& st = proc.apvts;
    for (int s : { (int) MelodySection, (int) ArpSection, (int) ChordSection, (int) BassSection, (int) CounterSection, (int) DrumsSection, (int) RecordSection })
    {
        auto* sp = strips.add (new Strip());
        sp->section = s;
        sp->name.setText (sectionName (s).toUpperCase(), juce::dontSendNotification);
        sp->name.setJustificationType (juce::Justification::centred);
        sp->name.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
        sp->sound.setJustificationType (juce::Justification::centred);
        sp->sound.setFont (juce::Font (juce::FontOptions (10.5f)));
        sp->sound.setMinimumHorizontalScale (0.6f);
        sp->volume.setSliderStyle (juce::Slider::LinearVertical);
        sp->volume.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 16);
        sp->volume.setTooltip (sectionName (s) + " volume");
        sp->volume.setDoubleClickReturnValue (true, 0.0);
        sp->volAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (st, PID::sec (s, "vol"), sp->volume);
        sp->pan = std::make_unique<Knob> (st, PID::sec (s, "pan"), "Pan", sectionName (s) + " pan");
        sp->mute.setClickingTogglesState (true);
        sp->solo.setClickingTogglesState (true);
        sp->mute.setTooltip ("Mute " + sectionName (s));
        sp->solo.setTooltip ("Solo " + sectionName (s) + " (only soloed sections play)");
        sp->muteAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (st, PID::sec (s, "mute"), sp->mute);
        sp->soloAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (st, PID::sec (s, "solo"), sp->solo);
        for (juce::Component* c : std::initializer_list<juce::Component*> { &sp->name, &sp->sound, &sp->volume, sp->pan.get(), &sp->mute, &sp->solo, &sp->meter })
            addAndMakeVisible (c);
    }

    auto title = [this] (juce::Label& l, const juce::String& text)
    {
        l.setText (text, juce::dontSendNotification);
        l.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
        addAndMakeVisible (l);
    };
    title (masterTitle, "MASTER");
    title (eqTitle, "CLEAN-UP EQ");
    title (compTitle, "COMPRESSOR");
    title (outTitle, "OUTPUT");
    title (enhTitle, "SOUND ENHANCER");

    masterOn.setTooltip ("Master effects on/off (EQ, compressor, limiter)");
    masterOnAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (st, "mOn", masterOn);
    addAndMakeVisible (masterOn);
    limiterOn.setTooltip ("Brickwall limiter: nothing goes over the ceiling (no clipping)");
    limiterAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (st, "mLimit", limiterOn);
    addAndMakeVisible (limiterOn);
    // v11: one-knob "make it sound better" master enhancer with presets
    enhOn.setTooltip ("Sound Enhancer on/off: a one-knob master polish (3-band compression, saturation, stereo width and air)");
    enhOnAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (st, "mEnhOn", enhOn);
    addAndMakeVisible (enhOn);
    if (auto* prm = dynamic_cast<juce::AudioParameterChoice*> (st.getParameter ("mEnhPreset")))
        enhPreset.addItemList (prm->choices, 1);
    enhPreset.setTooltip ("Sound Enhancer preset: the character it adds (Polish, Warm & Full, Epic Loud, Soft Ambient...)");
    enhPresetAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (st, "mEnhPreset", enhPreset);
    enhPreset.onChange = [this] { if (onMessage && enhPreset.getSelectedItemIndex() >= 0) onMessage ("Sound Enhancer: " + enhPreset.getText()); };
    addAndMakeVisible (enhPreset);

    masterPreset.addItemList ({ "Default (gentle clean-up)", "Glue & Balance", "Clean & Clear", "Cinematic Wide",
                                "Loud & Punchy", "Soft Ambience", "Bypass" }, 1);
    masterPreset.setTextWhenNothingSelected ("Master presets...");
    masterPreset.setTooltip ("Starting points for the master bus");
    masterPreset.onChange = [this] { applyMasterPreset (masterPreset.getSelectedItemIndex()); };
    addAndMakeVisible (masterPreset);

    resetButton.setTooltip ("Section volumes and pans back to their defaults, mutes and solos off");
    resetButton.onClick = [this] { resetMixer(); };
    addAndMakeVisible (resetButton);

    auto knob = [&] (juce::OwnedArray<Knob>& arr, const char* id, const char* label, const char* tip)
    {
        auto* k = arr.add (new Knob (st, id, label, tip));
        k->slider.setNumDecimalPlacesToDisplay (1);
        addAndMakeVisible (k);
    };
    knob (eqKnobs, "mRumble", "Rumble", "High-pass filter: removes sub-bass rumble below this frequency");
    knob (eqKnobs, "mLow", "Low", "Low shelf (120 Hz): body / boom");
    knob (eqKnobs, "mMud", "Mud", "Cut at 300 Hz: takes the boxy, muddy build-up out of stacked pads and strings");
    knob (eqKnobs, "mPres", "Presence", "Bell at 3 kHz: clarity of melodies and plucks");
    knob (eqKnobs, "mAir", "Air", "High shelf (9 kHz): sparkle (cut to soften harsh synths)");
    knob (eqKnobs, "mHiss", "Hiss", "Low-pass filter: removes hiss and fizz above this frequency");
    knob (compKnobs, "mThresh", "Thresh", "Compressor threshold: levels above this get turned down (evens out the volume)");
    knob (compKnobs, "mRatio", "Ratio", "How strongly loud parts are turned down");
    knob (compKnobs, "mAttack", "Attack", "How fast the compressor reacts");
    knob (compKnobs, "mRelease", "Release", "How fast it lets go");
    knob (compKnobs, "mMakeup", "Makeup", "Gain after compression");
    knob (outKnobs, "mCeil", "Ceiling", "Limiter ceiling: the loudest the output can get");
    knob (enhKnobs, "mEnhAmt", "Amount", "How much the Sound Enhancer does (0 = nothing, 100% = the full preset)");
    knob (outKnobs, "mWidth", "Width", "Stereo width (100% = as is, 0% = mono)");

    masterVolume.setSliderStyle (juce::Slider::LinearVertical);
    masterVolume.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 16);
    masterVolume.setTooltip ("Master volume");
    masterVolume.setDoubleClickReturnValue (true, 0.0);
    masterVolAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (st, "mOut", masterVolume);
    addAndMakeVisible (masterVolume);
    addAndMakeVisible (meterL);
    addAndMakeVisible (meterR);
    grMeter.setReduction (true);

    addAndMakeVisible (grMeter);
    grLabel.setText ("GR", juce::dontSendNotification);
    grLabel.setJustificationType (juce::Justification::centred);
    grLabel.setFont (juce::Font (juce::FontOptions (10.0f)));
    addAndMakeVisible (grLabel);
    themeChanged();
}

void MixerPanel::themeChanged()
{
    auto& t = themeOf (*this);
    for (auto* sp : strips)
    {
        auto c = sectionColour (t, sp->section);
        sp->name.setColour (juce::Label::textColourId, c);
        sp->sound.setColour (juce::Label::textColourId, t.textDim);
        sp->volume.setColour (juce::Slider::trackColourId, c);
        sp->volume.setColour (juce::Slider::thumbColourId, c.brighter (0.3f));
        sp->pan->setAccent (c);
        sp->meter.setAccent (c);
        sp->mute.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xffd04040));
        sp->solo.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xffe0b030));
        sp->solo.setColour (juce::TextButton::textColourOnId, juce::Colours::black);
    }
    for (auto* arr : { &eqKnobs, &compKnobs, &outKnobs })
        for (auto* k : *arr) k->setAccent (t.record);
    for (auto* l : { &masterTitle, &eqTitle, &compTitle, &outTitle }) l->setColour (juce::Label::textColourId, t.text);
    masterOn.setColour (juce::ToggleButton::tickColourId, t.record);
    limiterOn.setColour (juce::ToggleButton::tickColourId, t.record);
    masterVolume.setColour (juce::Slider::trackColourId, t.record);
    meterL.setAccent (t.record);
    meterR.setAccent (t.record);
    grLabel.setColour (juce::Label::textColourId, t.textDim);
    repaint();
}

void MixerPanel::refresh()
{
    for (auto* sp : strips)
    {
        sp->meter.setLevel (proc.meters.section[(size_t) sp->section].load());
        auto snd = proc.sectionSoundLabel (sp->section);
        if (sp->section == RecordSection) snd = "plays each note on its own section's sound";
        if (sp->sound.getText() != snd) { sp->sound.setText (snd, juce::dontSendNotification); sp->sound.setTooltip (snd); }
    }
    meterL.setLevel (proc.meters.masterL.load());
    meterR.setLevel (proc.meters.masterR.load());
    grMeter.setLevel (proc.meters.gainReductionDb.load());
}

void MixerPanel::paint (juce::Graphics& g)
{
    auto& t = themeOf (*this);
    auto r = getLocalBounds().toFloat().reduced (2.0f);
    g.setColour (t.panel);
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (t.line);
    g.drawRoundedRectangle (r, 8.0f, 1.0f);
    // strip separators and the master area
    if (! strips.isEmpty())
    {
        for (auto* sp : strips)
        {
            auto b = sp->name.getBounds().getUnion (sp->volume.getBounds()).getUnion (sp->mute.getBounds()).expanded (4, 4).toFloat();
            g.setColour (t.panelHeader);
            g.fillRoundedRectangle (b, 6.0f);
            g.setColour (sectionColour (t, sp->section));
            g.fillRoundedRectangle (b.removeFromTop (3.0f), 1.5f);
        }
        auto m = masterTitle.getBounds().getUnion (masterVolume.getBounds()).getUnion (grLabel.getBounds())
                     .getUnion (compKnobs.getLast()->getBounds()).expanded (6, 4).toFloat();
        g.setColour (t.panelHeader);
        g.fillRoundedRectangle (m, 6.0f);
        g.setColour (t.record);
        g.fillRoundedRectangle (m.removeFromTop (3.0f), 1.5f);
    }
}

void MixerPanel::resized()
{
    auto r = getLocalBounds().reduced (10, 8);
    // section strips on the left (about half), master on the right
    auto stripArea = r.removeFromLeft (juce::jmin (r.getWidth() * 58 / 100, strips.size() * 130));
    r.removeFromLeft (14);
    const int sw = stripArea.getWidth() / juce::jmax (1, strips.size());
    for (auto* sp : strips)
    {
        auto s = stripArea.removeFromLeft (sw).reduced (5, 2);
        sp->name.setBounds (s.removeFromTop (18));
        sp->sound.setBounds (s.removeFromTop (14));
        auto bottom = s.removeFromBottom (22);
        sp->mute.setBounds (bottom.removeFromLeft (bottom.getWidth() / 2 - 2));
        bottom.removeFromLeft (4);
        sp->solo.setBounds (bottom);
        s.removeFromBottom (3);
        auto panArea = s.removeFromBottom (juce::jmin (60, s.getHeight() / 3));
        sp->pan->setBounds (panArea.withSizeKeepingCentre (juce::jmin (70, panArea.getWidth()), panArea.getHeight()));
        s.removeFromBottom (2);
        sp->meter.setBounds (s.removeFromRight (8).withTrimmedBottom (18));
        s.removeFromRight (2);
        sp->volume.setBounds (s);
    }

    // master: title row, then EQ row, compressor row, output column on the right
    auto top = r.removeFromTop (24);
    masterTitle.setBounds (top.removeFromLeft (64));
    masterOn.setBounds (top.removeFromLeft (100));
    resetButton.setBounds (top.removeFromRight (84));
    top.removeFromRight (6);
    masterPreset.setBounds (top.removeFromRight (juce::jmin (210, top.getWidth())));
    r.removeFromTop (4);

    auto out = r.removeFromRight (juce::jmin (220, r.getWidth() / 3));
    r.removeFromRight (8);
    outTitle.setBounds (out.removeFromTop (16));
    auto meters = out.removeFromRight (50);
    grLabel.setBounds (meters.removeFromBottom (14).removeFromRight (16));
    grMeter.setBounds (meters.removeFromRight (12).withTrimmedBottom (2));
    meters.removeFromRight (4);
    meterR.setBounds (meters.removeFromRight (10));
    meters.removeFromRight (2);
    meterL.setBounds (meters.removeFromRight (10));
    auto vol = out.removeFromRight (64);
    masterVolume.setBounds (vol);
    auto outKnobCol = out;
    limiterOn.setBounds (outKnobCol.removeFromTop (22));
    const int okh = outKnobCol.getHeight() / juce::jmax (1, outKnobs.size());
    for (auto* k : outKnobs) k->setBounds (outKnobCol.removeFromTop (okh).withSizeKeepingCentre (juce::jmin (80, outKnobCol.getWidth()), okh));

    const int third = r.getHeight() / 3;
    auto enh = r.removeFromTop (third);
    enhTitle.setBounds (enh.removeFromTop (16));
    for (auto* k : enhKnobs) k->setBounds (enh.removeFromRight (juce::jmin (110, enh.getWidth() / 3)).reduced (2, 0));
    enh.removeFromRight (6);
    auto enhRow = enh.withSizeKeepingCentre (enh.getWidth(), 24);
    enhOn.setBounds (enhRow.removeFromLeft (56));
    enhRow.removeFromLeft (4);
    enhPreset.setBounds (enhRow.removeFromLeft (juce::jmin (220, enhRow.getWidth())));
    const int half = r.getHeight() / 2;
    auto eq = r.removeFromTop (half);
    eqTitle.setBounds (eq.removeFromTop (16));
    const int ew = eq.getWidth() / juce::jmax (1, eqKnobs.size());
    for (auto* k : eqKnobs) k->setBounds (eq.removeFromLeft (ew).reduced (2, 0));
    auto comp = r;
    compTitle.setBounds (comp.removeFromTop (16));
    const int cw = comp.getWidth() / juce::jmax (1, eqKnobs.size());
    for (auto* k : compKnobs) k->setBounds (comp.removeFromLeft (cw).reduced (2, 0));
}

void MixerPanel::applyMasterPreset (int index)
{
    struct MP { float on, rumble, low, mud, pres, air, hiss, thr, ratio, att, rel, makeup, lim, ceil, out, width; };
    static const MP presets[] = {
        //  on  rumble  low   mud  pres  air   hiss     thr    ratio att  rel  mk   lim  ceil  out  width
        { 1, 35,    0,   -2,   0,   0,   16000,  -18,   2.5f, 15, 180, 2,   1, -1.0f, 0, 1.0f },   // default
        { 1, 40,    0,   -3,   1,   0,   15000,  -22,   3.0f, 20, 220, 4,   1, -1.0f, 0, 1.0f },   // glue & balance
        { 1, 60,   -1,   -5,   2,   1,   13000,  -18,   2.0f, 15, 160, 2,   1, -1.0f, 0, 1.0f },   // clean & clear
        { 1, 30,    1,   -3,   0,   2,   17000,  -20,   2.0f, 30, 300, 2,   1, -1.0f, 0, 1.4f },   // cinematic wide
        { 1, 45,    2,   -3,   2,   1,   16000,  -26,   4.0f, 8,  120, 7,   1, -0.5f, 0, 1.1f },   // loud & punchy
        { 1, 50,    0,   -4,  -2,  -3,    9000,  -24,   2.0f, 40, 400, 3,   1, -2.0f, 0, 1.3f },   // soft ambience
        { 0, 20,    0,    0,   0,   0,   20000,    0,   1.0f, 15, 180, 0,   0,  0.0f, 0, 1.0f },   // bypass
    };
    if (index < 0 || index >= (int) std::size (presets)) return;
    auto& m = presets[index];
    auto set = [this] (const char* id, float v)
    {
        if (auto* prm = proc.apvts.getParameter (id)) prm->setValueNotifyingHost (prm->convertTo0to1 (v));
    };
    set ("mOn", m.on); set ("mRumble", m.rumble); set ("mLow", m.low); set ("mMud", m.mud); set ("mPres", m.pres);
    set ("mAir", m.air); set ("mHiss", m.hiss); set ("mThresh", m.thr); set ("mRatio", m.ratio); set ("mAttack", m.att);
    set ("mRelease", m.rel); set ("mMakeup", m.makeup); set ("mLimit", m.lim); set ("mCeil", m.ceil); set ("mOut", m.out);
    set ("mWidth", m.width);
    if (onMessage) onMessage ("Master: " + masterPreset.getText());
    masterPreset.setSelectedId (0, juce::dontSendNotification);
}

void MixerPanel::resetMixer()
{
    for (int s = 0; s < NumSections; ++s)
        for (auto* id : { "vol", "pan", "mute", "solo" })
            if (auto* prm = proc.apvts.getParameter (PID::sec (s, id))) prm->setValueNotifyingHost (prm->getDefaultValue());
    if (onMessage) onMessage ("Mixer reset");
}
