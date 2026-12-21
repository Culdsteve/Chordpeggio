#include "PluginEditor.h"
#include "SynthPanel.h"
#include "FactoryPresets.h"
#include "../Engine/HybridSynth.h"

using namespace cp;

namespace
{
/** Simple window that hosts a component and deletes itself through a callback. */
class ToolWindow : public juce::DocumentWindow
{
public:
    ToolWindow (const juce::String& name, juce::Colour bg, juce::Component* content, std::function<void()> onClose)
        : DocumentWindow (name, bg, DocumentWindow::closeButton | DocumentWindow::minimiseButton), closeFn (std::move (onClose))
    {
        setUsingNativeTitleBar (true);
        setContentOwned (content, true);
        setResizable (true, false);
        centreWithSize (getWidth(), getHeight());
        setVisible (true);
        toFront (true);   // not always-on-top: scan / error dialogs must be able to appear above it
    }
    void closeButtonPressed() override { if (closeFn) juce::MessageManager::callAsync (closeFn); }
private:
    std::function<void()> closeFn;
};
}

// ---------------------------------------------------------------------------
// Audio exports render on this thread: the message thread (UI) and the audio thread keep running.
class ChordpeggioEditor::ExportThread : public juce::Thread
{
public:
    ExportThread (std::vector<std::unique_ptr<ChordpeggioProcessor::AudioJob>> j, std::function<void (int, juce::String)> done)
        : juce::Thread ("Chordpeggio export"), jobs (std::move (j)), onDone (std::move (done)) {}
    void run() override
    {
        int written = 0;
        juce::String error;
        for (auto& j : jobs)
        {
            if (threadShouldExit()) break;
            juce::String err;
            if (j->run (err).existsAsFile()) ++written;
            else if (error.isEmpty()) error = err;
        }
        jobs.clear();   // offline plug-in copies go away here, off the message thread's critical path
        auto fn = onDone;
        juce::MessageManager::callAsync ([fn, written, error] { fn (written, error); });
    }
private:
    std::vector<std::unique_ptr<ChordpeggioProcessor::AudioJob>> jobs;
    std::function<void (int, juce::String)> onDone;
};

