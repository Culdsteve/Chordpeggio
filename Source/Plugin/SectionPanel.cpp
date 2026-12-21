#include "SectionPanel.h"
#include "FactoryPresets.h"
#include "../Engine/HybridSynth.h"

using namespace cp;

// ---------------------------------------------------------------------------
Knob::Knob (juce::AudioProcessorValueTreeState& s, const juce::String& paramId, const juce::String& text,
            const juce::String& tooltip, bool integer)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, 14);
    slider.setTooltip (tooltip);
    slider.setPopupDisplayEnabled (false, false, nullptr);
    addAndMakeVisible (slider);
    label.setText (text, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (label);
    att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (s, paramId, slider);
    if (integer) slider.setNumDecimalPlacesToDisplay (0);
    else slider.setNumDecimalPlacesToDisplay (2);
}

void Knob::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (13));
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, r.getWidth(), 13);
    slider.setBounds (r);
}

void Knob::setAccent (juce::Colour c) { slider.setColour (juce::Slider::rotarySliderFillColourId, c); }

// ---------------------------------------------------------------------------
void DiceButton::clicked()
{
    int f = face;
    while (f == face) f = rnd.nextInt (6) + 1;
    face = f;
    repaint();
}

void DiceButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    auto b = getLocalBounds().toFloat();
    juce::Rectangle<float> textArea;
    if (text.isNotEmpty())
    {
        textArea = b.removeFromRight (b.getWidth() - b.getHeight());
        b = b.reduced (1.0f);
    }
    auto side = juce::jmin (b.getWidth(), b.getHeight()) - 2.0f;
    auto die = b.withSizeKeepingCentre (side, side);
    if (down) die = die.reduced (1.0f);
    {
        // slight tilt so it reads as a die rather than a button
        juce::Graphics::ScopedSaveState ss (g);
        g.addTransform (juce::AffineTransform::rotation (-0.12f, die.getCentreX(), die.getCentreY()));
        auto body = over ? accent.brighter (0.25f) : accent;
        g.setGradientFill (juce::ColourGradient (body.brighter (0.35f), die.getX(), die.getY(), body.darker (0.35f), die.getRight(), die.getBottom(), false));
        g.fillRoundedRectangle (die, side * 0.2f);
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.drawRoundedRectangle (die, side * 0.2f, 1.0f);
        g.setColour (body.getPerceivedBrightness() > 0.55f ? juce::Colour (0xff15151f) : juce::Colours::white);
        const float r = side * 0.09f;
        auto at = [&] (float fx, float fy) { g.fillEllipse (die.getX() + die.getWidth() * fx - r, die.getY() + die.getHeight() * fy - r, r * 2, r * 2); };
        const float lo = 0.27f, mid = 0.5f, hi = 0.73f;
        switch (face)
        {
            case 1: at (mid, mid); break;
            case 2: at (lo, lo); at (hi, hi); break;
            case 3: at (lo, lo); at (mid, mid); at (hi, hi); break;
            case 4: at (lo, lo); at (hi, lo); at (lo, hi); at (hi, hi); break;
            case 5: at (lo, lo); at (hi, lo); at (mid, mid); at (lo, hi); at (hi, hi); break;
            default: at (lo, lo); at (hi, lo); at (lo, mid); at (hi, mid); at (lo, hi); at (hi, hi); break;
        }
    }
    if (text.isNotEmpty())
    {
        g.setColour (over ? accent.brighter (0.3f) : accent);
        g.setFont (juce::Font (juce::FontOptions (juce::jmin (14.0f, textArea.getHeight() * 0.42f), juce::Font::bold)));
        g.drawFittedText (text, textArea.reduced (4, 0).toNearestInt(), juce::Justification::centredLeft, 2);
    }
}

// ---------------------------------------------------------------------------
void DragMidiButton::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging || e.getDistanceFromDragStart() < 6) return;
    dragging = true;
    auto f = juce::File::getSpecialLocation (juce::File::tempDirectory)
                 .getChildFile (proc.suggestedFileName (sectionName (section)) + ".mid");
    if (proc.writeSectionMidi (section, f).existsAsFile())
        juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this);
}

// ---------------------------------------------------------------------------
const std::vector<LinePreset>& SectionPanel::linePresets() const
{
    return section == MelodySection ? melodyPresets() : section == CounterSection ? counterPresets() : bassPresets();
}

const std::vector<ArpPreset>& SectionPanel::stepPresets() const
{
    return section == DrumsSection ? drumPresets() : arpPresets();
}

