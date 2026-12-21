#include "FxPanel.h"

using namespace cp;

static const Theme& themeOf (const juce::Component& c)
{
    auto* lf = dynamic_cast<ChordpeggioLookAndFeel*> (&c.getLookAndFeel());
    return lf != nullptr ? lf->getTheme() : getThemes().front();
}

static juce::Colour trackColour (const Theme& t, int s)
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

static const int kTrackOrder[] = { MelodySection, ArpSection, ChordSection, BassSection, CounterSection, DrumsSection, RecordSection };

FxPanel::FxPanel (ChordpeggioProcessor& p) : proc (p)
{
    title.setText ("FX", juce::dontSendNotification);
    title.setFont (juce::Font (juce::FontOptions (15.0f, juce::Font::bold)));
    addAndMakeVisible (title);
    for (int s : kTrackOrder)
    {
        auto* b = trackButtons.add (new juce::TextButton (sectionName (s)));
        b->setClickingTogglesState (false);
        b->setTooltip ("Show the sound and FX of the " + sectionName (s) + " track");
        b->onClick = [this, s] { selectTrack (s); };
        addAndMakeVisible (b);
    }
    bankLabel.setFont (juce::Font (juce::FontOptions (11.0f)));
    bankLabel.setJustificationType (juce::Justification::centredRight);
    bankLabel.setMinimumHorizontalScale (0.6f);
    addAndMakeVisible (bankLabel);
    loadBankButton.setTooltip ("Load any General MIDI SoundFont (.sf2). Every track that plays the SoundFont uses it.");
    loadBankButton.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Load a SoundFont", proc.getUserFolder ("SoundFonts"), "*.sf2");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc)
        {
            auto f = fc.getResult();
            if (f.existsAsFile()) { proc.loadSoundFont (f.getFullPathName()); if (onMessage) onMessage ("Loading SoundFont " + f.getFileName() + "..."); }
        });
    };
    addAndMakeVisible (loadBankButton);
    factoryBankButton.setTooltip ("Back to the bank that ships with Chordpeggio: GeneralUser GS (free for any use)");
    factoryBankButton.onClick = [this] { proc.loadSoundFont ({}); if (onMessage) onMessage ("Loading the factory SoundFont..."); };
    addAndMakeVisible (factoryBankButton);

    sourceLabel.setText ("Sound", juce::dontSendNotification);
    instLabel.setText ("Instrument", juce::dontSendNotification);
    for (auto* l : { &sourceLabel, &instLabel }) { l->setFont (juce::Font (juce::FontOptions (12.0f))); l->setJustificationType (juce::Justification::centredRight); addAndMakeVisible (l); }
    sourceBox.addItemList ({ "Built-in Synth", "SoundFont" }, 1);
    sourceBox.setTooltip ("What plays this track: the built-in hybrid synth, or a sampled instrument from the SoundFont "
                          "(harps, strings, brass, winds, choir, drums and most real instruments sound best as SoundFont)");
    addAndMakeVisible (sourceBox);
    instrumentBox.setTooltip ("SoundFont instrument. Auto picks the instrument that matches the track's sound; "
                              "sounds with no real-instrument match (synth pads, fantasy instruments, FX) stay on the synth.");
    instrumentBox.onChange = [this] { instrumentChosen(); };
    addAndMakeVisible (instrumentBox);
    playingLabel.setFont (juce::Font (juce::FontOptions (11.5f)));
    playingLabel.setMinimumHorizontalScale (0.6f);
    addAndMakeVisible (playingLabel);

    fxOn.setTooltip ("This track's FX on / off");
    addAndMakeVisible (fxOn);
    for (auto& fp : fxPresets()) fxPresetBox.addItem (fp.name, fxPresetBox.getNumItems() + 1);
    fxPresetBox.setTextWhenNothingSelected ("FX presets...");
    fxPresetBox.setTooltip ("Starting points for this track's FX");
    fxPresetBox.onChange = [this]
    {
        const int i = fxPresetBox.getSelectedItemIndex();
        if (i < 0) return;
        proc.setFx (track, fxPresets()[(size_t) i].fx);
        if (onMessage) onMessage (sectionName (track) + " FX: " + fxPresetBox.getText());
        fxPresetBox.setSelectedId (0, juce::dontSendNotification);
    };
    addAndMakeVisible (fxPresetBox);
    copyAllButton.setTooltip ("Give every track the same FX as this one");
    copyAllButton.onClick = [this]
    {
        auto f = proc.getFx (track);
        for (int s = 0; s < NumSections; ++s) if (s != track) proc.setFx (s, f);
        if (onMessage) onMessage ("FX of " + sectionName (track) + " copied to every track");
    };
    addAndMakeVisible (copyAllButton);
    resetButton.setTooltip ("This track's FX back to off (dry)");
    resetButton.onClick = [this] { proc.setFx (track, FxSettings()); if (onMessage) onMessage (sectionName (track) + " FX reset"); };
    addAndMakeVisible (resetButton);

    const char* groups[] = { "EQ", "UNISON", "CHORUS", "DELAY", "REVERB" };
    for (int i = 0; i < 5; ++i)
    {
        groupTitles[i].setText (groups[i], juce::dontSendNotification);
        groupTitles[i].setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
        addAndMakeVisible (groupTitles[i]);
    }
    for (auto& d : delayDivisionNames()) delayTimeBox.addItem (d, delayTimeBox.getNumItems() + 1);
    delayTimeBox.setTooltip ("Delay time, in step with the tempo (T = triplet, . = dotted)");
    addAndMakeVisible (delayTimeBox);
    delayTimeLabel.setText ("Time", juce::dontSendNotification);
    delayTimeLabel.setJustificationType (juce::Justification::centred);
    delayTimeLabel.setFont (juce::Font (juce::FontOptions (11.0f)));
    addAndMakeVisible (delayTimeLabel);

    bindTrack();
    themeChanged();
}