ChordpeggioEditor::ChordpeggioEditor (ChordpeggioProcessor& p)
    : AudioProcessorEditor (&p), proc (p),
      keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&lnf);
    auto& st = proc.apvts;

    logo.setText ("CHORDPEGGIO", juce::dontSendNotification);
    logo.setFont (juce::Font (juce::FontOptions (22.0f, juce::Font::bold)));
    addAndMakeVisible (logo);

    auto toggle = [&] (juce::ToggleButton& b, const juce::String& id, const juce::String& tip)
    {
        b.setTooltip (tip);
        buttonAtts.push_back (std::make_unique<BA> (st, id, b));
        addAndMakeVisible (b);
    };
    toggle (playButton, "play", "Preview: plays the sequence on the key's root chord without a keyboard");
    toggle (lockButton, "scaleLock", "Lock to scale: incoming notes snap to the key/scale, chords stay in key");
    toggle (syncButton, "sync", "Follow the host tempo (off = use the BPM box)");
    toggle (latchButton, "latch", "Keep playing after you release the keys");
    toggle (soundButton, "sound", "Turn audio on/off (off = MIDI out only)");
    // these never take keyboard focus: Enter / Space closing a save dialog must not toggle PLAY
    for (auto* b : { &playButton, &lockButton, &syncButton, &latchButton, &soundButton }) b->setWantsKeyboardFocus (false);

    auto combo = [&] (juce::ComboBox& b, juce::Label& l, const juce::String& id, const juce::String& text, const juce::String& tip)
    {
        if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (st.getParameter (id))) b.addItemList (c->choices, 1);
        comboAtts.push_back (std::make_unique<CA> (st, id, b));
        b.setTooltip (tip);
        l.setText (text, juce::dontSendNotification);
        l.setJustificationType (juce::Justification::centredRight);
        addAndMakeVisible (b);
        addAndMakeVisible (l);
    };
    combo (keyBox, keyLabel, "key", "Key", "Key root");
    combo (scaleBox, scaleLabel, "scale", "Scale", "Scale used for chords, Scale Steps arps and scale lock");
    combo (denBox, tsLabel, "tsDen", "Time", "Time signature denominator");
    combo (thruSrcBox, thruLabel, "thruSrc", "Thru",
           "Thru source: the section that plays THROUGH the Thru target. It goes silent and the target plays its notes "
           "(Chord Thru Arp: the arp steps through the chord notes; Melody Thru Arp: the arp plays the melody's notes; "
           "Melody Thru Chord: the chords harmonize the melody). All: every section plays through the target");
    combo (thruBox, thruLabel, "thru", "Thru",
           "Thru target: the section(s) that take their notes from the Thru source. Off: every section plays its own notes. "
           "All: every other section takes them");
    thruLabel.setText ("Thru", juce::dontSendNotification);
    thruLabel.setJustificationType (juce::Justification::centred);
    combo (followTgtBox, followLabel, "followTgt", "Follow",
           "Follower: the section that follows (All = every other section). Melody + Follow Chord: the melody follows the chords");
    combo (followBox, followLabel, "followSrc", "Follow",
           "Follow: the section the follower(s) follow. Off by default");
    followLabel.setText ("Follow", juce::dontSendNotification);
    followLabel.setJustificationType (juce::Justification::centred);
    combo (followModeBox, followLabel, "followMode", "Follow",
           "Rhythm: the others play only when the leader plays a note (their own notes, the leader's timing). "
           "Harmony: the others move to the leader's notes (transposed within the scale). Both: rhythm and harmony");

    auto incDec = [&] (juce::Slider& s, const juce::String& id, const juce::String& tip, juce::Slider::SliderStyle style)
    {
        s.setSliderStyle (style);
        s.setTextBoxStyle (style == juce::Slider::LinearBar ? juce::Slider::TextBoxLeft : juce::Slider::TextBoxLeft, false, 34, 22);
        s.setTooltip (tip);
        sliderAtts.push_back (std::make_unique<SA> (st, id, s));
        addAndMakeVisible (s);
    };
    incDec (numSlider, "tsNum", "Time signature numerator (beats per bar)", juce::Slider::IncDecButtons);
    incDec (octaveSlider, "gOctave", "Octave: moves everything (but the drums) up or down by octaves, for playing and for every export",
            juce::Slider::IncDecButtons);
    octaveLabel.setText ("Oct", juce::dontSendNotification);
    octaveLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (octaveLabel);
    incDec (outChSlider, "outCh", "MIDI output channel", juce::Slider::IncDecButtons);
    incDec (bpmSlider, "bpm", "Internal tempo (used when Host sync is off or there is no host tempo)", juce::Slider::LinearBar);
    bpmSlider.setNumDecimalPlacesToDisplay (1);
    bpmSlider.setColour (juce::Slider::trackColourId, lnf.getTheme().control.brighter (0.2f));
    bpmLabel.setText ("BPM", juce::dontSendNotification);
    bpmLabel.setJustificationType (juce::Justification::centredRight);
    outLabel.setText ("Out Ch", juce::dontSendNotification);
    outLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (bpmLabel);
    addAndMakeVisible (outLabel);

    retrigButton.setTooltip ("What happens when you press keys again: Restart from step 1, Continue where it left off, or lock to the Host timeline");
    retrigButton.onClick = [this]
    {
        if (auto* prm = proc.apvts.getParameter ("retrig"))
        {
            int cur = (int) proc.apvts.getRawParameterValue ("retrig")->load();
            prm->setValueNotifyingHost (prm->convertTo0to1 ((float) ((cur + 1) % 3)));
        }
    };
    addAndMakeVisible (retrigButton);

    panicButton.setTooltip ("MIDI panic: stop all notes on all channels");
    panicButton.onClick = [this] { proc.engine.requestPanic(); proc.keyboardState.allNotesOff (0); showMessage ("All notes off"); };
    addAndMakeVisible (panicButton);

    maximizeButton.setTooltip ("Maximize / restore the window");
    maximizeButton.onClick = [this] { toggleMaximize(); };
    addAndMakeVisible (maximizeButton);

    int tid = 1;
    for (auto& t : getThemes()) themeBox.addItem (t.name, tid++);
    themeBox.setTooltip ("Colour theme");
    themeBox.onChange = [this] { applyTheme (themeBox.getSelectedItemIndex()); };
    themeLabel.setText ("Theme", juce::dontSendNotification);
    themeLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (themeBox);
    addAndMakeVisible (themeLabel);

    // ---- instrument bar
    instrumentLabel.setText ("Shared", juce::dontSendNotification);
    addAndMakeVisible (instrumentLabel);
    instrumentBox.setTooltip ("Shared VST: one VST3 for every section without a VST of its own. A section's own sound menu "
                              "changes only that section: its own VST, a built-in sound, or back to this shared VST.");
    instrumentBox.onChange = [this] { instrumentChosen(); };
    addAndMakeVisible (instrumentBox);

    scanButton.setTooltip ("Scan your system for VST3 instruments");
    scanButton.onClick = [this] { openScanner(); };
    addAndMakeVisible (scanButton);

    editInstrumentButton.setTooltip ("Open the synth / VST editor");
    editInstrumentButton.onClick = [this] { openInstrumentEditor(); };
    addAndMakeVisible (editInstrumentButton);

    int sid = 1;
    {
        juce::String cat;
        for (auto& sp : synthPresets())
        {
            if (cat != sp.category) { cat = sp.category; synthPresetBox.addSectionHeading (cat); }
            synthPresetBox.addItem (sp.name, sid++);
        }
    }
    synthPresetBox.setTooltip ("Sets the built-in sound of every section that has no VST of its own (sections with their own VST keep it)");
    synthPresetBox.setTextWhenNothingSelected ("Sound for all...");
    synthPresetBox.onChange = [this]
    {
        int i = synthPresetBox.getSelectedId() - 1;
        if (i < 0 || i >= (int) synthPresets().size()) return;
        // v8: sections with their own VST keep it; only the others get the new built-in sound
        closeInstrumentWindows();
        proc.instrument.unload();
        rebuildInstrumentBox();
        int kept = 0;
        for (int sec = 0; sec < NumSections; ++sec)
        {
            if (sec == DrumsSection) continue;   // drums keep their kit
            if (proc.sectionInstrument (sec).isLoaded()) { ++kept; continue; }
            proc.setSectionWantsShared (sec, false);
            proc.setSectionSynthByName (sec, synthPresets()[(size_t) i].name);   // v13: modal bells & plucks
        }
        proc.synthPresetName = proc.preferredSound (synthPresets()[(size_t) i].name);
        for (auto& sp : sections) if (sp) sp->rebuildSoundBox();
        showMessage (juce::String ("Synth: ") + synthPresets()[(size_t) i].name
                     + (kept > 0 ? "  (" + juce::String (kept) + " section(s) with their own VST kept it)" : juce::String()));
    };
    addAndMakeVisible (synthPresetBox);

    templateBox.setTooltip ("Sound templates: the shared VST, every section's own VST with its current preset, and the built-in sounds");
    templateBox.setTextWhenNothingSelected ("Templates...");
    templateBox.onChange = [this]
    {
        auto name = templateBox.getText();
        if (templateBox.getSelectedId() <= 0 || name.isEmpty()) return;
        closeInstrumentWindows();
        juce::String err;
        if (proc.loadTemplate (name, err)) showMessage ("Loaded template " + name);
        else showMessage ("Template error: " + err);
        rebuildInstrumentBox();
    };
    addAndMakeVisible (templateBox);

    saveTemplateButton.setTooltip ("Save every section's sound (VSTs with their presets, built-in sounds) as a template");
    saveTemplateButton.onClick = [this]
    {
        auto* aw = new juce::AlertWindow ("Save Instrument Template", "Name for this template:", juce::MessageBoxIconType::NoIcon, this);
        // default name: the loaded VST, or the last synth preset chosen
        aw->addTextEditor ("name", juce::File::createLegalFileName (proc.instrument.isLoaded() ? proc.instrument.getName()
                                                                                              : proc.synthPresetName.trimCharactersAtEnd ("*")));
        aw->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
        aw->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        aw->enterModalState (true, juce::ModalCallbackFunction::create ([this, aw] (int r)
        {
            auto name = aw->getTextEditorContents ("name").trim();
            if (r == 1 && name.isNotEmpty())
            {
                proc.stopPlayback();   // v7: saving and exporting stop playback
                showMessage (proc.saveTemplate (name) ? "Saved template " + name : "Could not save template");
                rebuildTemplateBox();
            }
        }), true);
    };
    addAndMakeVisible (saveTemplateButton);

    presetLabel.setText ("Preset", juce::dontSendNotification);
    addAndMakeVisible (presetLabel);
    presetBox.setTooltip ("Factory and user presets");
    presetBox.setTextWhenNothingSelected ("Presets...");
    presetBox.onChange = [this]
    {
        int id = presetBox.getSelectedId();
        if (id <= 0) return;
        if (id < 1000)
        {
            auto& fp = getFactoryPresets()[(size_t) (id - 1)];
            closeInstrumentWindows();
            fp.apply (proc);   // keeps PLAY / LATCH as they are
            proc.styleName = fp.name.containsChar ('-') ? fp.name.upToFirstOccurrenceOf (" - ", false, false).trim() : fp.name;
            styleEditor.setText (proc.styleName, juce::dontSendNotification);
            showMessage ("Preset: " + fp.name);
        }
        else
        {
            auto f = proc.getUserFolder ("Presets").getChildFile (presetBox.getText() + ".cpgpreset");
            closeInstrumentWindows();
            showMessage (proc.loadPresetFile (f) ? "Loaded " + f.getFileName() : "Could not load preset");
            styleEditor.setText (proc.styleName, juce::dontSendNotification);
        }
        rebuildInstrumentBox();
    };
    addAndMakeVisible (presetBox);

    savePresetButton.setTooltip ("Save everything (patterns, settings, instrument) as a preset file");
    savePresetButton.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Save Preset", proc.getUserFolder ("Presets").getChildFile (proc.suggestedFileName() + ".cpgpreset"), "*.cpgpreset");
        proc.stopPlayback();   // v7: saving and exporting stop playback
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting, [this] (const juce::FileChooser& fc)
        {
            auto f = fc.getResult();
            if (f == juce::File()) return;
            f = f.withFileExtension ("cpgpreset");
            showMessage (proc.savePresetFile (f) ? "Saved " + f.getFullPathName() : "Could not save preset");
            rebuildPresetBox();
        });
    };
    addAndMakeVisible (savePresetButton);

    loadPresetButton.setTooltip ("Load a preset file");
    loadPresetButton.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Load Preset", proc.getUserFolder ("Presets"), "*.cpgpreset");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc)
        {
            auto f = fc.getResult();
            if (! f.existsAsFile()) return;
            closeInstrumentWindows();
            showMessage (proc.loadPresetFile (f) ? "Loaded " + f.getFileName() : "Not a Chordpeggio preset");
            styleEditor.setText (proc.styleName, juce::dontSendNotification);
            rebuildInstrumentBox();
        });
    };
    addAndMakeVisible (loadPresetButton);

    exportAudioButton.setTooltip ("Render the Record clip (or the current sequence) to MP3 or WAV");
    exportAudioButton.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Export Audio", proc.getUserFolder ("Exports").getChildFile (proc.suggestedFileName() + ".mp3"), "*.mp3;*.wav");
        proc.stopPlayback();   // v7: saving and exporting stop playback
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting, [this] (const juce::FileChooser& fc)
        {
            auto f = fc.getResult();
            if (f == juce::File()) return;
            if (! f.hasFileExtension ("mp3;wav")) f = f.withFileExtension ("mp3");
            std::vector<std::unique_ptr<ChordpeggioProcessor::AudioJob>> jobs;
            jobs.push_back (proc.prepareAudioJob (f));
            runExportJobs (std::move (jobs), 0, "Exported", f);
        });
    };
    addAndMakeVisible (exportAudioButton);

    exportSongButton.setTooltip ("Export ONE MIDI file with a named track per section (Melody, Arp, Chord, Bass), "
                                 "each on its section's MIDI channel - like a song. Uses the Record take if Record playback is on");
    exportSongButton.onClick = [this] { exportSongMidi(); };
    addAndMakeVisible (exportSongButton);
    exportStemsButton.setTooltip ("Export each section as its own MIDI file (and WAV audio) into a folder: stems");
    exportStemsButton.onClick = [this] { exportStems(); };
    addAndMakeVisible (exportStemsButton);

    // ---- undo / redo, bars for every section
    undoButton.setTooltip ("Undo (Ctrl+Z)");
    redoButton.setTooltip ("Redo (Ctrl+Y or Ctrl+Shift+Z)");
    undoButton.onClick = [this] { doUndo (false); };
    redoButton.onClick = [this] { doUndo (true); };
    addAndMakeVisible (undoButton);
    addAndMakeVisible (redoButton);
    barsLabel.setText ("Bars", juce::dontSendNotification);
    barsLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (barsLabel);
    barsMinusButton.setTooltip ("Remove the last bar from every section");
    barsPlusButton.setTooltip ("Add a bar to every section (the new bar repeats the loop, so nothing changes until you edit it). Up to 16 bars");
    barsMinusButton.onClick = [this] { proc.changeAllBars (-1); for (auto& sp : sections) sp->refresh(); showMessage ("Removed a bar from every section"); };
    barsPlusButton.onClick = [this] { proc.changeAllBars (1); for (auto& sp : sections) sp->refresh(); showMessage ("Added a bar to every section"); };
    addAndMakeVisible (barsMinusButton);
    addAndMakeVisible (barsPlusButton);

    // ---- file-name style + the big die
    styleLabel.setText ("Style", juce::dontSendNotification);
    styleLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (styleLabel);
    styleEditor.setText (proc.styleName, juce::dontSendNotification);
    styleEditor.setTooltip ("Style name used for file names: saved presets, MIDI and audio exports are named \"Style - Key Scale - BPM\"");
    styleEditor.onTextChange = [this] { proc.styleName = styleEditor.getText().trim(); };
    addAndMakeVisible (styleEditor);

    rollAllButton.setTooltip ("Roll every die at once: random key, tempo, progression, melody, arp, bass and sounds");
    rollAllButton.onClick = [this]
    {
        closeInstrumentWindows();
        for (auto& sp : sections) if (sp) sp->grid.setSelectedBar (-1);
        auto text = randomizeAll (proc, rng);
        rebuildInstrumentBox();
        for (auto& sp : sections) if (sp) sp->refresh();
        showMessage (text);
    };
    addAndMakeVisible (rollAllButton);
    {
        auto names = diceStyleNames();
        for (int i = 0; i < names.size(); ++i) diceStyleBox.addItem (i == 0 ? juce::String ("Style: Random") : "Style: " + names[i], i + 1);
    }
    diceStyleBox.setTooltip ("The dice's style: ROLL ALL and each track's die roll melodies, arps, chords, bass, drums, sounds and tempo "
                             "in this style (Undead, Dungeon FX, Monster Lair, Royal Court, Battle, Relaxing Ambient...). Random = any style");
    comboAtts.push_back (std::make_unique<CA> (st, "diceStyle", diceStyleBox));
    addAndMakeVisible (diceStyleBox);
    modalButton.setTooltip ("Bells, plucked strings (harp, lute, dulcimer, harpsichord, pizzicato), mallets and bright percussion play on "
                            "the modal synth. Presets, the dice and the sound menus pick the modal version. Off = the older sounds");
    buttonAtts.push_back (std::make_unique<BA> (st, "preferModal", modalButton));
    modalButton.setWantsKeyboardFocus (false);
    addAndMakeVisible (modalButton);

    // ---- v12: song patterns and arrangements
    songButton.setTooltip ("Song patterns: every track moves to its next pattern together (once per song pattern, as long as the "
                           "longest track's loop), like patterns in a song. Off = each track moves on at the end of its own loop");
    buttonAtts.push_back (std::make_unique<BA> (st, "songSync", songButton));
    songButton.setWantsKeyboardFocus (false);
    addAndMakeVisible (songButton);
    songLenLabel.setText ("Length", juce::dontSendNotification);
    songLenLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (songLenLabel);
    songLenBox.addItem ("Auto", 1);
    for (int k = 1; k <= kMaxPatterns; ++k) songLenBox.addItem (juce::String (k) + (k == 1 ? " pattern" : " patterns"), k + 1);
    songLenBox.setTooltip ("Song length in patterns. The \"Plays in\" buttons 1-6 on each track say which of them the track plays in. "
                           "Auto = the most patterns any track has");
    comboAtts.push_back (std::make_unique<CA> (st, "songParts", songLenBox));
    addAndMakeVisible (songLenBox);
    arrangeButton.setTooltip ("Arrangements: which song patterns each track plays in, so tracks come in and drop out as the song "
                              "builds (intro, verse, chorus, ending...). Same as muting and unmuting a track at the right moment");
    arrangeButton.onClick = [this]
    {
        juce::PopupMenu m;
        auto names = arrangementNames();
        for (int i = 0; i < names.size(); ++i) m.addItem (i + 1, names[i]);
        m.addSeparator();
        m.addItem (100, "Give every track 6 patterns (2-6 made from pattern 1)");
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&arrangeButton), [this, names] (int r)
        {
            if (r <= 0) return;
            proc.pushUndoSnapshot();
            if (r == 100) { giveSixPatterns (proc); showMessage ("Every track has 6 patterns now: 2-6 are made from pattern 1 until you edit them"); }
            else { applyArrangement (proc, r - 1); showMessage ("Arrangement: " + names[r - 1] + " (6 song patterns; see each track's Plays in buttons)"); }
            proc.pushUndoSnapshot();
            for (auto& sp : sections) if (sp) sp->refresh();
        });
    };
    addAndMakeVisible (arrangeButton);

    // ---- sections, keyboard, status
    for (int s = 0; s < NumSections; ++s)
    {
        sections[s] = std::make_unique<SectionPanel> (proc, s);
        sections[s]->onMessage = [this] (const juce::String& m) { showMessage (m); };
        sections[s]->onSoundChanged = [this] { rebuildInstrumentBox(); };
        sections[s]->onEditSound = [this] (int sec) { openSectionSoundEditor (sec); };
        sections[s]->onBeforeVstChange = [this] (int sec) { closeSectionWindow (sec); };
        addAndMakeVisible (*sections[s]);
    }
    mixer = std::make_unique<MixerPanel> (proc);
    mixer->onMessage = [this] (const juce::String& m) { showMessage (m); };
    addChildComponent (*mixer);
    fxPanel = std::make_unique<FxPanel> (proc);
    fxPanel->onMessage = [this] (const juce::String& m) { showMessage (m); };
    addChildComponent (*fxPanel);
    for (auto* b : { &padsTab, &recordTab, &mixerTab, &fxTab })
    {
        b->setClickingTogglesState (false);
        addAndMakeVisible (b);
    }
    padsTab.setTooltip ("Counter (counter melody) and Drums sequencers");
    recordTab.setTooltip ("Record: capture and play back what you play (a tab of its own, with room for the piano roll)");
    mixerTab.setTooltip ("Mixer: section volumes, pan, mute / solo and the master bus (EQ, compressor, limiter)");
    padsTab.onClick = [this] { showBottomTab (0); };
    recordTab.onClick = [this] { showBottomTab (1); };
    mixerTab.onClick = [this] { showBottomTab (2); };
    fxTab.setTooltip ("FX: each track's sound (built-in synth or SoundFont instrument) and its EQ, Unison, Chorus, Delay and Reverb");
    fxTab.onClick = [this] { showBottomTab (3); };
    keyboard.setAvailableRange (36, 96);
    keyboard.setLowestVisibleKey (36);
    addAndMakeVisible (keyboard);
    status.setText ("Hold a chord (or press PLAY) to hear the sequence.", juce::dontSendNotification);
    addAndMakeVisible (status);

    proc.instrument.knownPlugins.addChangeListener (this);
    rebuildInstrumentBox();
    rebuildTemplateBox();
    rebuildPresetBox();
    applyTheme (proc.themeIndex);

    setResizable (true, true);
    setResizeLimits (1300, 860, 4096, 2400);
    setSize (proc.editorWidth, proc.editorHeight);
    showBottomTab (juce::jlimit (0, 3, proc.bottomTab));
    proc.pushUndoSnapshot();
    setWantsKeyboardFocus (true);
    startTimerHz (30);
}