SectionPanel::SectionPanel (ChordpeggioProcessor& p, int s)
    : grid (p, s), proc (p), section (s), patternSquares (p, s), dragButton (p, s)
{
    auto& st = proc.apvts;
    const juce::String title = sectionName (section).toUpperCase();

    enableButton.setButtonText (section == RecordSection ? "PLAYBACK" : title);
    enableButton.setTooltip (section == RecordSection ? "Loop playback of the recorded clip"
                                                      : "Enable the " + sectionName (section) + " sequencer");
    enableAtt = std::make_unique<ButtonAtt> (st, PID::sec (section, "enabled"), enableButton);
    addAndMakeVisible (enableButton);
    addAndMakeVisible (grid);
    grid.onMessage = [this] (const juce::String& m) { if (onMessage) onMessage (m); };

    // ---- presets
    if (isStep())
    {
        int id = 1;
        juce::String cat;
        for (auto& a : stepPresets())
        {
            if (cat != a.category) { cat = a.category; presetBox.addSectionHeading (cat); }
            presetBox.addItem (a.name, id++);
        }
        const juce::String what = section == DrumsSection ? " drum grooves..." : " arp presets...";
        presetBox.setTextWhenNothingSelected (juce::String ((int) stepPresets().size()) + what);
        presetBox.setTooltip (section == DrumsSection ? "Load a drum groove (including the battle drums and percussion). "
                                                        "Rows are kit pieces (General MIDI drum notes on channel 10)"
                            : "Load an arpeggio pattern");
        generateButton.setTooltip (section == DrumsSection ? "Generate a random drum groove" : "Generate a random arpeggio");
    }
    else if (section == ChordSection)
    {
        int id = 1;
        juce::String cat;
        for (auto& pr : chordProgressions())
        {
            if (cat != pr.category) { cat = pr.category; presetBox.addSectionHeading (cat); }
            presetBox.addItem (juce::String (pr.name) + "  (" + scaleNames()[(size_t) pr.scale] + ")", id++);
        }
        id = 1;
        for (auto& r : chordRhythms()) rhythmBox.addItem (r.name, id++);
        presetBox.setTextWhenNothingSelected (juce::String ((int) chordProgressions().size()) + " progressions...");
        rhythmBox.setSelectedId (1, juce::dontSendNotification);
        presetBox.setTooltip ("Load a fantasy chord progression (also sets its scale/mode and default rhythm)");
        rhythmBox.setTooltip ("Orchestral rhythm used for the progression");
        rhythmBox.onChange = [this] { if (presetBox.getSelectedId() > 0) applyPreset(); };
        addAndMakeVisible (rhythmBox);
        generateButton.setTooltip ("Generate a random chord progression");
    }
    else if (isLine())
    {
        int id = 1;
        juce::String cat;
        for (auto& lp : linePresets())
        {
            if (cat != lp.category) { cat = lp.category; presetBox.addSectionHeading (cat); }
            presetBox.addItem (lp.name, id++);
        }
        const bool mel = section == MelodySection, cnt = section == CounterSection;
        presetBox.setTextWhenNothingSelected (juce::String ((int) linePresets().size())
                                              + (mel ? " melodies..." : cnt ? " counter melodies..." : " bass lines..."));
        presetBox.setTooltip (mel ? "Load a melody. Rows are scale degrees from the key, so it fits any key and scale"
                            : cnt ? "Load a counter melody: a second line under the tune that moves where the melody holds. "
                                    "Rows are scale degrees from the key"
                                  : "Load a bass line. Rows are steps from the current chord's root");
        generateButton.setTooltip (mel ? "Generate a random melody" : cnt ? "Generate a random counter melody" : "Generate a random bass line");
    }

    if (generates())
    {
        presetBox.onChange = [this]
        {
            if (section == ChordSection && presetBox.getSelectedId() > 0)
            {
                auto& pr = chordProgressions()[(size_t) presetBox.getSelectedId() - 1];
                rhythmBox.setSelectedId (pr.rhythm + 1, juce::dontSendNotification);
                if (grid.selectedBar < 0) setParam ("scale", (float) pr.scale);
            }
            applyPreset();
        };
        addAndMakeVisible (presetBox);
        generateButton.onClick = [this] { generate(); };
        addAndMakeVisible (generateButton);
        invertButton.setTooltip (section == ChordSection
            ? "Invert: keeps the first chord and picks random smooth-voice-leading inversions for the others (or the selected bar). Shift+wheel on a chord sets its inversion"
            : "Invert: bar 1 becomes the motif, other bars (or the selected bar) get random inversions of it");
        invertButton.onClick = [this] { invert(); };
        if (section != DrumsSection) addAndMakeVisible (invertButton);   // inverting kit pieces makes no sense
        varyButton.setTooltip ("Vary: makes a variation of the current sequence (or only the selected bar)");
        varyButton.onClick = [this] { vary(); };
        addAndMakeVisible (varyButton);
        diceButton.setTooltip ("Roll the dice: random " + sectionName (section) + " preset, sound and settings");
        diceButton.onClick = [this] { rollDice(); };
        addAndMakeVisible (diceButton);
    }
    else
    {
        recButton.setTooltip ("Record what you hear. Waits for the first note, then records for the chosen number of bars");
        recButton.setClickingTogglesState (false);
        recButton.onClick = [this]
        {
            if (proc.engine.getRecState() == Engine::RecState::Idle) proc.engine.requestRecord();
            else proc.engine.requestStopRecord();
        };
        addAndMakeVisible (recButton);
        quantizeButton.setTooltip ("Auto-quantize recorded notes to the grid");
        overdubButton.setTooltip ("Keep the existing take and record on top of it");
        quantizeAtt = std::make_unique<ButtonAtt> (st, "quantize", quantizeButton);
        overdubAtt = std::make_unique<ButtonAtt> (st, "overdub", overdubButton);
        addAndMakeVisible (quantizeButton);
        addAndMakeVisible (overdubButton);
        fitButton.setTooltip ("Scroll the piano roll to the recorded notes (mouse wheel scrolls too)");
        fitButton.onClick = [this] { grid.fitRecordView(); };
        addAndMakeVisible (fitButton);
    }

    // ---- this section's own sound: a built-in synth sound or its own VST
    soundBox.setTextWhenNothingSelected ("Sound...");
    soundBox.setTooltip ("What this section plays: a built-in sound, a VST loaded just for this section, or the shared VST "
                         "from the top bar. Changing it changes only this section.");
    soundBox.onChange = [this]
    {
        const int id = soundBox.getSelectedId();
        if (id >= 5000 && id - 5000 < vstChoices.size())
        {
            auto desc = vstChoices[id - 5000];
            if (onBeforeVstChange) onBeforeVstChange (section);
            juce::String err;
            const bool ok = proc.sectionInstrument (section).load (desc, err);
            shownSound = {};
            syncSoundBox();
            if (onSoundChanged) onSoundChanged();
            if (onMessage) onMessage (ok ? sectionName (section) + " plays " + desc.name + " (its own VST)"
                                         : "Could not load " + desc.name + ": " + err);
            return;
        }
        if (id == 4997)
        {
            // back onto the shared VST (the top bar's Instrument): only this section
            if (proc.sectionInstrument (section).isLoaded()) { if (onBeforeVstChange) onBeforeVstChange (section); proc.sectionInstrument (section).unload(); }
            proc.setSectionWantsShared (section, true);
            shownSound = {};
            syncSoundBox();
            if (onSoundChanged) onSoundChanged();
            if (onMessage) onMessage (sectionName (section) + " plays the shared VST (" + proc.instrument.getName() + ")");
            return;
        }
        if (id == 4999)
        {
            if (onBeforeVstChange) onBeforeVstChange (section);
            proc.sectionInstrument (section).unload();
            shownSound = {};
            syncSoundBox();
            if (onSoundChanged) onSoundChanged();
            if (onMessage) onMessage (sectionName (section) + ": removed its VST");
            return;
        }
        int i = id - 1;
        if (section == DrumsSection)
        {
            if (i < 0 || i >= (int) drumKits().size()) return;
            if (proc.sectionInstrument (section).isLoaded()) { if (onBeforeVstChange) onBeforeVstChange (section); proc.sectionInstrument (section).unload(); }
            proc.setSectionWantsShared (section, false);   // only this section leaves the shared VST
            proc.setSectionSynthByName (section, drumKits()[(size_t) i].name);
            shownSound = {};
            syncSoundBox();
            if (onSoundChanged) onSoundChanged();
            if (onMessage) onMessage ("Drums kit: " + juce::String (drumKits()[(size_t) i].name));
            return;
        }
        if (i < 0 || i >= (int) synthPresets().size()) return;
        const bool hadOwn = proc.sectionInstrument (section).isLoaded();
        if (hadOwn) { if (onBeforeVstChange) onBeforeVstChange (section); proc.sectionInstrument (section).unload(); }
        // v8: only this section changes. The shared VST stays loaded for the other sections.
        proc.setSectionWantsShared (section, false);
        proc.setSectionSynthByName (section, synthPresets()[(size_t) i].name);   // v13: modal bells & plucks
        shownSound = {};
        syncSoundBox();
        if (onSoundChanged) onSoundChanged();
        if (onMessage) onMessage (sectionName (section) + " sound: " + synthPresets()[(size_t) i].name
                                  + (hadOwn ? "  (its VST was removed)" : juce::String()));
    };
    rebuildSoundBox();
    addAndMakeVisible (soundBox);
    editSoundButton.setTooltip ("Open this section's sound: its VST's window, or the built-in synth editor");
    editSoundButton.onClick = [this] { if (onEditSound) onEditSound (section); };
    addAndMakeVisible (editSoundButton);

    // ---- v9: pattern squares 1-4, Var per pattern, pattern order. v6: Behavior
    varLoopButton.setTooltip ("Var for the pattern shown: it plays as written the first time, then every later pass plays a "
                              "variation of it (3 variations take turns: A, A1, A2, A3, A1...). Each pattern has its own Var switch");
    varLoopButton.onClick = [this]
    {
        const bool on = varLoopButton.getToggleState();
        proc.setPatternVar (section, viewed(), on);
        if (onMessage) onMessage (sectionName (section) + " pattern " + juce::String (viewed() + 1)
                                  + (on ? ": Var on - later passes play variations of it" : ": Var off - it always plays as written"));
    };
    addAndMakeVisible (varLoopButton);
    patternSquares.setTooltip ("Patterns: click a number to see and edit that pattern. 1 is the generated one (Gen, presets and "
                               "imports always go to 1); 2-6 are made from 1 until you edit them. Click a dim square to add it. "
                               "Right-click for more");
    patternSquares.onPick = [this] (int k) { showPattern (k); };
    patternSquares.onMenu = [this] (int k, int r)
    {
        auto pid = PID::sec (section, "patterns");
        if (r == 1) { proc.resetPatternN (section, k); if (onMessage) onMessage ("Pattern " + juce::String (k + 1) + " is made from pattern 1 again"); }
        if (r == 2) { proc.setPatternN (section, k, proc.getPattern (section)); if (onMessage) onMessage ("Pattern 1 copied into pattern " + juce::String (k + 1)); }
        if (r == 3)
        {
            // remove this pattern and the ones above it (and take them out of the order)
            setParam (pid, (float) juce::jmax (1, k));
            for (int j = k; j < kMaxPatterns; ++j) proc.resetPatternN (section, j);
            auto order = ChordpeggioProcessor::parseOrder (proc.getOrderText (section));
            juce::StringArray kept;
            for (int o : order) if (o < k) kept.add (juce::String (o + 1));
            proc.setOrderText (section, kept.joinIntoString (" "));
            if (viewed() >= k) showPattern (k - 1, false);
            if (onMessage) onMessage (sectionName (section) + ": " + juce::String (juce::jmax (1, k)) + (k == 1 ? " pattern" : " patterns"));
        }
        if (r == 4) { proc.setPatternN (section, k, {}); if (onMessage) onMessage ("Pattern " + juce::String (k + 1) + " cleared - draw it from scratch"); }
        grid.refresh();
    };
    addAndMakeVisible (patternSquares);
    orderLabel.setText ("Order", juce::dontSendNotification);
    orderLabel.setFont (juce::Font (juce::FontOptions (11.0f)));
    orderLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (orderLabel);
    orderEditor.setTooltip ("Pattern order: the patterns play in this order, one per loop, then it repeats. "
                            "Type numbers 1-6, e.g. 1 2 1 3. Empty = 1 2 3 ... in turn");
    orderEditor.setTextToShowWhenEmpty ("1 2 3 ...", juce::Colours::grey);
    orderEditor.setInputRestrictions (40, "123456 ,-");
    orderEditor.setJustification (juce::Justification::centredLeft);
    orderEditor.setIndents (4, 3);
    orderEditor.onReturnKey = [this] { commitOrder(); grid.grabKeyboardFocus(); };
    orderEditor.onFocusLost = [this] { commitOrder(); };
    orderEditor.onEscapeKey = [this] { orderEditor.setText (proc.getOrderText (section), false); };
    addAndMakeVisible (orderEditor);
    if (auto* prm = dynamic_cast<juce::AudioParameterChoice*> (st.getParameter (PID::sec (section, "behavior"))))
        for (int i = 0; i < prm->choices.size(); ++i)
            behaviorBox.addItem (i == 0 ? juce::String ("Behavior: Off") : "Behave: " + prm->choices[i], i + 1);
    behaviorAtt = std::make_unique<ComboAtt> (st, PID::sec (section, "behavior"), behaviorBox);
    behaviorBox.setTooltip ("Behavior: plays the MIDI the way real players would. Strings: legato, slightly late swells. "
                            "Brass: accented phrase starts, tongued short notes. Woodwinds: one breath at a time, breathy long notes. "
                            "Drums/Percussion: accented downbeats, short hits, flams on loud notes. Each keeps notes in the instrument's range "
                            "and sends expression (CC1/CC11) to your VST");
    addAndMakeVisible (behaviorBox);

    // ---- v11: Rhythm and Harmony
    if (hasShaping())
    {
        auto fill = [&] (juce::ComboBox& box, const char* id)
        {
            if (auto* prm = dynamic_cast<juce::AudioParameterChoice*> (st.getParameter (PID::sec (section, id))))
                for (int i = 0; i < prm->choices.size(); ++i) box.addItem (prm->choices[i], i + 1);
        };
        fill (rhyTypeBox, "rhyType");
        fill (harmTypeBox, "harmType");
        rhyAtt = std::make_unique<ButtonAtt> (st, PID::sec (section, "rhy"), rhyButton);
        harmAtt = std::make_unique<ButtonAtt> (st, PID::sec (section, "harm"), harmButton);
        rhyTypeAtt = std::make_unique<ComboAtt> (st, PID::sec (section, "rhyType"), rhyTypeBox);
        harmTypeAtt = std::make_unique<ComboAtt> (st, PID::sec (section, "harmType"), harmTypeBox);
        rhyButton.setTooltip ("Rhythm: every note of this track is re-played in the rhythm picked next to it "
                              "(gallop, ostinato, jig, march, heartbeat...). Notes keep their pitch; long notes become a pattern of hits");
        rhyTypeBox.setTooltip ("Rhythm type used when Rhythm is on");
        harmButton.setTooltip ("Harmony: every note of this track gets harmony notes in the key (3rds, 6ths, power 5ths, "
                               "octaves, a choir...). Chords harmonize only their top note");
        harmTypeBox.setTooltip ("Harmony type used when Harmony is on");
        rhyButton.onClick = [this] { if (onMessage) onMessage (sectionName (section) + (rhyButton.getToggleState() ? ": Rhythm on - " + rhyTypeBox.getText() : ": Rhythm off")); };
        harmButton.onClick = [this] { if (onMessage) onMessage (sectionName (section) + (harmButton.getToggleState() ? ": Harmony on - " + harmTypeBox.getText() : ": Harmony off")); };
        for (juce::Component* c : { (juce::Component*) &rhyButton, (juce::Component*) &rhyTypeBox,
                                    (juce::Component*) &harmButton, (juce::Component*) &harmTypeBox })
            addAndMakeVisible (c);
    }

    // ---- v12: which song patterns this track plays in
    if (section != RecordSection)
    {
        playsInLabel.setText ("Plays in", juce::dontSendNotification);
        playsInLabel.setFont (juce::Font (juce::FontOptions (11.0f)));
        playsInLabel.setJustificationType (juce::Justification::centredRight);
        addAndMakeVisible (playsInLabel);
        for (int k = 0; k < kMaxPatterns; ++k)
        {
            auto* b = inButtons.add (new juce::TextButton (juce::String (k + 1)));
            b->setClickingTogglesState (true);
            b->setTooltip ("Song pattern " + juce::String (k + 1) + ": lit = this track plays in it, dark = silent there "
                           "(like muting it for that part of the song). Use Arrange in the top bar for ready-made song forms");
            b->setWantsKeyboardFocus (false);
            inAtts.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (st, PID::sec (section, "in" + juce::String (k + 1)), *b));
            b->onClick = [this, k, b]
            {
                if (onMessage) onMessage (sectionName (section) + (b->getToggleState() ? " plays in song pattern " : " is silent in song pattern ")
                                          + juce::String (k + 1));
            };
            addAndMakeVisible (b);
        }
    }

    // ---- mute / solo
    muteButton.setClickingTogglesState (true);
    soloButton.setClickingTogglesState (true);
    muteButton.setTooltip ("Mute this section (it keeps its place in time)");
    soloButton.setTooltip ("Solo: only soloed sections play");
    muteAtt = std::make_unique<ButtonAtt> (st, PID::sec (section, "mute"), muteButton);
    soloAtt = std::make_unique<ButtonAtt> (st, PID::sec (section, "solo"), soloButton);
    addAndMakeVisible (muteButton);
    addAndMakeVisible (soloButton);

    if (section == RecordSection)
    {
        timerLabel.setTooltip ("Record playhead / total length of the Record clip");
        timerLabel.setJustificationType (juce::Justification::centred);
        timerLabel.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 14.0f, juce::Font::bold)));
        addAndMakeVisible (timerLabel);
    }


    paintButton.setTooltip ("Off: draw notes and drag to set length. On: paint notes by dragging across the grid");
    paintButton.onClick = [this] { grid.paintMode = paintButton.getToggleState(); };
    addAndMakeVisible (paintButton);
    if (section == ChordSection)
    {
        notesButton.setTooltip ("Show every note of each chord on a piano roll (click to add a chord, drag to move it)");
        notesButton.onClick = [this] { grid.setNotesView (notesButton.getToggleState()); };
        addAndMakeVisible (notesButton);
    }

    clearButton.setTooltip ("Remove all notes in this section (or only in the selected bar)");
    clearButton.onClick = [this] { applyToSelection ({}); };
    addAndMakeVisible (clearButton);

    importButton.setTooltip ("Import a MIDI file into this section");
    importButton.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Import MIDI", juce::File(), "*.mid;*.midi");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this] (const juce::FileChooser& fc)
        {
            auto f = fc.getResult();
            if (! f.existsAsFile()) return;
            grid.filesDropped ({ f.getFullPathName() }, 0, 0);
        });
    };
    addAndMakeVisible (importButton);

    exportButton.setTooltip ("Export this section as a MIDI file");
    exportButton.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Export MIDI",
            proc.getUserFolder ("MIDI").getChildFile (proc.suggestedFileName (sectionName (section)) + ".mid"), "*.mid");
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
                              [this] (const juce::FileChooser& fc)
        {
            auto f = fc.getResult();
            if (f == juce::File()) return;
            auto written = proc.writeSectionMidi (section, f.withFileExtension ("mid"));
            if (onMessage) onMessage (written.existsAsFile() ? "Saved " + written.getFullPathName() : "MIDI export failed");
        });
    };
    addAndMakeVisible (exportButton);
    addAndMakeVisible (dragButton);

    // ---- combos
    auto setupCombo = [&] (juce::ComboBox& box, juce::Label& lab, const juce::String& id, const juce::String& text,
                           std::unique_ptr<ComboAtt>& att, const juce::String& tip)
    {
        if (auto* prm = dynamic_cast<juce::AudioParameterChoice*> (st.getParameter (id)))
            box.addItemList (prm->choices, 1);
        att = std::make_unique<ComboAtt> (st, id, box);
        box.setTooltip (tip);
        lab.setText (text, juce::dontSendNotification);
        lab.setJustificationType (juce::Justification::centredLeft);
        addAndMakeVisible (box);
        addAndMakeVisible (lab);
    };
    setupCombo (rateBox, rateLabel, PID::sec (section, "rate"), "Rate", rateAtt, "Step length / note rate of the grid");
    if (generates())
        setupCombo (lenBox, lenLabel, PID::sec (section, "noteLen"), "Length", lenAtt,
                    "Note Length: As Drawn keeps the grid lengths; a value sets every note to that length; Random gives each note its own length");
    switch (section)
    {
        case ArpSection:
            setupCombo (extraBox1, extraLabel1, "arpMode", "Mode", extraAtt1,
                        "Chord Tones: rows step through the held/chord notes. Scale Steps: rows are scale degrees");
            break;
        case ChordSection:
            setupCombo (extraBox1, extraLabel1, "chordType", "Type", extraAtt1, "Chord type built on each degree");
            setupCombo (extraBox2, extraLabel2, "voicing", "Voicing", extraAtt2, "Close, open (drop-2), wide or orchestral (bass doubled an octave down) voicing");
            setupCombo (extraBox3, extraLabel3, "chordStyle", "Style", extraAtt3,
                        "Chord Style. Chords: every note of the chord. Pad: each chord held until the next one, softer, like a string pad. "
                        "Root / Third / Fifth / Top Note: one note of each chord. Power: root, fifth and octave");
            break;
        case CounterSection:
            setupCombo (extraBox1, extraLabel1, "cntMode", "Mode", extraAtt1,
                        "Against Melody: notes that would clash with the melody move to a 3rd or 6th from it, and the line stays under the tune. "
                        "Scale / Chord Snap / Chord Tones: like the Melody modes");
            break;
        case MelodySection:
            setupCombo (extraBox1, extraLabel1, "melMode", "Mode", extraAtt1,
                        "Scale: rows are scale degrees. Chord Snap: notes on the beat snap to the current chord. "
                        "Chord Tones: every note snaps to the chord. Pentatonic: five-note folk scale");
            break;
        case BassSection:
            setupCombo (extraBox1, extraLabel1, "bassMode", "Follow", extraAtt1,
                        "Follow Chord: the root moves with the Chord sequencer. Held Note: root of the held chord. Pedal Tonic: always the key's tonic");
            setupCombo (extraBox2, extraLabel2, "bassDouble", "Double", extraAtt2, "Double every bass note an octave up, a fifth up or an octave down");
            break;
        case DrumsSection:
            break;   // Drums pick their kit in the sound box
        default:
            setupCombo (extraBox1, extraLabel1, "qRate", "Q Grid", extraAtt1, "Quantize grid for recording");
            break;
    }

    // ---- knobs
    auto addKnob = [&] (const juce::String& id, const juce::String& name, const juce::String& tip, bool integer = false)
    {
        auto* k = knobs.add (new Knob (st, id, name, tip, integer));
        addAndMakeVisible (k);
    };
    auto sid = [this] (const char* n) { return PID::sec (section, n); };
    addKnob (sid ("vol"), "Volume", "This section's volume (the same fader as in the Mixer). "
                                    "Bar lengths: the Bars + / - in the top bar, presets and the Gen button");
    addKnob (sid ("octave"), "Octave", "Transpose by octaves", true);
    if (generates())
        addKnob (sid ("range"), "Range", "Octave range: +1..+3 plays each loop pass an octave higher (up to 3), -1..-3 goes lower", true);
    addKnob (sid ("velocity"), "Velocity", "Velocity scaling");
    addKnob (sid ("gate"), "Gate", "Note length as a fraction of the drawn (or Length) value");
    if (generates())
    {
        addKnob (sid ("density"), "Density", "Below 100%: notes drop out at random. Above 100%: extra notes are added between them");
        addKnob (sid ("rests"), "Rests", "Turns this share of the notes into rests (random, set by Seed)");
        addKnob (sid ("accents"), "Accents", "Accents this share of the notes (louder, random, set by Seed)");
        addKnob (sid ("seed"), "Seed", "Random seed for Rests, Accents and Random note lengths", true);
    }
    addKnob (sid ("chan"), "MIDI Ch", "MIDI channel this section sends on (Main = the Out Ch setting). "
                                      "Give each section its own channel to drive different instruments in your DAW", true);
    if (section == ChordSection)
        addKnob ("inversion", "Inversion", "Default chord inversion (0-3); chords set by the Invert button keep their own", true);
    if (section == RecordSection)
        addKnob ("qStrength", "Q Amt", "Quantize strength");

    syncSoundBox();
    themeChanged();
}