FxPanel::~FxPanel() = default;

void FxPanel::selectTrack (int section)
{
    track = juce::jlimit (0, NumSections - 1, section);
    bindTrack();
    resized();
    repaint();
}

void FxPanel::bindTrack()
{
    auto& st = proc.apvts;
    const int s = track;
    sourceAtt.reset(); delayAtt.reset(); fxOnAtt.reset();
    eqKnobs.clear(); uniKnobs.clear(); choKnobs.clear(); dlyKnobs.clear(); revKnobs.clear();
    sourceAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (st, PID::sec (s, "src"), sourceBox);
    delayAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (st, PID::sec (s, "fxDlyTime"), delayTimeBox);
    fxOnAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (st, PID::sec (s, "fxOn"), fxOn);
    auto knob = [&] (juce::OwnedArray<Knob>& arr, const char* id, const char* label, const juce::String& tip, bool integer = false)
    {
        auto* k = arr.add (new Knob (st, PID::sec (s, id), label, tip, integer));
        addAndMakeVisible (k);
    };
    knob (eqKnobs, "fxLowCut", "Low Cut", "High-pass: removes rumble and boom below this frequency");
    knob (eqKnobs, "fxLow", "Low", "Low shelf (200 Hz): body and weight (boost for tough low strings and drums)");
    knob (eqKnobs, "fxMid", "Mid", "Bell EQ: boost or cut around the Mid Freq");
    knob (eqKnobs, "fxMidHz", "Mid Freq", "Centre of the Mid band");
    knob (eqKnobs, "fxHigh", "High", "High shelf (5 kHz): cut to soften shrill harps, bells and plucks, boost for air");
    knob (eqKnobs, "fxHighCut", "High Cut", "Low-pass: removes fizz and shrillness above this frequency");
    knob (uniKnobs, "fxUniVoices", "Voices", "Unison voices: 1 = off, 2-4 = detuned copies spread across the stereo field", true);
    knob (uniKnobs, "fxUniCents", "Detune", "How far apart the unison voices are tuned (cents)");
    knob (uniKnobs, "fxUniMix", "Mix", "How loud the unison voices are against the original");
    knob (choKnobs, "fxChoMix", "Mix", "Chorus amount (shimmer and width)");
    knob (choKnobs, "fxChoRate", "Rate", "Chorus speed");
    knob (choKnobs, "fxChoDepth", "Depth", "Chorus depth");
    knob (dlyKnobs, "fxDlyMix", "Mix", "Echo level (tempo-synced ping-pong delay)");
    knob (dlyKnobs, "fxDlyFb", "Feedback", "How many repeats");
    knob (revKnobs, "fxRevMix", "Mix", "Reverb amount");
    knob (revKnobs, "fxRevSize", "Size", "Room to cathedral");
    knob (revKnobs, "fxRevTone", "Tone", "Dark to bright reverb");
    for (int i = 0; i < trackButtons.size(); ++i) trackButtons[i]->setToggleState (kTrackOrder[i] == s, juce::dontSendNotification);
    shownProgram = -2; shownTrack = -1;
    themeChanged();
    refresh();
}