ChordpeggioEditor::~ChordpeggioEditor()
{
    proc.captureUndoIfChanged();
    proc.saveLastSession();
    proc.instrument.knownPlugins.removeChangeListener (this);
    if (exportThread != nullptr) exportThread->stopThread (60000);   // let a render finish writing its file
    exportThread.reset();
    closeInstrumentWindows();
    for (int i = 0; i < NumSections; ++i) closeSectionWindow (i);
    scannerWindow.reset();
    setLookAndFeel (nullptr);
}

void ChordpeggioEditor::applyTheme (int index)
{
    index = juce::jlimit (0, (int) getThemes().size() - 1, index);
    proc.themeIndex = index;
    lnf.setTheme (getThemes()[(size_t) index]);
    themeBox.setSelectedItemIndex (index, juce::dontSendNotification);
    auto& t = lnf.getTheme();
    logo.setColour (juce::Label::textColourId, t.arp);
    rollAllButton.setAccent (t.record);
    for (auto* b : { &playButton, &lockButton, &syncButton, &latchButton, &soundButton })
        b->setColour (juce::ToggleButton::tickColourId, t.arp);
    status.setColour (juce::Label::textColourId, t.textDim);
    bpmSlider.setColour (juce::Slider::trackColourId, t.control.brighter (0.25f));
    keyboard.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, t.arp.withAlpha (0.7f));
    // white keys stay light and black keys dark on both dark and light (parchment) themes
    const bool lightTheme = t.background.getPerceivedBrightness() > 0.5f;
    keyboard.setColour (juce::MidiKeyboardComponent::whiteNoteColourId, lightTheme ? juce::Colour (0xfffffaf0) : t.text.interpolatedWith (t.panel, 0.08f));
    keyboard.setColour (juce::MidiKeyboardComponent::blackNoteColourId, lightTheme ? t.text : t.background);
    keyboard.setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId, t.line);
    for (auto& s : sections) if (s) s->themeChanged();
    sendLookAndFeelChange();
    if (mixer) mixer->themeChanged();
    if (fxPanel) fxPanel->themeChanged();
    for (auto* b : { &padsTab, &recordTab, &mixerTab, &fxTab }) b->setColour (juce::TextButton::buttonOnColourId, t.record);
    repaint();
}

