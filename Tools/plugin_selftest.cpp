// Headless test of the real plugin processor: MIDI in -> MIDI out + audio, Follow,
// recording, presets, MIDI import/export and audio export.
#include <JuceHeader.h>
#include <set>
#include "../Source/Plugin/PluginProcessor.h"
#include "../Source/Plugin/FactoryPresets.h"

static int failures = 0;
static void check (bool ok, const juce::String& what)
{
    std::printf ("  [%s] %s\n", ok ? "ok" : "FAIL", what.toRawUTF8());
    if (! ok) ++failures;
}

static void setParam (ChordpeggioProcessor& p, const juce::String& id, float v)
{
    auto* prm = p.apvts.getParameter (id);
    prm->setValueNotifyingHost (prm->convertTo0to1 (v));
}

struct RunResult { int noteOns = 0; float peak = 0; std::vector<int> notes; std::array<int, 17> perChannel {}; };

static RunResult run (ChordpeggioProcessor& p, int blocks, std::function<void (int, juce::MidiBuffer&)> feed = {})
{
    RunResult r;
    juce::AudioBuffer<float> buf (2, 512);
    for (int b = 0; b < blocks; ++b)
    {
        juce::MidiBuffer midi;
        if (feed) feed (b, midi);
        p.processBlock (buf, midi);
        for (const auto m : midi)
            if (m.getMessage().isNoteOn())
            {
                ++r.noteOns; r.notes.push_back (m.getMessage().getNoteNumber());
                ++r.perChannel[(size_t) juce::jlimit (0, 16, m.getMessage().getChannel())];
            }
        r.peak = juce::jmax (r.peak, buf.getMagnitude (0, 512));
    }
    return r;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    auto outDir = juce::File (argc > 1 ? argv[1] : juce::File::getCurrentWorkingDirectory().getFullPathName());
    outDir.createDirectory();

    ChordpeggioProcessor p;
    p.setPlayConfigDetails (0, 2, 48000, 512);
    p.prepareToPlay (48000, 512);
    std::printf ("Plugin self-test\n");

    // 1. Hold C major: arp + chord with Follow (default)
    auto r = run (p, 200, [] (int b, juce::MidiBuffer& m)
    {
        if (b == 1) for (int n : { 60, 64, 67 }) m.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 10);
        if (b == 199) for (int n : { 60, 64, 67 }) m.addEvent (juce::MidiMessage::noteOff (1, n), 0);
    });
    check (r.noteOns >= 16, "holding a chord produces an arpeggio on MIDI out (" + juce::String (r.noteOns) + " notes)");
    check (r.peak > 0.01f, "internal hybrid synth makes sound (peak " + juce::String (r.peak, 3) + ")");

    // 2. Sound off -> silence but MIDI still flows
    setParam (p, "sound", 0);
    r = run (p, 60, [] (int b, juce::MidiBuffer& m) { if (b == 0) m.addEvent (juce::MidiMessage::noteOn (1, 62, (juce::uint8) 100), 0); });
    check (r.noteOns > 5 && r.peak < 1e-6f, "Sound off: MIDI out only");
    run (p, 2, [] (int b, juce::MidiBuffer& m) { if (b == 0) m.addEvent (juce::MidiMessage::noteOff (1, 62), 0); });
    setParam (p, "sound", 1);

    // 3. Play button previews without input
    setParam (p, "play", 1);
    r = run (p, 200);
    check (r.noteOns >= 16, "PLAY button runs the sequence without a keyboard");
    setParam (p, "play", 0);
    run (p, 10);

    // 3b. Melody + Bass (on by default) each send on their own MIDI channel when asked
    setParam (p, PID::sec (cp::MelodySection, "chan"), 3);
    setParam (p, PID::sec (cp::BassSection, "chan"), 4);
    setParam (p, PID::sec (cp::ChordSection, "chan"), 2);
    setParam (p, "follow", 0);   // Follow on routes the chords through the arp; off = chords play themselves
    setParam (p, "play", 1);
    r = run (p, 300);
    setParam (p, "play", 0);
    setParam (p, "follow", 1);
    run (p, 10);
    check (r.perChannel[1] > 0 && r.perChannel[2] > 0 && r.perChannel[3] > 0 && r.perChannel[4] > 0,
           "per-section MIDI channels: arp ch1 " + juce::String (r.perChannel[1]) + ", chord ch2 " + juce::String (r.perChannel[2])
           + ", melody ch3 " + juce::String (r.perChannel[3]) + ", bass ch4 " + juce::String (r.perChannel[4]));
    for (int s : { 0, 1, 3, 4 }) setParam (p, PID::sec (s, "chan"), 0);

    // 3c. Density / rests change the number of notes
    {
        setParam (p, PID::sec (cp::ChordSection, "enabled"), 0);
        setParam (p, PID::sec (cp::BassSection, "enabled"), 0);
        setParam (p, PID::sec (cp::ArpSection, "enabled"), 0);
        auto count = [&]
        {
            setParam (p, "play", 1);
            auto rr = run (p, 400);
            setParam (p, "play", 0);
            run (p, 10);
            return rr.noteOns;
        };
        int base = count();
        setParam (p, PID::sec (cp::MelodySection, "density"), 2.0f);
        int dense = count();
        setParam (p, PID::sec (cp::MelodySection, "density"), 1.0f);
        setParam (p, PID::sec (cp::MelodySection, "rests"), 0.5f);
        int sparse = count();
        setParam (p, PID::sec (cp::MelodySection, "rests"), 0.0f);
        check (dense > base && sparse < base, "melody density 200% adds notes, rests remove them (" + juce::String (base) + " -> "
               + juce::String (dense) + " / " + juce::String (sparse) + ")");
        for (int s : { 0, 1, 4 }) setParam (p, PID::sec (s, "enabled"), 1);
    }

    // 4. No sequencer: pass-through with scale lock
    for (int s : { 0, 1, 3, 4 }) setParam (p, PID::sec (s, "enabled"), 0);
    setParam (p, "scaleLock", 1);
    r = run (p, 4, [] (int b, juce::MidiBuffer& m) { if (b == 0) m.addEvent (juce::MidiMessage::noteOn (1, 61, (juce::uint8) 100), 0);
                                                      if (b == 3) m.addEvent (juce::MidiMessage::noteOff (1, 61), 0); });
    check (r.notes.size() == 1 && r.notes[0] == 60, "pass-through + lock to scale snaps C#4 to C4");
    setParam (p, "scaleLock", 0);
    setParam (p, PID::sec (0, "enabled"), 1);
    setParam (p, PID::sec (1, "enabled"), 1);

    // 5. Record what you hear
    p.engine.requestRecord();
    run (p, 400, [] (int b, juce::MidiBuffer& m)
    {
        if (b == 2) m.addEvent (juce::MidiMessage::noteOn (1, 57, (juce::uint8) 100), 0);
        if (b == 399) m.addEvent (juce::MidiMessage::noteOff (1, 57), 0);
    });
    auto rec = p.getPattern (cp::RecordSection);
    check (rec.notes.size() >= 32, "Record captured the Follow output (" + juce::String ((int) rec.notes.size()) + " notes)");

    // 6. MIDI export / import round trip
    auto midiFile = outDir.getChildFile ("selftest_arp.mid");
    check (p.writeSectionMidi (cp::ArpSection, midiFile).existsAsFile(), "Arp MIDI export");
    juce::String err;
    check (p.importMidi (cp::RecordSection, midiFile, err), "MIDI import into Record section");
    check (! p.getPattern (cp::RecordSection).empty(), "imported notes are in the Record clip");

    // 7. Presets
    auto presetFile = outDir.getChildFile ("selftest.cpgpreset");
    setParam (p, "key", 7);
    check (p.savePresetFile (presetFile), "preset save");
    setParam (p, "key", 0);
    check (p.loadPresetFile (presetFile) && (int) p.apvts.getRawParameterValue ("key")->load() == 7, "preset load restores settings");
    setParam (p, "play", 1);
    for (auto& fp : getFactoryPresets()) fp.apply (p);
    check (p.apvts.getRawParameterValue ("play")->load() > 0.5f, juce::String ((int) getFactoryPresets().size()) + " factory presets apply and PLAY keeps running");
    setParam (p, "play", 0);
    {
        bool bandOk = false;
        for (auto& fp : getFactoryPresets())
            if (fp.name == juce::String ("Undead - Lich King"))
            {
                fp.apply (p);
                bandOk = ! p.getPattern (cp::MelodySection).empty() && ! p.getPattern (cp::BassSection).empty()
                         && p.getSectionSynthName (cp::MelodySection) == "Undead Choir" && p.getSectionSynthName (cp::BassSection) == "Low Choir Bass";
            }
        check (bandOk, "band preset sets melody, bass and a sound per section");
        setParam (p, "bpm", 120); setParam (p, "key", 9); setParam (p, "scale", 1);
        p.styleName = "Dungeon";
        auto fn = p.suggestedFileName();
        check (fn == "Dungeon - A " + juce::String (cp::scaleNames()[1]) + " - 120 BPM", "file names: " + fn);
        std::mt19937 rng (7);
        auto rolled = randomizeAll (p, rng);
        setParam (p, "play", 1);
        auto rr = run (p, 300);
        setParam (p, "play", 0);
        run (p, 10);
        check (! p.getPattern (cp::MelodySection).empty() && rr.noteOns > 10, "ROLL ALL die makes a playable song: " + rolled);
    }

    {
        bool scaleOk = true;
        for (auto& fp : getFactoryPresets())
            if (fp.name == juce::String ("Desert Kingdom")) { fp.apply (p); scaleOk = (int) p.apvts.getRawParameterValue ("scale")->load() == 11; }
        check (scaleOk, "loading a progression applies its mode (Desert Kingdom -> Phrygian Dominant)");
    }
    p.editPattern (cp::ChordSection, [] (cp::Pattern& pat) { if (! pat.notes.empty()) pat.notes.back().inversion = 2; });

    juce::MemoryBlock state;
    p.getStateInformation (state);
    ChordpeggioProcessor p2;
    p2.setStateInformation (state.getData(), (int) state.getSize());
    check (p2.getPattern (cp::ArpSection).toString() == p.getPattern (cp::ArpSection).toString(), "DAW session state round trip");
    {
        auto c2 = p2.getPattern (cp::ChordSection);
        check (c2.toString() == p.getPattern (cp::ChordSection).toString() && ! c2.empty() && c2.notes.back().inversion == 2,
               "per-chord inversions survive the session round trip");
    }

    // 8. Templates
    check (p.saveTemplate ("SelfTest Template"), "instrument template save");
    check (p.loadTemplate ("SelfTest Template", err), "instrument template load");
    p.getUserFolder ("Templates").getChildFile ("SelfTest Template.cpgtemplate").deleteFile();

    // 9. Audio export (MP3 where an encoder exists, else WAV)
    auto audio = p.exportAudio (outDir.getChildFile ("selftest_export.mp3"), err);
    check (audio.existsAsFile() && audio.getSize() > 10000, "audio export -> " + audio.getFileName() + (err.isNotEmpty() ? " (" + err + ")" : juce::String()));

    // 9b. VST scan skips Chordpeggio itself (scanning the plug-in inside itself used to crash)
    {
        juce::OwnedArray<juce::PluginDescription> found;
        bool skipped = InstrumentHost::isOwnPlugin ("C:/Program Files/Common Files/VST3/Chordpeggio.vst3");
        if (auto* fmt = p.instrument.formatManager.getFormat (0))
            p.instrument.knownPlugins.scanAndAddFile (outDir.getChildFile ("Chordpeggio.vst3").getFullPathName(), false, found, *fmt);
        check (skipped && found.isEmpty(), "VST scan skips Chordpeggio's own plug-in file");
    }

    // 10. Panic
    p.engine.requestPanic();
    juce::AudioBuffer<float> buf (2, 512);
    juce::MidiBuffer m;
    p.processBlock (buf, m);
    int ccs = 0;
    for (const auto e : m) if (e.getMessage().isAllNotesOff()) ++ccs;
    check (ccs == 16, "panic sends All Notes Off on 16 channels");

    // ---------------- v5 ----------------
    std::printf ("v5\n");
    {
        // release the keys: the internal synth goes quiet (no stuck notes)
        for (auto& f : getFactoryPresets()) if (f.name.startsWith ("Band")) { f.apply (p); break; }
        setParam (p, "play", 0); setParam (p, "latch", 0);
        p.engine.requestPanic();
        run (p, 4);
        juce::AudioBuffer<float> b (2, 512);
        auto held = run (p, 300, [] (int blk, juce::MidiBuffer& m)
        {
            if (blk == 1) for (int n : { 57, 60, 64 }) m.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 3);
            if (blk == 250) for (int n : { 57, 60, 64 }) m.addEvent (juce::MidiMessage::noteOff (1, n), 7);
        });
        auto after = run (p, 600);   // ~6 s later
        auto tail = run (p, 20);
        check (held.peak > 0.01f && tail.peak < 0.002f && tail.noteOns == 0,
               "notes stop after the keys are released (peak while held " + juce::String (held.peak, 3) + ", 6 s later " + juce::String (tail.peak, 5) + ")");
        juce::ignoreUnused (after, b);
    }
    {
        // mute / solo from the parameters
        setParam (p, "follow", 0);
        setParam (p, "play", 1);
        for (int s = 0; s < cp::NumSections; ++s) setParam (p, PID::sec (s, "chan"), (float) (s + 1));
        setParam (p, PID::sec (cp::ArpSection, "enabled"), 1);
        setParam (p, PID::sec (cp::ChordSection, "enabled"), 1);
        setParam (p, PID::sec (cp::ArpSection, "mute"), 1);
        auto m = run (p, 200);
        setParam (p, PID::sec (cp::ArpSection, "mute"), 0);
        setParam (p, PID::sec (cp::ChordSection, "solo"), 1);
        auto so = run (p, 200);
        setParam (p, PID::sec (cp::ChordSection, "solo"), 0);
        check (m.perChannel[1] == 0 && m.perChannel[2] > 0, "Mute button silences the Arp's MIDI");
        check (so.perChannel[2] > 0 && so.perChannel[1] == 0 && so.perChannel[4] == 0 && so.perChannel[5] == 0, "Solo on Chord leaves only the Chord playing");
        setParam (p, "play", 0);
    }
    {
        // mixer: a section's fader at -inf takes it out of the audio, MIDI keeps going
        for (int s = 0; s < cp::NumSections; ++s) setParam (p, PID::sec (s, "enabled"), s == cp::ArpSection ? 1.0f : 0.0f);
        setParam (p, "play", 1);
        auto loud = run (p, 150);
        setParam (p, PID::sec (cp::ArpSection, "vol"), -60.0f);
        run (p, 300);
        auto silent = run (p, 100);
        setParam (p, PID::sec (cp::ArpSection, "vol"), -3.0f);
        check (loud.peak > 0.01f && silent.peak < 0.001f && silent.noteOns > 0, "mixer fader at -inf silences the section's audio (MIDI still plays)");
        setParam (p, "mOut", -12.0f);
        auto quieter = run (p, 200);
        setParam (p, "mOut", 0.0f);
        check (quieter.peak < loud.peak * 0.6f, "master volume turns the output down");
        setParam (p, "mCeil", -6.0f);
        run (p, 50);
        auto lim = run (p, 200);
        setParam (p, "mCeil", -1.0f);
        check (lim.peak <= juce::Decibels::decibelsToGain (-6.0f) + 1e-3f, "limiter ceiling holds (" + juce::String (lim.peak, 3) + ")");
        setParam (p, "play", 0);
        for (int s = 0; s < cp::NumSections; ++s) setParam (p, PID::sec (s, "enabled"), s == cp::RecordSection ? 0.0f : 1.0f);
    }
    {
        // bars + / -
        int before = (int) p.buildSettings().section[cp::ArpSection].bars;
        auto pat = p.getPattern (cp::ArpSection);
        p.changeAllBars (1);
        auto s1 = p.buildSettings();
        auto pat2 = p.getPattern (cp::ArpSection);
        check (s1.section[cp::ArpSection].bars == before + 1 && pat2.notes.size() > pat.notes.size(), "+ adds a bar to every section and repeats the loop into it");
        p.changeAllBars (-1);
        check (p.buildSettings().section[cp::ArpSection].bars == before, "- removes the bar again");
        for (int i = 0; i < 20; ++i) p.changeAllBars (1);
        check (p.buildSettings().section[cp::MelodySection].bars == cp::kMaxBars, "bars stop at 16");
        for (int i = 0; i < 20; ++i) p.changeAllBars (-1);
        check (p.buildSettings().section[cp::MelodySection].bars == 1, "bars stop at 1");
    }
    {
        // undo / redo
        p.pushUndoSnapshot();
        const float bpm0 = p.apvts.getRawParameterValue ("bpm")->load();
        setParam (p, "bpm", 77.0f);
        auto pat0 = p.getPattern (cp::MelodySection);
        p.setPattern (cp::MelodySection, {});
        p.captureUndoIfChanged();
        check (p.undo(), "Undo runs");
        check (std::abs (p.apvts.getRawParameterValue ("bpm")->load() - bpm0) < 0.01f
                   && p.getPattern (cp::MelodySection).notes.size() == pat0.notes.size(), "Undo restores the tempo and the cleared melody");
        check (p.redo() && p.getPattern (cp::MelodySection).empty()
                   && std::abs (p.apvts.getRawParameterValue ("bpm")->load() - 77.0f) < 0.01f, "Redo puts the change back");
        p.undo();
    }
    {
        // song MIDI (one track per section) and stems
        for (auto& f : getFactoryPresets()) if (f.name.startsWith ("Band")) { f.apply (p); break; }
        for (int s = 0; s < cp::NumSections; ++s) setParam (p, PID::sec (s, "chan"), (float) (s + 1));
        setParam (p, "follow", 0);   // with Follow on, the chords play through the arp (no Chord track)
        auto song = p.writeSongMidi (outDir.getChildFile ("selftest_song.mid"));
        juce::MidiFile mf;
        bool ok = false;
        if (song.existsAsFile())
        {
            juce::FileInputStream in (song);
            ok = mf.readFrom (in);
        }
        int tracksWithNotes = 0;
        std::set<int> chans;
        if (ok)
            for (int t = 0; t < mf.getNumTracks(); ++t)
            {
                bool any = false;
                for (auto* ev : *mf.getTrack (t)) if (ev->message.isNoteOn()) { any = true; chans.insert (ev->message.getChannel()); }
                if (any) ++tracksWithNotes;
            }
        check (ok && tracksWithNotes == 4 && chans.size() == 4, "song MIDI: 4 tracks (Melody, Arp, Chord, Bass), each on its own channel ("
                                                                + juce::String (tracksWithNotes) + " tracks)");
        juce::String err;
        auto stemDir = outDir.getChildFile ("selftest_stems");
        stemDir.deleteRecursively();
        int n = p.exportStems (stemDir, true, err);
        check (n == 8, "stems: a MIDI file and a WAV per section (" + juce::String (n) + " files) " + err);
    }
    {
        // recorded notes play back through their own section's instrument / channel
        for (int s = 0; s < cp::NumSections; ++s) setParam (p, PID::sec (s, "chan"), (float) (s + 1));
        setParam (p, "follow", 0);
        setParam (p, "overdub", 0);
        setParam (p, PID::sec (cp::RecordSection, "bars"), 1);
        setParam (p, PID::sec (cp::RecordSection, "enabled"), 0);
        p.engine.requestRecord();
        run (p, 120, [] (int blk, juce::MidiBuffer& m)
        {
            if (blk == 2) for (int n : { 60, 64, 67 }) m.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 3);
            if (blk == 110) for (int n : { 60, 64, 67 }) m.addEvent (juce::MidiMessage::noteOff (1, n), 3);
        });
        std::set<int> sources;
        for (auto& n : p.getPattern (cp::RecordSection).notes) sources.insert (n.source);
        check (sources.size() >= 3, "a recording keeps which section played each note (" + juce::String ((int) sources.size()) + " sections)");
        for (int s = 0; s < cp::NumSections; ++s) setParam (p, PID::sec (s, "enabled"), s == cp::RecordSection ? 1.0f : 0.0f);
        auto pb = run (p, 200);
        int chUsed = 0;
        for (int c = 1; c <= 5; ++c) if (pb.perChannel[(size_t) c] > 0 && c != 3) ++chUsed;
        check (chUsed >= 3, "Record playback plays each note on its section's channel / instrument (" + juce::String (chUsed) + " channels)");
        check (p.engine.getRecordPositionQ() >= 0 && p.engine.getRecordLengthQ() > 0, "record timer reports the playhead and the length");
        for (int s = 0; s < cp::NumSections; ++s) setParam (p, PID::sec (s, "enabled"), s == cp::RecordSection ? 0.0f : 1.0f);
    }

    std::printf ("%s (%d failures)\n", failures ? "SELF-TEST FAILED" : "All plugin checks passed", failures);
    return failures ? 1 : 0;
}
