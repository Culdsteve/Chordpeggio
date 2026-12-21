#include "SynthPanel.h"
#include "Theme.h"

using cp::SynthParams;

SynthPanel::SynthPanel (ChordpeggioProcessor& p, int sec) : proc (p), section (sec)
{
    // which section's sound is being edited (each sequencer has its own synth)
    for (int s : { (int) cp::MelodySection, (int) cp::ArpSection, (int) cp::ChordSection, (int) cp::BassSection, (int) cp::RecordSection })
        sectionBox.addItem (sectionName (s) + " sound", s + 1);
    sectionBox.addItem ("All sections", 100);
    sectionBox.setSelectedId (section + 1, juce::dontSendNotification);
    sectionBox.setTooltip ("Each sequencer plays its own synth sound: choose which one these controls edit");
    sectionBox.onChange = [this]
    {
        int id = sectionBox.getSelectedId();
        section = id == 100 ? -1 : id - 1;
        loadFromProcessor();
    };
    addAndMakeVisible (sectionBox);
    title.setText ("ORCHESTRAL HYBRID SYNTH", juce::dontSendNotification);
    title.setFont (juce::Font (juce::FontOptions (18.0f, juce::Font::bold)));
    addAndMakeVisible (title);

    juce::StringArray waves { "Sine", "Saw", "Square", "Triangle", "Wavetable", "Noise", "Pluck (String)",
                              "Granular (cloud)", "Modal (struck)" };
    choices.push_back ({ "Osc A", &SynthParams::waveA, waves, 0, nullptr, nullptr });
    choices.push_back ({ "Osc B", &SynthParams::waveB, waves, 0, nullptr, nullptr });
    choices.push_back ({ "Filter", &SynthParams::filterMode, { "Low Pass", "Band Pass", "High Pass" }, 0, nullptr, nullptr });
    choices.push_back ({ "Unison", &SynthParams::unison, { "1", "2", "3", "4" }, 1, nullptr, nullptr });
    choices.push_back ({ "Material", &SynthParams::modalMaterial, { "Wood Bar", "Bell", "Glass", "Gong", "Timpani", "Tine", "String" }, 0, nullptr, nullptr });

    auto f = [&] (const char* n, float SynthParams::* fld, float lo, float hi)
    { floats.push_back ({ n, fld, lo, hi, nullptr, nullptr }); };
    f ("Table A", &SynthParams::tableA, 0, 1);      f ("Table B", &SynthParams::tableB, 0, 1);
    f ("B Mix", &SynthParams::mixB, 0, 1);           f ("B Semi", &SynthParams::semiB, -24, 36);
    f ("B Fine", &SynthParams::fineB, -1, 1);        f ("PW", &SynthParams::pulseWidth, 0.05f, 0.95f);
    f ("Sub", &SynthParams::sub, 0, 1);              f ("Noise", &SynthParams::noise, 0, 1);
    f ("FM", &SynthParams::fm, 0, 1);                f ("Detune", &SynthParams::detune, 0, 1);
    f ("Cutoff", &SynthParams::cutoff, 0, 1);        f ("Reso", &SynthParams::resonance, 0, 1);
    f ("Flt Env", &SynthParams::filterEnv, -1, 1);   f ("Key Trk", &SynthParams::keyTrack, 0, 1);
    f ("Drive", &SynthParams::drive, 0, 1);          f ("LFO Rate", &SynthParams::lfoRate, 0.05f, 12);
    f ("Vibrato", &SynthParams::lfoPitch, 0, 1);     f ("LFO Filt", &SynthParams::lfoFilter, 0, 1);
    f ("Vib Delay", &SynthParams::vibDelay, 0, 2);   f ("Pluck Ring", &SynthParams::pluckDecay, 0, 1);
    f ("Pluck Tone", &SynthParams::pluckTone, 0, 1); f ("Formant", &SynthParams::formant, 0, 1);
    f ("Vowel AOU", &SynthParams::vowel, 0, 1);
    f ("Pitch Env", &SynthParams::pitchEnv, -48, 48); f ("Pitch Time", &SynthParams::pitchTime, 0.01f, 6);
    f ("Amp A", &SynthParams::aA, 0.001f, 4);        f ("Amp D", &SynthParams::aD, 0.01f, 4);
    f ("Amp S", &SynthParams::aS, 0, 1);             f ("Amp R", &SynthParams::aR, 0.01f, 5);
    f ("Flt A", &SynthParams::fA, 0.001f, 4);        f ("Flt D", &SynthParams::fD, 0.01f, 4);
    f ("Flt S", &SynthParams::fS, 0, 1);             f ("Flt R", &SynthParams::fR, 0.01f, 5);
    f ("Chorus", &SynthParams::chorus, 0, 1);        f ("Delay", &SynthParams::delay, 0, 1);
    f ("Dly Time", &SynthParams::delayTime, 0.05f, 1.5f); f ("Dly Fbk", &SynthParams::delayFeedback, 0, 0.9f);
    f ("Reverb", &SynthParams::reverb, 0, 1);        f ("Room Size", &SynthParams::roomSize, 0, 1);
    f ("Gain", &SynthParams::gain, 0, 1.5f);
    // v12: granular and modal
    f ("Grain Size", &SynthParams::grainSize, 0, 1);  f ("Grain Dens", &SynthParams::grainDensity, 0, 1);
    f ("Grain Spray", &SynthParams::grainSpray, 0, 1); f ("Shimmer", &SynthParams::grainShimmer, 0, 1);
    f ("Ring", &SynthParams::modalDecay, 0, 1);       f ("Hi Damp", &SynthParams::modalDamp, 0, 1);
    f ("Mallet", &SynthParams::modalHardness, 0, 1);  f ("Inharm", &SynthParams::modalSpread, 0, 1);

    for (auto& c : choices)
    {
        c.box = std::make_unique<juce::ComboBox>();
        c.box->addItemList (c.items, 1);
        c.box->onChange = [this] { push(); };
        c.label = std::make_unique<juce::Label> (c.name, c.name);
        addAndMakeVisible (*c.box);
        addAndMakeVisible (*c.label);
    }
    for (auto& fc : floats)
    {
        fc.slider = std::make_unique<juce::Slider> (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow);
        fc.slider->setRange (fc.lo, fc.hi, 0.0);
        if (fc.hi > 2.0f && fc.lo >= 0.0f && fc.name.startsWith ("Amp") ) fc.slider->setSkewFactorFromMidPoint (0.5);
        if (fc.name.startsWith ("Flt A") || fc.name.startsWith ("Flt D") || fc.name.startsWith ("Flt R")) fc.slider->setSkewFactorFromMidPoint (0.5);
        fc.slider->setNumDecimalPlacesToDisplay (2);
        fc.slider->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 56, 13);
        fc.slider->onValueChange = [this] { push(); };
        fc.label = std::make_unique<juce::Label> (fc.name, fc.name);
        fc.label->setJustificationType (juce::Justification::centred);
        addAndMakeVisible (*fc.slider);
        addAndMakeVisible (*fc.label);
    }
    loadFromProcessor();
    setSize (1040, 640);
    startTimerHz (4);
}