void ChordpeggioEditor::showMessage (const juce::String& m)
{
    status.setText (m, juce::dontSendNotification);
    statusTicks = 30 * 8;
}

void ChordpeggioEditor::rebuildInstrumentBox()
{
    instrumentList = proc.instrument.getInstruments();
    instrumentBox.clear (juce::dontSendNotification);
    instrumentBox.addItem ("Hybrid Synth (built-in)", 1);
    if (! instrumentList.isEmpty()) instrumentBox.addSeparator();
    for (int i = 0; i < instrumentList.size(); ++i)
        instrumentBox.addItem (instrumentList[i].name + "  (" + instrumentList[i].manufacturerName + ")", 100 + i);

    int sel = 1;
    if (proc.instrument.isLoaded())
    {
        sel = 0;
        auto& cur = proc.instrument.getDescription();
        for (int i = 0; i < instrumentList.size(); ++i)
            if (instrumentList[i].isDuplicateOf (cur)) sel = 100 + i;
        if (sel == 0) { instrumentBox.addItem (cur.name, 99); sel = 99; }
    }
    instrumentBox.setSelectedId (sel, juce::dontSendNotification);
    editInstrumentButton.setButtonText (proc.instrument.isLoaded() ? "Edit VST" : "Edit Synth");
    synthPresetBox.setEnabled (true);
    int idx = 0;
    synthPresetBox.setSelectedId (0, juce::dontSendNotification);
    for (auto& sp : synthPresets())
    {
        ++idx;
        if (! proc.instrument.isLoaded() && proc.synthPresetName == sp.name) synthPresetBox.setSelectedId (idx, juce::dontSendNotification);
    }
}