SectionPanel::~SectionPanel() = default;

juce::Colour SectionPanel::accent() const
{
    auto* lf = dynamic_cast<ChordpeggioLookAndFeel*> (&getLookAndFeel());
    auto& t = lf != nullptr ? lf->getTheme() : getThemes().front();
    switch (section)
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

void SectionPanel::themeChanged()
{
    auto c = accent();
    for (auto* k : knobs) k->setAccent (c);
    for (juce::Button* b : std::initializer_list<juce::Button*> { &enableButton, &paintButton, &notesButton, &quantizeButton, &overdubButton, &varLoopButton })
        b->setColour (juce::ToggleButton::tickColourId, c);
    patternSquares.accent = c;
    patternSquares.repaint();
    recButton.setColour (juce::TextButton::buttonOnColourId, c);
    muteButton.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xffd04040));
    soloButton.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xffe0b030));
    soloButton.setColour (juce::TextButton::textColourOnId, juce::Colours::black);
    timerLabel.setColour (juce::Label::textColourId, c);
    diceButton.setAccent (c);
    repaint();
}

void SectionPanel::rebuildSoundBox()
{
    soundBox.clear (juce::dontSendNotification);
    vstChoices = proc.instrument.getInstruments();
    if (! vstChoices.isEmpty())
    {
        soundBox.addSectionHeading ("VST for this section only");
        for (int i = 0; i < vstChoices.size(); ++i)
            soundBox.addItem (vstChoices[i].name + "  (" + vstChoices[i].manufacturerName + ")", 5000 + i);
        soundBox.addItem ("Remove this section's VST", 4999);
    }
    if (proc.instrument.isLoaded())
    {
        soundBox.addSectionHeading ("Shared VST (top bar)");
        soundBox.addItem ("Use the shared VST: " + proc.instrument.getName(), 4997);
    }
    else
    {
        soundBox.addSectionHeading ("VST for this section only");
        soundBox.addItem ("(click Scan VSTs in the top bar first)", 4998);
        soundBox.setItemEnabled (4998, false);
    }
    int sid = 1;
    if (section == DrumsSection)
    {
        // the Drums section plays a whole kit (one sound per row), or a drum VST
        soundBox.addSectionHeading ("Built-in drum kits");
        for (auto& k : drumKits()) soundBox.addItem (k.name, sid++);
    }
    else
    {
        juce::String cat;
        for (auto& sp : synthPresets())
        {
            if (cat != sp.category) { cat = sp.category; soundBox.addSectionHeading (juce::String ("Built-in: ") + cat); }
            soundBox.addItem (sp.name, sid++);
        }
    }
    shownSound = {};
    syncSoundBox();
}