void SynthPanel::loadFromProcessor()
{
    updating = true;
    current = proc.getSynthParams (section < 0 ? cp::MelodySection : section);
    for (auto& c : choices) c.box->setSelectedItemIndex (current.*(c.field) - c.offset, juce::dontSendNotification);
    for (auto& fc : floats) fc.slider->setValue (current.*(fc.field), juce::dontSendNotification);
    title.setText ("ORCHESTRAL HYBRID SYNTH  -  " + (section < 0 ? proc.synthPresetName : proc.getSectionSynthName (section)), juce::dontSendNotification);
    updating = false;
}

void SynthPanel::timerCallback()
{
    // reflect preset changes made from the main window
    auto p = proc.getSynthParams (section < 0 ? cp::MelodySection : section);
    if (p.toString() != current.toString()) loadFromProcessor();
}

void SynthPanel::push()
{
    if (updating) return;
    for (auto& c : choices) current.*(c.field) = c.box->getSelectedItemIndex() + c.offset;
    for (auto& fc : floats) current.*(fc.field) = (float) fc.slider->getValue();
    auto name = section < 0 ? proc.synthPresetName : proc.getSectionSynthName (section);
    if (! name.endsWith ("*")) name << "*";
    if (section < 0) proc.setSynthParams (current, name);
    else proc.setSectionSynth (section, current, name);
}

void SynthPanel::paint (juce::Graphics& g)
{
    auto* lf = dynamic_cast<ChordpeggioLookAndFeel*> (&getLookAndFeel());
    auto& t = lf != nullptr ? lf->getTheme() : getThemes().front();
    g.fillAll (t.panel);
}

void SynthPanel::resized()
{
    auto r = getLocalBounds().reduced (12);
    auto head = r.removeFromTop (28);
    sectionBox.setBounds (head.removeFromRight (190).reduced (0, 2));
    title.setBounds (head);
    auto top = r.removeFromTop (28);
    int cw = top.getWidth() / (int) choices.size();
    for (auto& c : choices)
    {
        auto s = top.removeFromLeft (cw).reduced (4, 2);
        c.label->setBounds (s.removeFromLeft (54));
        c.box->setBounds (s);
    }
    r.removeFromTop (8);
    const int cols = 11;
    const int rows = ((int) floats.size() + cols - 1) / cols;
    const int w = r.getWidth() / cols, h = r.getHeight() / rows;
    for (size_t i = 0; i < floats.size(); ++i)
    {
        juce::Rectangle<int> cell (r.getX() + (int) (i % cols) * w, r.getY() + (int) (i / cols) * h, w, h);
        floats[i].label->setBounds (cell.removeFromTop (14));
        floats[i].slider->setBounds (cell.reduced (2));
    }
}