void ChordpeggioEditor::rebuildTemplateBox()
{
    templateBox.clear (juce::dontSendNotification);
    auto names = proc.getTemplateNames();
    for (int i = 0; i < names.size(); ++i) templateBox.addItem (names[i], i + 1);
    if (names.isEmpty()) templateBox.addItem ("(no templates yet)", -1);
    templateBox.setSelectedId (0, juce::dontSendNotification);
}

void ChordpeggioEditor::rebuildPresetBox()
{
    presetBox.clear (juce::dontSendNotification);
    auto& all = getFactoryPresets();
    juce::StringArray groups, groupOf;
    for (auto& fp : all)
    {
        auto prefix = fp.name.upToFirstOccurrenceOf (" - ", false, false);
        juce::String g = ! fp.name.contains (" - ") ? "Factory - Scenes"
                       : prefix == "Orchestra" ? "Full Orchestra (Counter + Drums, Patterns, Behavior)"
                       : prefix == "Ensemble" ? "Ensemble (Counter melodies, Chord Styles, Thru / Follow, Octave)"
                       : prefix == "Band" ? "Full Band (Melody + Arp + Chord + Bass)"
                       : prefix == "Royal" ? "Royal Court"
                       : prefix == "Battle" ? "Battle"
                       : (prefix == "Drums" || prefix == "Percussion") ? "Battle Drums & Percussion"
                       : prefix == "Dungeon" ? "Dungeon"
                       : prefix == "Undead" ? "Undead & Haunted"
                       : prefix == "Monster" ? "Monster Lairs"
                       : prefix == "Treasure" ? "Treasure"
                       : (prefix == "Cutscene" || prefix == "Ambient") ? "Cutscenes & Ambience"
                       : prefix == "Respite" ? "Rest, Respite & Fountains (pad + simple arp)"
                       : prefix == "Monster Intro" ? "Monster Intros"
                       : prefix == "Spooky" ? "Spooky Undead"
                       : prefix == "Fanfare" ? "Royal Fanfares (brass)"
                       : prefix == "Tavern" ? "Tavern"
                       : prefix == "Pre-Battle" ? "Before the Battle (low strings)"
                       : prefix == "Elven" ? "Elven Forest"
                       : prefix == "Baroque" ? "Baroque"
                       : prefix == "Shop" ? "Item, Potion & Weapon Shops"
                       : prefix == "Synth Pad" ? "Synth Pads"
                       : prefix == "Fantasy Instrument" ? "Fantasy Instruments"
                       : prefix == "Monster FX" ? "Monster & Undead Sound Effects"
                       : prefix == "Magic FX" ? "Magic Sound Effects"
                       : (prefix == "Dungeon FX" || prefix == "Spell FX") ? "Dungeon & Spell Sound Effects"
                       : "Factory - Scenes";
        groups.addIfNotAlreadyThere (g);
        groupOf.add (g);
    }
    // Headings in order of first appearance; each preset keeps id = factory index + 1.
    for (auto& g : groups)
    {
        presetBox.addSectionHeading (g);
        for (int i = 0; i < groupOf.size(); ++i)
            if (groupOf[i] == g) presetBox.addItem (all[(size_t) i].name, i + 1);
    }
    jassert ((int) all.size() < 1000);
    auto files = proc.getUserFolder ("Presets").findChildFiles (juce::File::findFiles, false, "*.cpgpreset");
    if (! files.isEmpty())
    {
        presetBox.addSectionHeading ("User");
        int uid = 1000;
        for (auto& f : files) presetBox.addItem (f.getFileNameWithoutExtension(), uid++);
    }
}