void FxPanel::rebuildInstrumentBox()
{
    instrumentBox.clear (juce::dontSendNotification);
    auto bank = proc.getSoundFontBank();
    const bool drums = track == DrumsSection;
    juce::String autoText = "Auto";
    const int autoProg = proc.autoSoundFontProgram (track);
    if (autoProg >= 0)
        autoText << " (" << (bank != nullptr ? juce::String (bank->presetName (drums ? 128 : 0, autoProg))
                                              : juce::String (drums ? gmDrumKitName (autoProg) : gmProgramName (autoProg))) << ")";
    else autoText << " (no match: built-in synth)";
    instrumentBox.addItem (autoText, 1);
    instrumentBox.addSeparator();
    if (drums)
    {
        for (int k : gmDrumKits())
            if (bank == nullptr || bank->has (128, k))
                instrumentBox.addItem (bank != nullptr ? juce::String (bank->presetName (128, k)) : juce::String (gmDrumKitName (k)), k + 2);
    }
    else
    {
        for (int prog = 0; prog < 128; ++prog)
        {
            juce::String nm = bank != nullptr ? juce::String (bank->presetName (0, prog)) : juce::String (gmProgramName (prog));
            instrumentBox.addItem (juce::String (prog + 1) + "  " + nm, prog + 2);
        }
    }
}

void FxPanel::instrumentChosen()
{
    const int id = instrumentBox.getSelectedId();
    if (id <= 0) return;
    const int prog = id - 2;   // -1 = Auto
    proc.setSectionSource (track, prog >= 0 || proc.sectionWantsSoundFont (track), prog);
    shownProgram = prog;
    if (onMessage) onMessage (sectionName (track) + ": " + instrumentBox.getText());
}

void FxPanel::refresh()
{
    const int loads = proc.soundFontLoads.load();
    const auto sound = proc.getSectionSynthName (track);
    if (loads != shownLoads || shownTrack != track || sound != shownSound)
    {
        shownLoads = loads; shownTrack = track; shownSound = sound;
        rebuildInstrumentBox();
        shownProgram = -2;
    }
    auto* prm = proc.apvts.getRawParameterValue (PID::sec (track, "sfprog"));
    const int chosen = prm != nullptr ? juce::roundToInt (prm->load()) : -1;
    if (chosen != shownProgram)
    {
        shownProgram = chosen;
        instrumentBox.setSelectedId (chosen + 2, juce::dontSendNotification);
    }
    auto status = proc.soundFontStatus();
    if (bankLabel.getText() != "SoundFont: " + status) { bankLabel.setText ("SoundFont: " + status, juce::dontSendNotification); bankLabel.setTooltip (status); }
    juce::String playing = "Playing: " + proc.sectionSoundLabel (track);
    if (proc.sectionWantsSoundFont (track) && ! proc.sectionUsesSoundFont (track) && ! proc.sectionUsesVst (track))
        playing << (proc.getSoundFontBank() == nullptr ? "  (no SoundFont loaded)" : "  (no SoundFont match: synth)");
    if (proc.sectionOnSharedVst (track)) playing << "  (the shared VST plays every track: FX can't split it)";
    if (track == RecordSection) playing = "Record notes play on the sound of the track they came from";
    if (playingLabel.getText() != playing) { playingLabel.setText (playing, juce::dontSendNotification); playingLabel.setTooltip (playing); }
    instrumentBox.setEnabled (sourceBox.getSelectedId() == 2);
}

void FxPanel::themeChanged()
{
    auto& t = themeOf (*this);
    auto c = trackColour (t, track);
    title.setColour (juce::Label::textColourId, t.text);
    for (int i = 0; i < trackButtons.size(); ++i)
    {
        trackButtons[i]->setColour (juce::TextButton::buttonOnColourId, trackColour (t, kTrackOrder[i]).withAlpha (0.85f));
        trackButtons[i]->setColour (juce::TextButton::textColourOnId, juce::Colours::black);
    }
    for (auto& g : groupTitles) g.setColour (juce::Label::textColourId, c);
    for (auto* arr : { &eqKnobs, &uniKnobs, &choKnobs, &dlyKnobs, &revKnobs })
        for (auto* k : *arr) k->setAccent (c);
    for (auto* l : { &bankLabel, &playingLabel, &delayTimeLabel }) l->setColour (juce::Label::textColourId, t.textDim);
    for (auto* l : { &sourceLabel, &instLabel }) l->setColour (juce::Label::textColourId, t.text);
    fxOn.setColour (juce::ToggleButton::tickColourId, c);
    repaint();
}