void SectionPanel::syncSoundBox()
{
    auto name = proc.sectionSoundLabel (section);
    if (name == shownSound && (soundBox.getSelectedId() > 0 || soundBox.getText() == name)) return;
    shownSound = name;
    int sel = 0;
    if (proc.sectionOnSharedVst (section)) sel = 4997;
    else if (! proc.sectionUsesVst (section))
    {
        int idx = 0;
        if (section == DrumsSection)
        {
            for (auto& k : drumKits()) { ++idx; if (name == k.name) sel = idx; }
        }
        else
            for (auto& sp : synthPresets())
            {
                ++idx;
                if (name.trimCharactersAtEnd ("*") == sp.name) sel = idx;
            }
    }
    soundBox.setSelectedId (sel, juce::dontSendNotification);
    if (sel == 0) soundBox.setText (name, juce::dontSendNotification);
    editSoundButton.setButtonText (proc.sectionUsesVst (section) ? "VST" : "Edit");
    editSoundButton.setEnabled (section != DrumsSection || proc.sectionUsesVst (section));   // kits have no synth editor
}

void SectionPanel::setParam (const juce::String& id, float value)
{
    if (auto* prm = proc.apvts.getParameter (id))
        prm->setValueNotifyingHost (prm->convertTo0to1 (value));
}