void ChordpeggioEditor::instrumentChosen()
{
    int id = instrumentBox.getSelectedId();
    closeInstrumentWindows();
    if (id == 1)
    {
        proc.instrument.unload();
        showMessage ("Using the built-in Hybrid Synth");
    }
    else if (id >= 100 && id - 100 < instrumentList.size())
    {
        juce::String err;
        auto desc = instrumentList[id - 100];
        if (proc.instrument.load (desc, err))
        {
            // the top bar is the "all sections" control: every section without its own VST plays it
            for (int sec = 0; sec < NumSections; ++sec) proc.setSectionWantsShared (sec, true);
            showMessage ("Loaded " + desc.name + " for every section without its own VST. Pick a sound in a section's "
                         "menu to change only that section.");
        }
        else showMessage ("Could not load " + desc.name + ": " + err);
    }
    rebuildInstrumentBox();
    for (auto& sp : sections) if (sp) sp->rebuildSoundBox();
}

void ChordpeggioEditor::openScanner()
{
    if (scannerWindow != nullptr) { scannerWindow->toFront (true); return; }
    auto deadMans = proc.instrument.getAppDataFolder().getChildFile ("scan-crash.txt");
    auto* list = new juce::PluginListComponent (proc.instrument.formatManager, proc.instrument.knownPlugins,
                                                deadMans, &proc.instrument.getProperties(), true);
    list->setSize (760, 520);
    scannerWindow = std::make_unique<ToolWindow> ("Chordpeggio - VST Scanner", lnf.getTheme().panel, list,
                                                  [this] { scannerWindow.reset(); proc.instrument.saveKnownList(); rebuildInstrumentBox(); });
    showMessage (InstrumentHost::findScannerHelper().existsAsFile()
                     ? "Click 'Options...' > 'Scan for new or updated VST3 plug-ins' (each plug-in is scanned in a separate safe process)"
                     : "Scanner helper (ChordpeggioScanner.exe) not found next to Chordpeggio - scanning in-process. Click 'Options...' > 'Scan...'");
}

void ChordpeggioEditor::openInstrumentEditor()
{
    if (instrumentWindow != nullptr) { instrumentWindow->toFront (true); return; }
    juce::Component* content = nullptr;
    juce::String title;
    if (auto* inst = proc.instrument.getInstance())
    {
        content = inst->createEditorIfNeeded();
        if (content == nullptr) content = new juce::GenericAudioProcessorEditor (*inst);
        title = proc.instrument.getName();
    }
    else
    {
        content = new SynthPanel (proc);
        title = "Hybrid Synth";
    }
    instrumentWindow = std::make_unique<ToolWindow> ("Chordpeggio - " + title, lnf.getTheme().panel, content,
                                                     [this] { instrumentWindow.reset(); });
}

void ChordpeggioEditor::closeInstrumentWindows()
{
    // must happen before the hosted plugin instance is destroyed
    instrumentWindow.reset();
    for (int i = 0; i < NumSections; ++i) closeSectionWindow (i);
}

void ChordpeggioEditor::closeSectionWindow (int section)
{
    if (section >= 0 && section < NumSections) sectionWindows[(size_t) section].reset();
}

void ChordpeggioEditor::openSectionSoundEditor (int section)
{
    auto& slot = proc.sectionInstrument (section);
    if (! slot.isLoaded() && proc.sectionOnSharedVst (section)) { openInstrumentEditor(); return; }   // the shared VST's editor
    if (auto& w = sectionWindows[(size_t) section]; w != nullptr) { w->toFront (true); return; }
    if (! slot.isLoaded())
    {
        // v8: this section's own built-in synth (editing it changes only this section)
        sectionWindows[(size_t) section] = std::make_unique<ToolWindow> ("Chordpeggio - " + sectionName (section) + " - Hybrid Synth",
                                                                        lnf.getTheme().panel, new SynthPanel (proc, section),
                                                                        [this, section] { closeSectionWindow (section); });
        return;
    }
    auto* inst = slot.getInstance();
    juce::Component* content = inst->createEditorIfNeeded();
    if (content == nullptr) content = new juce::GenericAudioProcessorEditor (*inst);
    sectionWindows[(size_t) section] = std::make_unique<ToolWindow> ("Chordpeggio - " + sectionName (section) + " - " + slot.getName(),
                                                                    lnf.getTheme().panel, content,
                                                                    [this, section] { closeSectionWindow (section); });
}

void ChordpeggioEditor::changeListenerCallback (juce::ChangeBroadcaster*)
{
    rebuildInstrumentBox();
    for (auto& sp : sections) if (sp) sp->rebuildSoundBox();
}

void ChordpeggioEditor::doUndo (bool redo)
{
    proc.captureUndoIfChanged();   // don't lose an edit made just now
    closeInstrumentWindows();
    const bool ok = redo ? proc.redo() : proc.undo();
    for (auto& sp : sections) sp->refresh();
    showMessage (ok ? (redo ? "Redo" : "Undo") : (redo ? "Nothing to redo" : "Nothing to undo"));
}