void FxPanel::paint (juce::Graphics& g)
{
    auto& t = themeOf (*this);
    auto r = getLocalBounds().toFloat().reduced (2.0f);
    g.setColour (t.panel);
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (t.line);
    g.drawRoundedRectangle (r, 8.0f, 1.0f);
    auto c = trackColour (t, track);
    for (auto* arr : { &eqKnobs, &uniKnobs, &choKnobs, &dlyKnobs, &revKnobs })
    {
        if (arr->isEmpty()) continue;
        juce::Rectangle<int> b;
        for (auto* k : *arr) b = b.isEmpty() ? k->getBounds() : b.getUnion (k->getBounds());
        if (arr == &dlyKnobs) b = b.getUnion (delayTimeBox.getBounds());
        const int gi = arr == &eqKnobs ? 0 : arr == &uniKnobs ? 1 : arr == &choKnobs ? 2 : arr == &dlyKnobs ? 3 : 4;
        b = b.getUnion (groupTitles[gi].getBounds());
        auto bf = b.expanded (5, 4).toFloat();
        g.setColour (t.panelHeader);
        g.fillRoundedRectangle (bf, 6.0f);
        g.setColour (c);
        g.fillRoundedRectangle (bf.removeFromTop (3.0f), 1.5f);
    }
}

void FxPanel::resized()
{
    auto r = getLocalBounds().reduced (12, 8);
    auto row1 = r.removeFromTop (24);
    title.setBounds (row1.removeFromLeft (34));
    for (auto* b : trackButtons) { b->setBounds (row1.removeFromLeft (76).reduced (2, 0)); }
    row1.removeFromLeft (10);
    factoryBankButton.setBounds (row1.removeFromRight (100));
    row1.removeFromRight (4);
    loadBankButton.setBounds (row1.removeFromRight (96));
    row1.removeFromRight (6);
    bankLabel.setBounds (row1);
    r.removeFromTop (6);

    auto row2 = r.removeFromTop (24);
    sourceLabel.setBounds (row2.removeFromLeft (44));
    row2.removeFromLeft (4);
    sourceBox.setBounds (row2.removeFromLeft (130));
    row2.removeFromLeft (8);
    instLabel.setBounds (row2.removeFromLeft (70));
    row2.removeFromLeft (4);
    instrumentBox.setBounds (row2.removeFromLeft (250));
    row2.removeFromLeft (10);
    resetButton.setBounds (row2.removeFromRight (74));
    row2.removeFromRight (4);
    copyAllButton.setBounds (row2.removeFromRight (150));
    row2.removeFromRight (4);
    fxPresetBox.setBounds (row2.removeFromRight (170));
    row2.removeFromRight (6);
    fxOn.setBounds (row2.removeFromRight (70));
    row2.removeFromRight (6);
    playingLabel.setBounds (row2);
    r.removeFromTop (12);

    // five groups, widths by knob count (the delay's time menu counts as one)
    const int counts[5] = { eqKnobs.size(), uniKnobs.size(), choKnobs.size(), dlyKnobs.size() + 1, revKnobs.size() };
    int total = 0; for (int c : counts) total += c;
    const int gap = 14;
    const int unit = (r.getWidth() - gap * 4) / juce::jmax (1, total);
    juce::OwnedArray<Knob>* arrs[5] = { &eqKnobs, &uniKnobs, &choKnobs, &dlyKnobs, &revKnobs };
    const int knobH = juce::jmin (92, r.getHeight() - 20);
    for (int gi = 0; gi < 5; ++gi)
    {
        auto g = r.removeFromLeft (unit * counts[gi]);
        r.removeFromLeft (gap);
        groupTitles[gi].setBounds (g.removeFromTop (18).reduced (4, 0));
        auto row = g.removeFromTop (knobH);
        auto& arr = *arrs[gi];
        for (int i = 0; i < arr.size(); ++i)
        {
            if (gi == 3 && i == 1)
            {
                auto cell = row.removeFromLeft (unit);
                delayTimeLabel.setBounds (cell.removeFromBottom (16));
                delayTimeBox.setBounds (cell.withSizeKeepingCentre (juce::jmin (unit - 6, 78), 24));
            }
            arr[i]->setBounds (row.removeFromLeft (unit).reduced (2, 0));
        }
    }
}