int SectionPanel::perBar() const
{
    auto s = proc.buildSettings();
    return stepsPerBar (s.timeSig, s.section[(size_t) section].rate);
}

int SectionPanel::bars() const
{
    return juce::jlimit (1, kMaxBars, proc.buildSettings().section[(size_t) section].bars);
}

void SectionPanel::applyToSelection (const Pattern& full)
{
    const int k = viewed();
    if (grid.selectedBar < 0) proc.setPatternN (section, k, full);
    else proc.setPatternN (section, k, mergeRange (proc.getPatternN (section, k), full, barRange (grid.selectedBar, perBar(), bars())));
    grid.refresh();
}

static juce::String barText (int b) { return b < 0 ? juce::String() : " (bar " + juce::String (b + 1) + ")"; }

void SectionPanel::showPattern (int k, bool announce)
{
    k = juce::jlimit (0, kMaxPatterns - 1, k);
    const int count = proc.buildSettings().section[(size_t) section].patternCount();
    if (k >= count) setParam (PID::sec (section, "patterns"), (float) (k + 1));   // a dim square adds patterns up to it
    proc.viewPattern[(size_t) section] = k;
    varLoopButton.setToggleState (proc.getPatternVar (section, k), juce::dontSendNotification);
    grid.refresh();
    patternSquares.refresh();
    if (announce && onMessage)
        onMessage (sectionName (section) + ": pattern " + juce::String (k + 1)
                   + (k == 0 ? juce::String (" (the generated one)")
                             : proc.isPatternOwned (section, k) ? juce::String (" (your edit)")
                                                                : juce::String (" (made from pattern 1 - edit it to make it your own)"))
                   + (k >= count ? juce::String ("  - added") : juce::String()));
}