bool ChordpeggioEditor::keyPressed (const juce::KeyPress& k)
{
    const bool cmd = k.getModifiers().isCommandDown() || k.getModifiers().isCtrlDown();
    if (cmd && (k.getKeyCode() == 'Z' || k.getKeyCode() == 'z'))
    {
        doUndo (k.getModifiers().isShiftDown());
        return true;
    }
    if (cmd && (k.getKeyCode() == 'Y' || k.getKeyCode() == 'y'))
    {
        doUndo (true);
        return true;
    }
    return false;
}

void ChordpeggioEditor::showBottomTab (int tab)
{
    bottomTab = proc.bottomTab = tab;
    sections[CounterSection]->setVisible (tab == 0);
    sections[DrumsSection]->setVisible (tab == 0);
    sections[RecordSection]->setVisible (tab == 1);
    mixer->setVisible (tab == 2);
    fxPanel->setVisible (tab == 3);
    padsTab.setToggleState (tab == 0, juce::dontSendNotification);
    recordTab.setToggleState (tab == 1, juce::dontSendNotification);
    mixerTab.setToggleState (tab == 2, juce::dontSendNotification);
    fxTab.setToggleState (tab == 3, juce::dontSendNotification);
    resized();
}

void ChordpeggioEditor::setExportBusy (bool busy)
{
    proc.exportBusy = busy;
    for (auto* b : { &exportAudioButton, &exportStemsButton }) b->setEnabled (! busy);
}

void ChordpeggioEditor::runExportJobs (std::vector<std::unique_ptr<ChordpeggioProcessor::AudioJob>> jobs, int alreadyWritten,
                                       const juce::String& doneText, const juce::File& shownPath)
{
    if (jobs.empty()) return;
    if (jobs.size() == 1 && jobs.front()->empty) { showMessage ("Nothing to export: record something or enable a section."); return; }
    if (exportThread != nullptr) exportThread->stopThread (60000);
    setExportBusy (true);
    showMessage ("Rendering in the background - keep playing...");
    juce::Component::SafePointer<ChordpeggioEditor> safe (this);
    exportThread = std::make_unique<ExportThread> (std::move (jobs), [safe, alreadyWritten, doneText, shownPath] (int written, juce::String err)
    {
        if (safe == nullptr) return;
        safe->setExportBusy (false);
        const int total = written + alreadyWritten;
        if (written > 0)
            safe->showMessage (doneText + " " + (total > 1 ? juce::String (total) + " files to " : juce::String())
                               + shownPath.getFullPathName() + (err.isNotEmpty() ? "  (" + err + ")" : juce::String()));
        else
            safe->showMessage ("Export failed: " + err);
    });
    exportThread->startThread();
}

void ChordpeggioEditor::exportSongMidi()
{
    chooser = std::make_unique<juce::FileChooser> ("Export Song MIDI (all tracks)",
                                                   proc.getUserFolder ("Exports").getChildFile (proc.suggestedFileName ("Song") + ".mid"), "*.mid");
    proc.stopPlayback();   // v7: saving and exporting stop playback
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting, [this] (const juce::FileChooser& fc)
    {
        auto f = fc.getResult();
        if (f == juce::File()) return;
        auto out = proc.writeSongMidi (f.withFileExtension ("mid"));
        showMessage (out.existsAsFile() ? "Exported song MIDI (one track per section): " + out.getFullPathName()
                                        : juce::String ("Nothing to export: enable a section or record something"));
    });
}

void ChordpeggioEditor::exportStems()
{
    chooser = std::make_unique<juce::FileChooser> ("Choose a folder for the stems", proc.getUserFolder ("Exports"));
    proc.stopPlayback();   // v7: saving and exporting stop playback
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [this] (const juce::FileChooser& fc)
    {
        auto dir = fc.getResult();
        if (dir == juce::File()) return;
        auto folder = dir.getChildFile (proc.suggestedFileName ("Stems"));
        juce::String err;
        int midi = 0;
        auto jobs = proc.prepareStemJobs (folder, midi, err);
        if (jobs.empty()) { showMessage ("Stems failed: " + err); return; }
        runExportJobs (std::move (jobs), midi, "Exported stems (MIDI + WAV):", folder);
    });
}

void ChordpeggioEditor::toggleMaximize()
{
    if (! maximized)
    {
        restoreBounds = getBounds();
        if (auto* d = juce::Desktop::getInstance().getDisplays().getDisplayForRect (getScreenBounds()))
        {
            auto area = d->userArea;
            setSize (juce::jmin (area.getWidth() - 16, 4096), juce::jmin (area.getHeight() - 60, 2400));
            if (auto* top = getTopLevelComponent(); top != nullptr && top != this && juce::JUCEApplicationBase::isStandaloneApp())
                top->setTopLeftPosition (area.getX() + 8, area.getY() + 8);
        }
        maximizeButton.setButtonText ("Restore");
        maximized = true;
    }
    else
    {
        setSize (restoreBounds.getWidth(), restoreBounds.getHeight());
        maximizeButton.setButtonText ("Maximize");
        maximized = false;
    }
}

void ChordpeggioEditor::timerCallback()
{
    if (proc.stateChanged.exchange (false))
    {
        applyTheme (proc.themeIndex);
        rebuildInstrumentBox();
        for (auto& s : sections) s->grid.fitRecordView();
        styleEditor.setText (proc.styleName, juce::dontSendNotification);
    }
    for (auto& s : sections) s->refresh();
    if (mixer->isVisible()) mixer->refresh();
    if (fxPanel->isVisible()) fxPanel->refresh();

    // undo: record a snapshot once an edit is finished (not in the middle of a knob drag)
    if (++undoTicks >= 12)
    {
        undoTicks = 0;
        if (! juce::ModifierKeys::currentModifiers.isAnyMouseButtonDown()) proc.captureUndoIfChanged();
        undoButton.setEnabled (proc.canUndo());
        redoButton.setEnabled (proc.canRedo());
    }

    {
        const bool following = proc.apvts.getRawParameterValue ("followSrc")->load() > 0.5f;
        if (followModeBox.isEnabled() != following) { followModeBox.setEnabled (following); followTgtBox.setEnabled (following); }
        const bool thru = proc.apvts.getRawParameterValue ("thru")->load() > 0.5f;
        if (thruSrcBox.isEnabled() != thru) thruSrcBox.setEnabled (thru);
    }
    proc.saveLastSessionIfDirty();
    {
    }
    static const char* modes[] = { "Restart", "Continue", "Host" };
    auto mode = modes[juce::jlimit (0, 2, (int) proc.apvts.getRawParameterValue ("retrig")->load())];
    if (retrigButton.getButtonText() != mode) retrigButton.setButtonText (mode);

    if (statusTicks > 0 && --statusTicks == 0)
        status.setText (juce::String::formatted ("%.1f BPM", proc.getCurrentBpm()) + "   |   Hold a chord or press PLAY. Drag the 'Drag' buttons into your DAW.", juce::dontSendNotification);
}

void ChordpeggioEditor::paint (juce::Graphics& g)
{
    auto& t = lnf.getTheme();
    g.fillAll (t.background);
    auto top = getLocalBounds().removeFromTop (114).toFloat();
    g.setColour (t.panelHeader);
    g.fillRect (top);
    g.setColour (t.line);
    for (int y : { 38, 76, 114 }) g.drawHorizontalLine (y, 0, (float) getWidth());
}

void ChordpeggioEditor::resized()
{
    proc.editorWidth = getWidth();
    proc.editorHeight = getHeight();
    auto r = getLocalBounds();

    // row 1: global musical settings
    auto row = r.removeFromTop (38).reduced (8, 6);
    auto place = [&] (juce::Component& c, int w, int gap = 5) { c.setBounds (row.removeFromLeft (w)); row.removeFromLeft (gap); };
    auto placeR = [&] (juce::Component& c, int w, int gap = 5) { c.setBounds (row.removeFromRight (w)); row.removeFromRight (gap); };
    place (logo, 132);
    place (playButton, 58);
    place (keyLabel, 28, 3); place (keyBox, 56);
    place (octaveLabel, 26, 3); place (octaveSlider, 62);
    place (scaleLabel, 38, 3); place (scaleBox, 124);
    place (lockButton, 84);
    place (tsLabel, 34, 3); place (numSlider, 62, 2); place (denBox, 46);
    place (bpmLabel, 32, 3); place (bpmSlider, 66); place (syncButton, 48, 8);
    place (thruSrcBox, 76, 2); place (thruLabel, 34, 2); place (thruBox, 76, 8);
    place (followTgtBox, 76, 2); place (followLabel, 44, 2); place (followBox, 76, 2); place (followModeBox, 84);
    placeR (panicButton, 60);

    // row 2: instrument
    row = r.removeFromTop (38).reduced (8, 5);
    place (instrumentLabel, 70, 2);
    place (instrumentBox, 200);
    place (scanButton, 84);
    place (editInstrumentButton, 84);
    place (synthPresetBox, 160);
    place (templateBox, 150);
    place (saveTemplateButton, 76, 14);
    place (undoButton, 52); place (redoButton, 52, 14);
    place (barsLabel, 34, 3); place (barsMinusButton, 26, 2); place (barsPlusButton, 26, 14);
    place (retrigButton, 74); place (latchButton, 54, 14);
    place (modalButton, 168);
    placeR (soundButton, 64);
    placeR (outChSlider, 72, 3); placeR (outLabel, 48);

    // row 3: presets, export, view
    row = r.removeFromTop (38).reduced (8, 5);
    place (presetLabel, 48, 2);
    place (presetBox, 190);
    place (savePresetButton, 56);
    place (loadPresetButton, 56);
    place (exportAudioButton, 92);
    place (exportSongButton, 80);
    place (exportStemsButton, 56);
    place (styleLabel, 40, 3); place (styleEditor, 110, 14);
    place (rollAllButton, 120, 4); place (diceStyleBox, 190, 14);
    place (songButton, 64); place (songLenLabel, 48, 3); place (songLenBox, 104); place (arrangeButton, 84);
    placeR (maximizeButton, 84);
    placeR (themeBox, 120, 3); placeR (themeLabel, 46);

    // bottom: status + keyboard
    status.setBounds (r.removeFromBottom (22).reduced (10, 0));
    auto kb = r.removeFromBottom (juce::jlimit (44, 80, getHeight() / 14)).reduced (8, 2);
    keyboard.setBounds (kb);
    keyboard.setKeyWidth (kb.getWidth() / 36.0f);

    r.reduce (6, 4);
    // Melody | Arp and Chord | Bass on top; below the tabs: Pads | Drums, or the Record roll, or the Mixer
    const int h = r.getHeight() - 24;
    // Record and Mixer get more room than a sequencer row: the rows above give a little up
    const float rowShare = bottomTab == 0 ? 1.0f / 3.0f : bottomTab == 1 ? 0.3f : 0.29f;
    auto rowA = r.removeFromTop ((int) (h * rowShare));
    auto rowB = r.removeFromTop ((int) (h * rowShare));
    sections[MelodySection]->setBounds (rowA.removeFromLeft (rowA.getWidth() / 2));
    sections[ArpSection]->setBounds (rowA);
    sections[ChordSection]->setBounds (rowB.removeFromLeft (rowB.getWidth() / 2));
    sections[BassSection]->setBounds (rowB);
    auto tabs = r.removeFromTop (22);
    padsTab.setBounds (tabs.removeFromLeft (140));
    tabs.removeFromLeft (4);
    recordTab.setBounds (tabs.removeFromLeft (90));
    tabs.removeFromLeft (4);
    mixerTab.setBounds (tabs.removeFromLeft (90));
    tabs.removeFromLeft (4);
    fxTab.setBounds (tabs.removeFromLeft (70));
    r.removeFromTop (2);
    auto bottom = r;
    sections[CounterSection]->setBounds (bottom.removeFromLeft (bottom.getWidth() / 2));
    sections[DrumsSection]->setBounds (bottom);
    sections[RecordSection]->setBounds (r);
    mixer->setBounds (r);
    fxPanel->setBounds (r);
}

juce::AudioProcessorEditor* ChordpeggioProcessor::createEditor() { return new ChordpeggioEditor (*this); }