void SectionPanel::commitOrder()
{
    auto before = proc.getOrderText (section);
    proc.setOrderText (section, orderEditor.getText());
    auto after = proc.getOrderText (section);
    orderEditor.setText (after, false);
    if (before != after && onMessage)
        onMessage (sectionName (section) + " pattern order: " + (after.isEmpty() ? juce::String ("1 2 3 ... in turn") : after));
    patternSquares.refresh();
}

// ---------------------------------------------------------------------------
int PatternSquares::squareAt (juce::Point<int> p) const
{
    const int w = (getWidth() - 2 * (kMaxPatterns - 1)) / kMaxPatterns;
    for (int k = 0; k < kMaxPatterns; ++k)
        if (p.x >= k * (w + 2) && p.x < k * (w + 2) + w) return k;
    return -1;
}

void PatternSquares::refresh()
{
    auto ss = proc.buildSettings().section[(size_t) section];
    int c = ss.patternCount(), v = juce::jlimit (0, cp::kMaxPatterns - 1, proc.viewPattern[(size_t) section]);
    int pv = proc.engine.getPlayingVariant (section);
    int pl = proc.engine.getPlayStep (section) >= 0 && pv >= 0 ? pv / 4 : -1;
    int ow = 0, vr = 0;
    for (int k = 1; k < kMaxPatterns; ++k) if (proc.isPatternOwned (section, k)) ow |= 1 << k;
    for (int k = 0; k < kMaxPatterns; ++k) if (ss.varOn (k)) vr |= 1 << k;
    if (c != count || v != view || pl != playing || ow != owned || vr != vars)
    {
        count = c; view = v; playing = pl; owned = ow; vars = vr;
        repaint();
    }
}

void PatternSquares::paint (juce::Graphics& g)
{
    const int w = (getWidth() - 2 * (kMaxPatterns - 1)) / kMaxPatterns;
    const int h = juce::jmin (getHeight(), w + 2);
    const int y = (getHeight() - h) / 2;
    for (int k = 0; k < kMaxPatterns; ++k)
    {
        auto r = juce::Rectangle<float> ((float) (k * (w + 2)), (float) y, (float) w, (float) h).reduced (0.5f);
        const bool exists = k < count;
        if (k == view)        g.setColour (accent);
        else if (exists)      g.setColour (accent.withAlpha (0.22f));
        else                  g.setColour (juce::Colours::white.withAlpha (0.05f));
        g.fillRoundedRectangle (r, 3.0f);
        g.setColour (k == playing ? juce::Colours::white : accent.withAlpha (exists ? 0.6f : 0.2f));
        g.drawRoundedRectangle (r, 3.0f, k == playing ? 2.0f : 1.0f);
        g.setColour (k == view ? (accent.getPerceivedBrightness() > 0.6f ? juce::Colours::black : juce::Colours::white)
                               : juce::Colours::white.withAlpha (exists ? 0.9f : 0.3f));
        g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
        g.drawText (juce::String (k + 1), r, juce::Justification::centred, false);
        if (exists && (owned >> k & 1))   // edited by hand
        {
            g.setColour (k == view ? juce::Colours::black.withAlpha (0.6f) : accent);
            g.fillEllipse (r.getRight() - 6.0f, r.getY() + 2.0f, 4.0f, 4.0f);
        }
        if (exists && (vars >> k & 1))    // Var on
        {
            g.setColour (k == view ? juce::Colours::black.withAlpha (0.6f) : accent);
            g.fillRect (r.getX() + 3.0f, r.getBottom() - 3.0f, r.getWidth() - 6.0f, 1.5f);
        }
    }
}

void PatternSquares::mouseDown (const juce::MouseEvent& e)
{
    const int k = squareAt (e.getPosition());
    if (k < 0) return;
    if (e.mods.isPopupMenu())
    {
        if (k == 0 || k >= count) { if (onPick) onPick (k); return; }
        juce::PopupMenu m;
        m.addSectionHeader ("Pattern " + juce::String (k + 1));
        m.addItem (1, "Make it from pattern 1 again", (owned >> k & 1) != 0);
        m.addItem (2, "Copy pattern 1 into it");
        m.addItem (4, "Clear it (draw from scratch)");
        m.addSeparator();
        m.addItem (3, k == 1 ? "Remove patterns 2-6" : "Remove pattern " + juce::String (k + 1) + (k < kMaxPatterns - 1 ? " and above" : ""));
        juce::Component::SafePointer<PatternSquares> safe (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [safe, k] (int r)
        {
            if (safe != nullptr && r > 0 && safe->onMenu) safe->onMenu (k, r);
        });
        return;
    }
    if (onPick) onPick (k);
}

void SectionPanel::rollDice()
{
    grid.setSelectedBar (-1);
    auto text = randomizeSection (proc, section, rng);
    presetBox.setSelectedId (0, juce::dontSendNotification);
    syncSoundBox();
    grid.refresh();
    if (onSoundChanged) onSoundChanged();
    if (onMessage) onMessage ("Rolled " + text);
}

void SectionPanel::applyPreset()
{
    showPattern (0, false);   // v9: presets load into pattern 1
    auto s = proc.buildSettings();
    const int sel = grid.selectedBar;
    if (isStep() || isLine())
    {
        int i = presetBox.getSelectedId() - 1;
        if (i < 0) return;
        Pattern full;
        Rate presetRate;
        juce::String name;
        int presetBars = s.section[(size_t) section].bars;
        if (isStep())
        {
            auto pr = stepPresets()[(size_t) i];
            presetRate = pr.rate;
            if (sel >= 0) pr.rate = s.section[(size_t) section].rate;   // keep the section's grid when editing one bar
            else if (section != ArpSection) presetBars = juce::jlimit (1, kMaxBars, juce::jmax (presetBars, cp::presetBars (pr, s.timeSig)));
            full = makeArpPattern (pr, s.timeSig, section == ArpSection ? s.section[ArpSection].bars : presetBars);
            name = pr.name;
        }
        else
        {
            auto lp = linePresets()[(size_t) i];
            presetRate = lp.rate;
            if (sel < 0) presetBars = juce::jlimit (1, kMaxBars, linePresetBars (lp, s.timeSig));
            else lp.rate = s.section[(size_t) section].rate;
            full = makeLinePattern (lp, s.timeSig, presetBars, lineOffset(), lineRows());
            name = lp.name;
        }
        if (sel < 0)
        {
            setParam (PID::sec (section, "rate"), (float) (int) presetRate);
            if (isLine() || section == DrumsSection) setParam (PID::sec (section, "bars"), (float) presetBars);
            proc.setPattern (section, full);
            grid.refresh();
        }
        else
        {
            // the selected bar gets the preset's first bar
            const int pb = perBar();
            Pattern shifted;
            full.forEachStartingIn (0, pb, [&] (const SeqNote& n) { auto c = n; c.start += sel * pb; shifted.notes.push_back (c); });
            applyToSelection (shifted);
        }
        if (onMessage) onMessage (sectionName (section) + " preset: " + name + barText (sel));
    }
    else if (section == ChordSection)
    {
        int i = presetBox.getSelectedId() - 1;
        int r = juce::jmax (0, rhythmBox.getSelectedId() - 1);
        if (i < 0) return;
        auto& pr = chordProgressions()[(size_t) i];
        int progBars = 4;
        auto full = makeChordPattern (pr, chordRhythms()[(size_t) r], s.timeSig, s.section[ChordSection].rate, progBars);
        if (sel < 0)
        {
            setParam (PID::sec (ChordSection, "bars"), (float) progBars);
            proc.setPattern (ChordSection, full);
            grid.refresh();
        }
        else
        {
            // the selected bar gets the matching bar of the progression
            const int pb = perBar();
            const int src = sel % juce::jmax (1, progBars);
            Pattern shifted;
            full.forEachStartingIn (src * pb, (src + 1) * pb, [&] (const SeqNote& n) { auto c = n; c.start += (sel - src) * pb; shifted.notes.push_back (c); });
            applyToSelection (shifted);
        }
        if (onMessage) onMessage (juce::String ("Progression: ") + pr.name + " - " + scaleNames()[(size_t) pr.scale] + ", "
                                  + chordRhythms()[(size_t) r].name + barText (sel));
    }
}

void SectionPanel::generate()
{
    showPattern (0, false);   // v9: whatever is generated is pattern 1
    auto s = proc.buildSettings();
    auto& ss = s.section[(size_t) section];
    switch (section)
    {
        case ArpSection:    applyToSelection (generateArp (rng, s.timeSig, ss.rate, ss.bars)); break;
        case ChordSection:  applyToSelection (generateChords (rng, s.timeSig, ss.rate, ss.bars)); break;
        case MelodySection: applyToSelection (generateMelody (rng, s.timeSig, ss.rate, ss.bars)); break;
        case BassSection:   applyToSelection (generateBass (rng, s.timeSig, ss.rate, ss.bars)); break;
        case CounterSection: applyToSelection (generateCounter (rng, s.timeSig, ss.rate, ss.bars)); break;
        case DrumsSection:  applyToSelection (generateDrums (rng, s.timeSig, ss.rate, ss.bars)); break;
        default: return;
    }
    presetBox.setSelectedId (0, juce::dontSendNotification);
    static const char* what[] = { "arpeggio", "progression", "", "melody", "bass line", "counter melody", "drum groove" };
    if (onMessage) onMessage ("Generated a new " + juce::String (what[section]) + barText (grid.selectedBar));
}

void SectionPanel::invert()
{
    auto s = proc.buildSettings();
    auto cur = proc.getPatternN (section, viewed());
    if (cur.empty()) { if (onMessage) onMessage ("Nothing to invert - load a preset or draw some notes first"); return; }
    Pattern out;
    if (section == ChordSection)
    {
        int tonic = proc.engine.getLabelTonic(), offs = proc.engine.getLabelDegreeOffset();
        if (proc.engine.getLabelPool().empty()) Engine::chordTonic (Engine::defaultTriad (s)[0], s, tonic, offs);
        out = invertChords (cur, rng, tonic, offs, s.scale,
                            s.chordType, s.voicing, s.inversion, perBar(), bars(), grid.selectedBar);
    }
    else
        out = invertArp (cur, rng, perBar(), bars(), grid.selectedBar, isStep() ? stepRows() - 1 : lineRows() - 1);
    proc.setPatternN (section, viewed(), out);
    grid.refresh();
    if (onMessage) onMessage (juce::String (section == ChordSection ? "Chords re-voiced with random inversions from the first chord"
                                                                    : "Inverted from bar 1") + barText (grid.selectedBar));
}

void SectionPanel::vary()
{
    auto st = proc.buildSettings();
    auto cur = proc.getPatternN (section, viewed());
    if (cur.empty()) { if (onMessage) onMessage ("Nothing to vary - load a preset or draw some notes first"); return; }
    Pattern out = section == ChordSection ? varyChords (cur, rng, perBar(), bars(), grid.selectedBar, 13, st.scale)
                                          : varyArp (cur, rng, perBar(), bars(), grid.selectedBar, isStep() ? stepRows() - 1 : lineRows() - 1);
    proc.setPatternN (section, viewed(), out);
    grid.refresh();
    if (onMessage) onMessage ("Variation" + barText (grid.selectedBar));
}

static juce::String clockText (double seconds)
{
    seconds = juce::jmax (0.0, seconds);
    int m = (int) (seconds / 60.0);
    double s = seconds - m * 60.0;
    return juce::String (m) + ":" + juce::String (s, 1).paddedLeft ('0', 4);
}

void SectionPanel::refresh()
{
    grid.refresh();
    syncSoundBox();
    patternSquares.refresh();
    if (! inButtons.isEmpty())
    {
        // v12: dim the song patterns past the song's length; mark the one playing now
        const auto st = proc.buildSettings();
        const int len = st.songLength();
        const int part = proc.engine.getPlayStep (section) >= 0 ? proc.engine.getPlayingPart (section) : -1;
        if (len != shownSongLen || part != shownPart)
        {
            shownSongLen = len; shownPart = part;
            for (int k = 0; k < inButtons.size(); ++k)
            {
                inButtons[k]->setAlpha (k < len ? 1.0f : 0.35f);
                if (k == part) { inButtons[k]->setColour (juce::TextButton::textColourOnId, juce::Colours::white);
                                 inButtons[k]->setColour (juce::TextButton::textColourOffId, accent()); }
                else { inButtons[k]->removeColour (juce::TextButton::textColourOnId); inButtons[k]->removeColour (juce::TextButton::textColourOffId); }
            }
        }
    }
    {
        const bool v = proc.getPatternVar (section, viewed());
        if (varLoopButton.getToggleState() != v) varLoopButton.setToggleState (v, juce::dontSendNotification);
        if (! orderEditor.hasKeyboardFocus (true))
        {
            auto ot = proc.getOrderText (section);
            if (orderEditor.getText() != ot) orderEditor.setText (ot, false);
        }
    }
    if (section == RecordSection)
    {
        const double bpm = juce::jmax (1.0, proc.getCurrentBpm());
        const double pos = proc.engine.getRecordPositionQ(), len = proc.engine.getRecordLengthQ();
        auto txt = clockText (juce::jmax (0.0, pos) * 60.0 / bpm) + " / " + clockText (len * 60.0 / bpm);
        if (timerLabel.getText() != txt) timerLabel.setText (txt, juce::dontSendNotification);
        auto st = proc.engine.getRecState();
        recButton.setButtonText (st == Engine::RecState::Idle ? "REC" : st == Engine::RecState::Armed ? "ARMED" : "STOP");
        recButton.setToggleState (st != Engine::RecState::Idle, juce::dontSendNotification);
        if (lastRecState == Engine::RecState::Recording && st == Engine::RecState::Idle) grid.fitRecordView();
        lastRecState = st;
    }
}

void SectionPanel::paint (juce::Graphics& g)
{
    auto* lf = dynamic_cast<ChordpeggioLookAndFeel*> (&getLookAndFeel());
    auto& t = lf != nullptr ? lf->getTheme() : getThemes().front();
    auto r = getLocalBounds().toFloat().reduced (2.0f);
    const float headerH = section == RecordSection ? 32.0f : 58.0f;
    g.setColour (t.panel);
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (t.panelHeader);
    g.fillRoundedRectangle (r.withHeight (headerH), 8.0f);
    g.fillRect (r.withHeight (headerH / 2).withY (r.getY() + headerH / 2));
    g.setColour (accent());
    g.fillRoundedRectangle (r.getX(), r.getY() + 6, 4.0f, r.getHeight() - 12, 2.0f);
    g.setColour (t.line);
    g.drawRoundedRectangle (r, 8.0f, 1.0f);
}

void SectionPanel::resized()
{
    auto r = getLocalBounds().reduced (8, 4);
    const bool rec = section == RecordSection;
    auto header = r.removeFromTop (rec ? 28 : 26).reduced (0, 2);
    auto header2 = rec ? juce::Rectangle<int>() : r.removeFromTop (26).reduced (0, 2);
    r.removeFromTop (5);

    auto place = [] (juce::Rectangle<int>& row, juce::Component& c, int width) { c.setBounds (row.removeFromLeft (width)); row.removeFromLeft (4); };
    auto placeR = [] (juce::Rectangle<int>& row, juce::Component& c, int width) { c.setBounds (row.removeFromRight (width)); row.removeFromRight (4); };

    if (! rec)
    {
        // row 1: name, preset, (rhythm), sound, dice, Gen, Invert, Vary
        place (header, enableButton, 80);
        placeR (header, varyButton, 44);
        placeR (header, invertButton, 52);
        placeR (header, generateButton, 40);
        placeR (header, diceButton, 28);
        const int avail = header.getWidth();
        if (section == ChordSection)
        {
            place (header, presetBox, (int) (avail * 0.42f));
            place (header, rhythmBox, (int) (avail * 0.25f));
        }
        else
            place (header, presetBox, (int) (avail * 0.56f));
        soundBox.setBounds (header);
        // row 2: M, S, paint, (notes), edit sound ... clear, import, export, drag
        place (header2, muteButton, 24);
        place (header2, soloButton, 24);
        header2.removeFromLeft (4);
        place (header2, paintButton, 60);
        if (section == ChordSection) place (header2, notesButton, 64);
        place (header2, editSoundButton, 42);
        header2.removeFromLeft (4);
        place (header2, patternSquares, kMaxPatterns * 17 + (kMaxPatterns - 1) * 2);
        place (header2, varLoopButton, 46);
        place (header2, orderLabel, 34);
        place (header2, orderEditor, 64);
        placeR (header2, dragButton, 46);
        placeR (header2, exportButton, 56);
        placeR (header2, importButton, 56);
        placeR (header2, clearButton, 48);
        behaviorBox.setBounds (header2.removeFromLeft (juce::jmin (150, header2.getWidth())));
        {
            // row 3: Rhythm [type]  Harmony [type] ... Plays in 1 2 3 4 5 6
            auto row3 = r.removeFromTop (24).reduced (0, 1);
            r.removeFromTop (4);
            for (int k = kMaxPatterns - 1; k >= 0; --k) { inButtons[k]->setBounds (row3.removeFromRight (22)); row3.removeFromRight (2); }
            playsInLabel.setBounds (row3.removeFromRight (54));
            row3.removeFromRight (8);
            if (hasShaping())
            {
                const int w = juce::jmax (60, juce::jmin (200, (row3.getWidth() - 72 - 76 - 16) / 2));
                place (row3, rhyButton, 72);
                place (row3, rhyTypeBox, w);
                row3.removeFromLeft (8);
                place (row3, harmButton, 76);
                place (row3, harmTypeBox, w);
            }
        }
    }
    else
    {
        place (header, enableButton, 90);
        place (header, muteButton, 24);
        place (header, soloButton, 24);
        header.removeFromLeft (4);
        place (header, recButton, 70);
        place (header, timerLabel, 124);
        place (header, quantizeButton, 82);
        place (header, overdubButton, 78);
        place (header, fitButton, 40);
        place (header, paintButton, 60);
        place (header, patternSquares, kMaxPatterns * 17 + (kMaxPatterns - 1) * 2);
        place (header, varLoopButton, 46);
        place (header, orderLabel, 34);
        place (header, orderEditor, 64);
        place (header, behaviorBox, 150);
        placeR (header, dragButton, 46);
        placeR (header, exportButton, 56);
        placeR (header, importButton, 56);
        placeR (header, clearButton, 48);
        header.removeFromRight (6);
        placeR (header, editSoundButton, 42);
        soundBox.setBounds (header.removeFromRight (juce::jmin (220, header.getWidth())));
    }

    // left column: combos, then knobs
    auto left = r.removeFromLeft (juce::jlimit (250, 400, getWidth() * 37 / 100));
    r.removeFromLeft (8);
    grid.setBounds (r);

    auto comboRow = [&] (juce::Label& l1, juce::ComboBox& b1, juce::Label* l2, juce::ComboBox* b2)
    {
        auto row = left.removeFromTop (22);
        left.removeFromTop (3);
        auto half = b2 != nullptr ? row.removeFromLeft (row.getWidth() / 2 - 2) : row;
        l1.setBounds (half.removeFromLeft (44)); b1.setBounds (half);
        if (b2 != nullptr) { row.removeFromLeft (4); l2->setBounds (row.removeFromLeft (44)); b2->setBounds (row); }
    };
    if (rec)
    {
        comboRow (rateLabel, rateBox, &extraLabel1, &extraBox1);
    }
    else
    {
        comboRow (rateLabel, rateBox, &lenLabel, &lenBox);
        if (section == ChordSection || section == BassSection) comboRow (extraLabel1, extraBox1, &extraLabel2, &extraBox2);
        else if (section != DrumsSection) comboRow (extraLabel1, extraBox1, nullptr, nullptr);
        if (section == ChordSection) comboRow (extraLabel3, extraBox3, nullptr, nullptr);
    }
    left.removeFromTop (2);

    const int n = knobs.size();
    const int rows = left.getHeight() >= 210 ? 3 : left.getHeight() >= 112 ? 2 : 1;
    const int perRow = (n + rows - 1) / rows;
    const int kw = left.getWidth() / juce::jmax (1, perRow);
    const int kh = left.getHeight() / rows;
    for (int i = 0; i < n; ++i)
    {
        int row = i / perRow, col = i % perRow;
        knobs[i]->setBounds (left.getX() + col * kw, left.getY() + row * kh, kw, kh);
    }
}
