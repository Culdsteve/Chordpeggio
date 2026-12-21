// Headless test of the real plugin processor: MIDI in -> MIDI out + audio, Follow,
// recording, presets, MIDI import/export and audio export.
#include <JuceHeader.h>
#include <set>
#include <map>
#include <thread>
#include <random>
#include "../Source/Engine/HybridSynth.h"
#include "../Source/Engine/Presets.h"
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

struct RunResult
{
    int noteOns = 0; float peak = 0; std::vector<int> notes; std::array<int, 17> perChannel {};
    std::vector<std::pair<long, int>> onsets;   // (sample, channel)
    std::array<int, 17> ccs {};
    std::array<long, 17> lenSum {}; std::array<int, 17> lenCount {};
};

static RunResult run (ChordpeggioProcessor& p, int blocks, std::function<void (int, juce::MidiBuffer&)> feed = {})
{
    RunResult r;
    juce::AudioBuffer<float> buf (2, 512);
    std::array<std::array<long, 128>, 17> openAt;
    for (auto& a : openAt) a.fill (-1);
    for (int b = 0; b < blocks; ++b)
    {
        juce::MidiBuffer midi;
        if (feed) feed (b, midi);
        p.processBlock (buf, midi);
        for (const auto m : midi)
        {
            const auto msg = m.getMessage();
            const int ch = juce::jlimit (0, 16, msg.getChannel());
            const long at = (long) b * 512 + m.samplePosition;
            if (msg.isNoteOn())
            {
                ++r.noteOns; r.notes.push_back (msg.getNoteNumber());
                ++r.perChannel[(size_t) ch];
                r.onsets.push_back ({ at, ch });
                openAt[(size_t) ch][(size_t) msg.getNoteNumber()] = at;
            }
            else if (msg.isNoteOff() && openAt[(size_t) ch][(size_t) msg.getNoteNumber()] >= 0)
            {
                r.lenSum[(size_t) ch] += at - openAt[(size_t) ch][(size_t) msg.getNoteNumber()];
                ++r.lenCount[(size_t) ch];
                openAt[(size_t) ch][(size_t) msg.getNoteNumber()] = -1;
            }
            else if (msg.isController()) ++r.ccs[(size_t) ch];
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
    // Helper for docs screenshots: --session "<factory preset>" <file> writes that preset as a session file.
    if (argc >= 4 && juce::String (argv[1]) == "--session")
    {
        for (auto& f : getFactoryPresets())
            if (f.name == juce::String (argv[2]))
            {
                f.apply (p);
                if (auto x = p.createStateXml (false)) { juce::File (argv[3]).getParentDirectory().createDirectory(); x->writeTo (juce::File (argv[3])); }
                return 0;
            }
        std::printf ("no factory preset %s\n", argv[2]);
        return 1;
    }
    // Demo helpers: --dice-demo <seed> <file.wav> rolls the big dice (ROLL ALL) and renders it;
    // --preset-demo "<factory preset>" <file.wav> renders a factory preset through the real plugin.
    if (argc >= 4 && (juce::String (argv[1]) == "--dice-demo" || juce::String (argv[1]) == "--preset-demo"))
    {
        p.waitForSoundFont (30000);
        p.prepareToPlay (48000, 512);
        juce::String what;
        if (juce::String (argv[1]) == "--dice-demo")
        {
            std::mt19937 rng ((unsigned) juce::String (argv[2]).getIntValue());
            for (int a = 4; a < argc; ++a)   // v13: diceStyle=N (and other settings) before the roll
            {
                auto kv = juce::String (argv[a]);
                if (p.apvts.getParameter (kv.upToFirstOccurrenceOf ("=", false, false)) != nullptr)
                    setParam (p, kv.upToFirstOccurrenceOf ("=", false, false), kv.fromFirstOccurrenceOf ("=", false, false).getFloatValue());
            }
            what = randomizeAll (p, rng);
        }
        else
        {
            bool found = false;
            for (auto& f : getFactoryPresets()) if (f.name == juce::String (argv[2])) { f.apply (p); found = true; break; }
            if (! found) { std::printf ("no factory preset %s\n", argv[2]); return 1; }
            what = argv[2];
        }
        for (int a = 4; a < argc; ++a)   // extra id=value parameter settings, e.g. mEnhPreset=5
        {
            auto kv = juce::String (argv[a]);
            if (p.apvts.getParameter (kv.upToFirstOccurrenceOf ("=", false, false)) != nullptr)
                setParam (p, kv.upToFirstOccurrenceOf ("=", false, false), kv.fromFirstOccurrenceOf ("=", false, false).getFloatValue());
        }
        run (p, 4);   // the processor picks up the preset's tempo
        juce::String err;
        auto job = p.prepareAudioJob (juce::File (argv[3]));
        if (job != nullptr && job->quarters > 0)
        {
            // loop the song until the demo is at least ~24 s long
            const double loopQ = job->quarters;
            int loops = 1;
            while ((loops * loopQ) * 60.0 / juce::jmax (40.0, job->bpm) < 24.0 && loops < 8) ++loops;
            for (auto& track : job->notes)
            {
                const auto one = track;
                for (int k = 1; k < loops; ++k)
                    for (auto n : one) { n.startQ += k * loopQ; track.push_back (n); }
            }
            job->quarters = loopQ * loops;
        }
        auto written = job != nullptr ? job->run (err) : juce::File();
        std::printf ("%s | %s | %.0f BPM | %s\n", written.getFullPathName().toRawUTF8(), what.toRawUTF8(),
                     job != nullptr ? job->bpm : 0.0, err.toRawUTF8());
        if (auto x = p.createStateXml (false)) x->writeTo (juce::File (argv[3]).withFileExtension ("xml"));
        return written.existsAsFile() ? 0 : 1;
    }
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
    setParam (p, "thru", 0);   // Thru Arp routes the chords through the arp; Off = chords play themselves
    setParam (p, "play", 1);
    r = run (p, 300);
    setParam (p, "play", 0);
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
    for (int s : { 0, 1, 3, 4, 5, 6 }) setParam (p, PID::sec (s, "enabled"), 0);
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
        setParam (p, "thru", 0);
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
        setParam (p, "thru", 0);   // with Thru on, the chords play through another section (no Chord track)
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
        setParam (p, "thru", 0);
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

    // ======================================================================= v6
    std::printf ("v6/v7: Counter, Drums, Thru, Follow, Var, Patterns, Chord Style, Behavior, Octave, last session\n");
    auto rawp = [&p] (const char* id) { return p.apvts.getRawParameterValue (id)->load(); };
    auto onlyEnabled = [&p] (std::initializer_list<int> on)
    {
        for (int s = 0; s < cp::NumSections; ++s)
        {
            bool e = false;
            for (int x : on) if (x == s) e = true;
            setParam (p, PID::sec (s, "enabled"), s == cp::RecordSection ? 0.0f : (e ? 1.0f : 0.0f));
        }
    };
    {
        ChordpeggioProcessor fresh;
        check (fresh.apvts.getRawParameterValue ("followSrc")->load() < 0.5f, "Follow is off by default");
        check (fresh.apvts.getRawParameterValue ("thru")->load() < 0.5f, "Thru is off by default");
        check ((int) fresh.apvts.getRawParameterValue (PID::sec (cp::DrumsSection, "chan"))->load() == 10, "Drums send on MIDI channel 10 by default");
        check (fresh.getDrumKitName() == "Orchestral Battle Kit", "Drums default to a built-in drum kit (" + fresh.getDrumKitName() + ")");
    }
    for (int s = 0; s < cp::NumSections; ++s) setParam (p, PID::sec (s, "chan"), (float) (s + 1));
    setParam (p, PID::sec (cp::DrumsSection, "chan"), 10);
    setParam (p, "followSrc", 0);
    auto play = [&] (int blocks) { setParam (p, "play", 1); auto x = run (p, blocks); setParam (p, "play", 0); run (p, 20); return x; };
    auto notesOn = [] (const RunResult& x, int ch) { std::vector<int> v; for (size_t i = 0; i < x.onsets.size(); ++i) if (x.onsets[i].second == ch) v.push_back (x.notes[i]); return v; };
    {
        // Counter and Drums
        onlyEnabled ({ cp::CounterSection, cp::DrumsSection });
        auto pr = play (400);
        static const std::set<int> gm { 36, 37, 38, 39, 41, 45, 48, 42, 46, 54, 49, 51 };
        bool drumsGm = pr.perChannel[10] > 0;
        for (size_t i = 0; i < pr.onsets.size(); ++i)
            if (pr.onsets[i].second == 10 && gm.count (pr.notes[i]) == 0) drumsGm = false;
        check (drumsGm, "Drums play General MIDI drum notes on channel 10 (" + juce::String (pr.perChannel[10]) + " hits)");
        check (pr.perChannel[cp::CounterSection + 1] > 0, "Counter plays its counter melody (" + juce::String (pr.perChannel[cp::CounterSection + 1]) + " notes)");
        check (pr.peak > 0.01f, "Counter and the drum kit make sound (peak " + juce::String (pr.peak, 3) + ")");
    }
    {
        // Counter "Against Melody": no clashes with the melody note it plays against
        onlyEnabled ({ cp::MelodySection, cp::CounterSection });
        setParam (p, "bpm", 120);
        setParam (p, "cntMode", (float) (int) cp::CounterMode::AgainstMelody);
        // the hardest case: the counter drawn on exactly the melody's notes (all unisons / octaves)
        {
            auto ts = p.buildSettings().timeSig;
            auto mp = cp::makeLinePattern (cp::melodyPresets()[0], ts, 2, cp::kMelodyRowOffset, cp::kMelodyRows);
            p.setPattern (cp::MelodySection, mp);
            p.setPattern (cp::CounterSection, mp);
            for (int s : { (int) cp::MelodySection, (int) cp::CounterSection })
            {
                setParam (p, PID::sec (s, "rate"), (float) (int) cp::melodyPresets()[0].rate);
                setParam (p, PID::sec (s, "bars"), 2);
                setParam (p, PID::sec (s, "octave"), 0);
            }
        }
        auto pr = play (600);
        int pairs = 0, clashes = 0;
        for (size_t i = 0; i < pr.onsets.size(); ++i)
            if (pr.onsets[i].second == cp::CounterSection + 1)
                for (size_t j = 0; j < pr.onsets.size(); ++j)
                    if (pr.onsets[j].second == cp::MelodySection + 1 && pr.onsets[j].first == pr.onsets[i].first)
                    {
                        ++pairs;
                        const int iv = (((pr.notes[j] - pr.notes[i]) % 12) + 12) % 12;
                        if (iv == 0 || iv == 1 || iv == 2 || iv == 6 || iv == 10 || iv == 11) ++clashes;
                    }
        check (pairs > 0 && clashes * 10 <= pairs, "Counter Against Melody avoids unisons, 2nds and 7ths with the tune ("
                                                   + juce::String (clashes) + " of " + juce::String (pairs) + " together)");
    }
    {
        // Thru from any section: Melody Thru Arp, Chord Thru Counter, Melody Thru Chord
        onlyEnabled ({ cp::MelodySection, cp::ArpSection });
        setParam (p, "thruSrc", 1); setParam (p, "thru", (float) (int) cp::Thru::Arp);
        auto mt = play (400);
        auto melOnly = [&] { setParam (p, "thru", 0); auto x = play (400); return x; } ();
        std::set<int> melPcs; for (int n : notesOn (melOnly, cp::MelodySection + 1)) melPcs.insert (n % 12);
        // the arp steps through the melody note with its harmony above it, in a playable range
        int fromMel = 0, tooHigh = 0; auto arpNotes = notesOn (mt, cp::ArpSection + 1);
        for (int n : arpNotes) { if (melPcs.count (n % 12)) ++fromMel; if (n > 96) ++tooHigh; }
        check (mt.perChannel[cp::MelodySection + 1] == 0 && ! arpNotes.empty() && fromMel > 0 && tooHigh == 0,
               "Melody Thru Arp: the melody goes silent and the arp plays its notes with their harmony (" + juce::String ((int) arpNotes.size())
               + " arp notes, " + juce::String (fromMel) + " melody notes, " + juce::String (tooHigh) + " above C7)");
        onlyEnabled ({ cp::ChordSection, cp::CounterSection });
        setParam (p, "thruSrc", 0); setParam (p, "thru", (float) (int) cp::Thru::Counter);
        auto ct = play (300);
        check (ct.perChannel[2] == 0 && ct.perChannel[cp::CounterSection + 1] > 0, "Chord Thru Counter: the counter takes the chords");
        onlyEnabled ({ cp::MelodySection, cp::ChordSection });
        setParam (p, "thruSrc", 1); setParam (p, "thru", (float) (int) cp::Thru::Chord);
        auto mc = play (400);
        check (mc.perChannel[cp::MelodySection + 1] == 0 && mc.perChannel[2] > 0, "Melody Thru Chord: the chords harmonize the melody (melody silent, "
               + juce::String (mc.perChannel[2]) + " chord notes)");
        setParam (p, "thruSrc", 0); setParam (p, "thru", 0);
    }
    {
        // Follow with a follower: only the picked section follows
        onlyEnabled ({ cp::ChordSection, cp::MelodySection, cp::BassSection });
        {
            cp::Pattern eighths;   // a bass in straight eighths: its own rhythm
            for (int i = 0; i < 8; ++i) { cp::SeqNote n; n.start = i; n.length = 1; n.row = cp::kBassRowOffset + (i % 2 ? 4 : 0); eighths.notes.push_back (n); }
            p.setPattern (cp::BassSection, eighths);
            setParam (p, PID::sec (cp::BassSection, "rate"), (float) (int) cp::Rate::Eighth);
            setParam (p, PID::sec (cp::BassSection, "bars"), 1);
        }
        setParam (p, "followTgt", 1);   // Melody
        setParam (p, "followSrc", 3);   // Chord
        setParam (p, "followMode", (float) (int) cp::FollowMode::Rhythm);
        auto fr = play (400);
        std::set<long> lead;
        for (auto& o : fr.onsets) if (o.second == 2) lead.insert (o.first);
        int melOff = 0, mel = 0, bassOff = 0, bass = 0;
        for (auto& o : fr.onsets)
        {
            if (o.second == cp::MelodySection + 1) { ++mel; if (! lead.count (o.first)) ++melOff; }
            if (o.second == cp::BassSection + 1) { ++bass; if (! lead.count (o.first)) ++bassOff; }
        }
        check (mel > 0 && melOff == 0 && bassOff > 0, "Melody Follow Chord: the melody plays on the chords, the bass keeps its own rhythm ("
               + juce::String (mel) + " melody notes, bass off the chords " + juce::String (bassOff) + "/" + juce::String (bass) + ")");
        setParam (p, "followTgt", 0); setParam (p, "followSrc", 0);
    }
    auto variantTrace = [&] (int section, int blocks)
    {
        std::vector<int> seq;
        setParam (p, "play", 1);
        run (p, blocks, [&] (int, juce::MidiBuffer&)
        {
            const int v = p.engine.getPlayingVariant (section);
            if (v >= 0 && (seq.empty() || seq.back() != v)) seq.push_back (v);
        });
        setParam (p, "play", 0); run (p, 20);
        return seq;
    };
    {
        // Var: the first pass is the original, every later pass a variation (3 take turns)
        onlyEnabled ({ cp::MelodySection });
        setParam (p, "bpm", 120);
        setParam (p, PID::sec (cp::MelodySection, "bars"), 1);
        setParam (p, PID::sec (cp::MelodySection, "varLoop"), 1);
        setParam (p, PID::sec (cp::MelodySection, "var2"), 1);
        setParam (p, PID::sec (cp::MelodySection, "patterns"), 1);
        auto seq = variantTrace (cp::MelodySection, 48000 * 15 / 512);   // ~7.5 bars at 120
        static const int want1[] = { 0, 1, 2, 3, 1, 2, 3 };
        bool ok = seq.size() >= 6;
        for (size_t i = 0; i < seq.size() && i < 7; ++i) if (seq[i] != want1[i]) ok = false;
        juce::String txt; for (int v : seq) txt << (v % 4 ? "V" + juce::String (v % 4) : juce::String ("A")) << " ";
        check (ok, "Var: original once, then variations 1-3 take turns: " + txt);
        auto vars = p.engine.getVariants (cp::MelodySection);
        check (vars.variation[0][0].toString() != vars.pattern[0].toString() && vars.variation[0][1].toString() != vars.variation[0][0].toString()
               && vars.variation[0][2].toString() != vars.variation[0][1].toString(), "the 3 variations are different sequences");
        setParam (p, PID::sec (cp::MelodySection, "patterns"), 2);
        seq = variantTrace (cp::MelodySection, 48000 * 17 / 512);
        static const int want2[] = { 0, 4, 1, 5, 2, 6, 3, 7 };
        ok = seq.size() >= 7;
        for (size_t i = 0; i < seq.size() && i < 8; ++i) if (seq[i] != want2[i]) ok = false;
        txt = {}; for (int v : seq) txt << "P" << (v / 4 + 1) << (v % 4 ? "V" + juce::String (v % 4) : juce::String()) << " ";
        check (ok, "Var + 2 patterns: every pattern gets variations after its first pass: " + txt);
        // Patterns without Var: 1 -> 2 -> 3 -> 1 ...
        setParam (p, PID::sec (cp::MelodySection, "varLoop"), 0);
        setParam (p, PID::sec (cp::MelodySection, "var2"), 0);
        setParam (p, PID::sec (cp::MelodySection, "patterns"), 3);
        seq = variantTrace (cp::MelodySection, 48000 * 9 / 512);
        bool cyc = seq.size() >= 4;
        for (size_t i = 0; i < seq.size(); ++i) if (seq[i] != (int) (i % 3) * 4) cyc = false;
        txt = {}; for (int v : seq) txt << (v / 4 + 1) << " ";
        check (cyc, "3 patterns take turns, one per loop: " + txt);
        int outOfScale = 0;
        auto st = p.buildSettings();
        auto pr = play (48000 * 6 / 512);
        for (int n : pr.notes) if (cp::snapToScale (n, st.key, st.scale) != n) ++outOfScale;
        check (outOfScale == 0, "patterns stay in the scale (" + juce::String (outOfScale) + " notes out of it)");
        setParam (p, PID::sec (cp::MelodySection, "patterns"), 1);
    }
    {
        // Chord styles: Root plays one note per chord, Pad holds each chord until the next
        onlyEnabled ({ cp::ChordSection });
        auto full = play (300);
        setParam (p, "chordStyle", (float) (int) cp::ChordStyle::Root);
        auto root = play (300);
        setParam (p, "chordStyle", (float) (int) cp::ChordStyle::Pad);
        auto pad = play (300);
        setParam (p, "chordStyle", 0);
        std::map<long, int> perOnset; for (auto& o : root.onsets) if (o.second == 2) ++perOnset[o.first];
        int maxStack = 0; for (auto& [t, n] : perOnset) maxStack = std::max (maxStack, n);
        check (root.perChannel[2] > 0 && maxStack == 1 && full.perChannel[2] > root.perChannel[2] * 2,
               "Chord Style Root: one note per chord (" + juce::String (full.perChannel[2]) + " -> " + juce::String (root.perChannel[2]) + " notes)");
        auto avg = [] (const RunResult& x, int ch) { return x.lenCount[(size_t) ch] ? x.lenSum[(size_t) ch] / x.lenCount[(size_t) ch] : 0L; };
        check (avg (pad, 2) > avg (full, 2), "Chord Style Pad holds each chord until the next (" + juce::String ((int) avg (full, 2)) + " -> "
               + juce::String ((int) avg (pad, 2)) + " samples)");
    }
    {
        // Behavior: strings send expression, percussion plays short hits, Bass is one low voice
        onlyEnabled ({ cp::ChordSection });
        const int ch = 2;
        auto plain = play (300);
        setParam (p, PID::sec (cp::ChordSection, "behavior"), (float) (int) cp::Behavior::Strings);
        auto str = play (300);
        check (plain.ccs[(size_t) ch] == 0 && str.ccs[(size_t) ch] > 0, "Strings behaviour sends expression CCs (" + juce::String (str.ccs[(size_t) ch]) + ")");
        setParam (p, PID::sec (cp::ChordSection, "behavior"), (float) (int) cp::Behavior::Percussion);
        auto perc = play (300);
        auto avg = [ch] (const RunResult& x) { return x.lenCount[(size_t) ch] ? x.lenSum[(size_t) ch] / x.lenCount[(size_t) ch] : 0L; };
        check (avg (perc) > 0 && avg (perc) < avg (plain) / 2, "Percussion behaviour plays short hits (" + juce::String ((int) avg (plain))
                                                            + " -> " + juce::String ((int) avg (perc)) + " samples)");
        setParam (p, PID::sec (cp::ChordSection, "behavior"), (float) (int) cp::Behavior::Bass);
        auto bass = play (300);
        int outside = 0; for (int n : notesOn (bass, ch)) if (n < 28 || n > 55) ++outside;
        std::map<long, int> perOnset; for (auto& o : bass.onsets) if (o.second == ch) ++perOnset[o.first];
        int maxStack = 0; for (auto& [t, n] : perOnset) maxStack = std::max (maxStack, n);
        check (bass.perChannel[ch] > 0 && outside == 0 && maxStack == 1, "Bass behaviour turns the chords into one low bass voice ("
               + juce::String (bass.perChannel[ch]) + " notes, " + juce::String (outside) + " outside E1-G3)");
        setParam (p, PID::sec (cp::ChordSection, "behavior"), 0);
    }
    {
        // global Octave: everything but the drums moves
        onlyEnabled ({ cp::MelodySection, cp::DrumsSection });
        auto a = play (300);
        setParam (p, "gOctave", 1);
        auto b = play (300);
        setParam (p, "gOctave", 0);
        auto ma = notesOn (a, cp::MelodySection + 1), mb = notesOn (b, cp::MelodySection + 1);
        auto da = notesOn (a, 10), db = notesOn (b, 10);
        bool up = ! ma.empty() && ma.size() == mb.size();
        for (size_t i = 0; up && i < ma.size(); ++i) if (mb[i] != ma[i] + 12) up = false;
        check (up && da == db, "Octave +1 moves the melody up an octave and leaves the drums alone");
        auto f1 = p.writeSongMidi (outDir.getChildFile ("selftest_oct.mid"));
        check (f1.existsAsFile(), "song MIDI export with the global Octave");
    }
    {
        // templates keep every section's sound (VST state included)
        p.setSectionSynthByName (cp::MelodySection, "Flute");
        p.setSectionSynthByName (cp::DrumsSection, "Medieval War Drums");
        check (p.saveTemplate ("selftest-v7"), "template saved");
        p.setSectionSynthByName (cp::MelodySection, "Concert Harp");
        p.setSectionSynthByName (cp::DrumsSection, "Orchestral Battle Kit");
        juce::String err;
        const bool ok = p.loadTemplate ("selftest-v7", err);
        check (ok && p.sectionSoundLabel (cp::MelodySection).contains ("Flute") && p.getDrumKitName() == "Medieval War Drums",
               "template restores each section's sound and the drum kit (" + p.sectionSoundLabel (cp::MelodySection) + ", " + p.getDrumKitName() + ") " + err);
        p.getUserFolder ("Templates").getChildFile ("selftest-v7.cpgtemplate").deleteFile();

        // a v5 session (Follow on) and a v6 session (Thru All, Pads) migrate
        auto st = p.createStateXml();
        if (auto* params = st->getChildByName (p.apvts.state.getType()))
        {
            for (auto* pe : params->getChildIterator())
                if (pe->getStringAttribute ("id") == "thru") { params->removeChildElement (pe, true); break; }
            for (auto* pe : params->getChildIterator())
                if (pe->getStringAttribute ("id") == "thruSrc") { params->removeChildElement (pe, true); break; }
            auto* old = params->createNewChildElement ("PARAM");
            old->setAttribute ("id", "follow");
            old->setAttribute ("value", 1.0);
        }
        p.restoreStateXml (*st);
        check ((int) rawp ("thru") == (int) cp::Thru::Arp && rawp (PID::sec (cp::DrumsSection, "enabled").toRawUTF8()) < 0.5f,
               "a v5 session (Follow on) opens with Thru Arp and Drums off");
        st = p.createStateXml();
        if (auto* params = st->getChildByName (p.apvts.state.getType()))
        {
            for (auto* pe : params->getChildIterator())
            {
                if (pe->getStringAttribute ("id") == "thru") pe->setAttribute ("value", 5.0);
                if (pe->getStringAttribute ("id") == "cnt_enabled") pe->setAttribute ("value", 1.0);
            }
            for (auto* pe : params->getChildIterator())
                if (pe->getStringAttribute ("id") == "thruSrc") { params->removeChildElement (pe, true); break; }
        }
        p.restoreStateXml (*st);
        check ((int) rawp ("thru") == (int) cp::Thru::All && rawp (PID::sec (cp::CounterSection, "enabled").toRawUTF8()) < 0.5f
               && p.getPattern (cp::CounterSection).empty(), "a v6 session keeps Thru All and turns the old Pads (now Counter) off");
    }
    {
        // saving and exporting stop playback (the editor calls stopPlayback first); exports still render in the background
        onlyEnabled ({ cp::MelodySection, cp::ChordSection, cp::DrumsSection });
        setParam (p, "play", 1);
        run (p, 20);
        auto job = p.prepareAudioJob (outDir.getChildFile ("selftest_bg.wav"));
        juce::String err;
        juce::File out;
        std::thread t ([&] { out = job->run (err); });
        p.stopPlayback();
        run (p, 4);
        auto during = run (p, 200);
        t.join();
        check (out.existsAsFile() && rawp ("play") < 0.5f && during.noteOns == 0,
               "exporting stops PLAY and every note, and the file still renders in the background (" + juce::String (during.noteOns) + " notes after) " + err);
        setParam (p, "latch", 1);
        run (p, 30, [] (int b, juce::MidiBuffer& m) { if (b == 0) m.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0);
                                                      if (b == 2) m.addEvent (juce::MidiMessage::noteOff (1, 60), 0); });
        p.stopPlayback();
        run (p, 4);
        auto latched = run (p, 200);
        p.savePresetFile (outDir.getChildFile ("selftest_v7.cpgpreset"));
        check (latched.noteOns == 0, "stopping playback also ends a latched chord (" + juce::String (latched.noteOns) + " notes after)");
        setParam (p, "latch", 0);
    }
    {
        // the app opens with the settings it had when it closed
        auto& f = p;
        f.forceLastSession = true;
        f.loadLastSession();
        setParam (f, "key", 5); setParam (f, "gOctave", -2); setParam (f, PID::sec (cp::CounterSection, "vol"), -9.0f);
        f.setPattern (cp::CounterSection, cp::makeLinePattern (cp::counterPresets()[3], f.buildSettings().timeSig, 4, cp::kCounterRowOffset, cp::kCounterRows));
        setParam (f, "play", 1);
        f.saveLastSession();
        const auto saved = f.getPattern (cp::CounterSection).toString();
        ChordpeggioProcessor g;
        g.forceLastSession = true;
        g.loadLastSession();
        auto gp = [&g] (const juce::String& id) { return g.apvts.getRawParameterValue (id)->load(); };
        check ((int) gp ("key") == 5 && (int) gp ("gOctave") == -2 && std::abs (gp (PID::sec (cp::CounterSection, "vol")) + 9.0f) < 0.01f
               && g.getPattern (cp::CounterSection).toString() == saved && gp ("play") < 0.5f,
               "a new instance opens with the last session's settings and patterns (and stopped)");
        f.lastSessionFile().deleteFile();
        f.forceLastSession = false;
        setParam (f, "play", 0); setParam (f, "key", 0); setParam (f, "gOctave", 0);
    }
    {
        // presets: drum-style arp / bass lines live in Drums now; Ensemble presets use the v7 features
        bool clean = true;
        for (auto& a : cp::arpPresets()) if (std::string (a.category) == "Battle Drums" || std::string (a.category) == "Percussion") clean = false;
        for (auto& b : cp::bassPresets()) if (std::string (b.category) == "Battle Drums" || std::string (b.category) == "Percussion") clean = false;
        int moved = 0; for (auto& d : cp::drumPresets()) if (std::string (d.category) == "Battle Drums" || std::string (d.category) == "Percussion") ++moved;
        check (clean && moved >= 30, "Battle Drums and Percussion grooves are in the Drums section (" + juce::String (moved) + ")");
        int drumScenes = 0, drumsOk = 0;
        for (auto& f : getFactoryPresets())
            if (f.name.startsWith ("Drums - ") || f.name.startsWith ("Percussion - "))
            {
                ++drumScenes;
                f.apply (p);
                if (rawp (PID::sec (cp::DrumsSection, "enabled").toRawUTF8()) > 0.5f) ++drumsOk;
            }
        check (drumScenes >= 15 && drumsOk + 1 >= drumScenes, "the drum and percussion presets play the Drums section ("
               + juce::String (drumsOk) + "/" + juce::String (drumScenes) + ")");
        check (cp::counterPresets().size() >= 30, "30+ counter melodies (" + juce::String ((int) cp::counterPresets().size()) + ")");
        int ens = 0, ensNew = 0, orchestra = 0, orchOk = 0;
        for (auto& f : getFactoryPresets())
        {
            if (f.name.startsWith ("Ensemble"))
            {
                ++ens;
                f.apply (p);
                if (rawp (PID::sec (cp::CounterSection, "enabled").toRawUTF8()) > 0.5f || rawp ("chordStyle") > 0.5f || rawp ("thruSrc") > 0.5f
                    || rawp ("followTgt") > 0.5f || std::abs (rawp ("gOctave")) > 0.5f) ++ensNew;
                setParam (p, "play", 1);
                auto x = run (p, 120);
                setParam (p, "play", 0); run (p, 10);
                if (x.noteOns == 0) check (false, f.name + " plays");
            }
            if (f.name.startsWith ("Orchestra"))
            {
                ++orchestra;
                f.apply (p);
                if (rawp (PID::sec (cp::CounterSection, "enabled").toRawUTF8()) > 0.5f || rawp (PID::sec (cp::DrumsSection, "enabled").toRawUTF8()) > 0.5f) ++orchOk;
            }
        }
        check (ens >= 15 && ensNew == ens, "v7 Ensemble presets use Counter, chord styles, Thru / Follow or Octave (" + juce::String (ensNew) + "/" + juce::String (ens) + ")");
        check (orchestra >= 10 && orchOk == orchestra, "Orchestra presets use Counter and Drums (" + juce::String (orchOk) + "/" + juce::String (orchestra) + ")");
        std::mt19937 rng (7);
        randomizeAll (p, rng);
        check (rawp (PID::sec (cp::CounterSection, "enabled").toRawUTF8()) > 0.5f && rawp (PID::sec (cp::DrumsSection, "enabled").toRawUTF8()) > 0.5f
               && cp::findDrumKit (p.getDrumKitName().toStdString()) >= 0, "ROLL ALL rolls Counter and Drums too (kit " + p.getDrumKitName() + ")");
    }

    // ---- v8: a section's sound choice changes only that section
    {
        for (int i = 0; i < cp::NumSections; ++i) p.setSectionWantsShared (i, true);
        p.setSectionWantsShared (cp::BassSection, false);
        auto st = p.createStateXml();
        for (int i = 0; i < cp::NumSections; ++i) p.setSectionWantsShared (i, true);
        p.restoreStateXml (*st);
        bool flagsOk = ! p.sectionWantsShared (cp::BassSection);
        for (int i = 0; i < cp::NumSections; ++i) if (i != cp::BassSection && ! p.sectionWantsShared (i)) flagsOk = false;
        check (flagsOk, "each section's own 'use the shared VST' choice is saved and loaded with the session");

        // with a real shared VST loaded (the Linux build of Chordpeggio itself, when it is there)
        auto vstPath = juce::SystemStats::getEnvironmentVariable ("CHORDPEGGIO_TEST_VST3", {});
        if (vstPath.isNotEmpty() && juce::File (vstPath).exists())
        {
            juce::OwnedArray<juce::PluginDescription> found;
            for (auto* fmt : p.instrument.formatManager.getFormats())
                fmt->findAllTypesForFile (found, vstPath);
            juce::String err;
            if (! found.isEmpty() && p.instrument.load (*found[0], err))
            {
                for (int i = 0; i < cp::NumSections; ++i) p.setSectionWantsShared (i, true);
                int onShared = 0; for (int i = 0; i < cp::NumSections; ++i) if (p.sectionOnSharedVst (i)) ++onShared;
                // the user picks a built-in sound for the Melody only
                p.setSectionWantsShared (cp::MelodySection, false);
                p.setSectionSynthByName (cp::MelodySection, "Elven Flute");
                p.setSectionSource (cp::MelodySection, false);   // v10: the built-in synth, not the SoundFont flute
                bool othersKept = p.instrument.isLoaded();
                for (int i = 0; i < cp::NumSections; ++i)
                    if (i != cp::MelodySection && ! p.sectionOnSharedVst (i)) othersKept = false;
                check (onShared == cp::NumSections && ! p.sectionOnSharedVst (cp::MelodySection) && othersKept
                       && p.sectionSoundLabel (cp::MelodySection) == "Elven Flute"
                       && p.sectionSoundLabel (cp::ArpSection).startsWith ("Shared VST"),
                       "changing the Melody's sound leaves every other section on the shared VST");
                // the Arp gets its own VST: the Melody and the others don't change
                if (p.sectionInstrument (cp::ArpSection).load (*found[0], err))
                {
                    bool ok = ! p.sectionOnSharedVst (cp::ArpSection) && p.sectionSoundLabel (cp::ArpSection).startsWith ("VST:")
                              && p.sectionSoundLabel (cp::MelodySection) == "Elven Flute" && p.sectionOnSharedVst (cp::BassSection);
                    check (ok, "loading a VST into the Arp changes only the Arp");
                    p.sectionInstrument (cp::ArpSection).unload();
                }
                // it still plays: Melody on its built-in sound, the rest through the shared VST
                onlyEnabled ({ cp::MelodySection, cp::ArpSection });
                setParam (p, "play", 1);
                auto x = run (p, 60);
                setParam (p, "play", 0); run (p, 10);
                check (x.noteOns > 0, "Melody (built-in) and Arp (shared VST) play together");
                p.instrument.unload();
            }
            else check (false, "could not load the test VST3 " + vstPath + ": " + err);
        }
        else std::printf ("  (skipped the shared-VST check: set CHORDPEGGIO_TEST_VST3 to a VST3 file)\n");
        for (int i = 0; i < cp::NumSections; ++i) p.setSectionWantsShared (i, true);
    }


    // ---- v9: pattern squares, pattern order, Var per pattern, hand-made patterns 2..4
    {
        onlyEnabled ({ cp::MelodySection });
        setParam (p, "bpm", 120);
        setParam (p, PID::sec (cp::MelodySection, "bars"), 1);
        setParam (p, PID::sec (cp::MelodySection, "patterns"), 1);
        for (int k = 0; k < 4; ++k) p.setPatternVar (cp::MelodySection, k, false);
        p.setPatternVar (cp::MelodySection, 0, true);   // Var on pattern 1 only
        p.setOrderText (cp::MelodySection, "1, 2, 1, 3");
        check (p.getOrderText (cp::MelodySection) == "1 2 1 3" && (int) rawp (PID::sec (cp::MelodySection, "patterns").toRawUTF8()) == 3,
               "order '1, 2, 1, 3' is kept as 1 2 1 3 and raises Patterns to 3");
        auto seq = variantTrace (cp::MelodySection, 48000 * 19 / 512);   // ~9.5 bars
        static const int want[] = { 0, 4, 1, 8, 2, 4, 3, 8, 1 };
        bool ok = seq.size() >= 8;
        for (size_t i = 0; i < seq.size() && i < 9; ++i) if (seq[i] != want[i]) ok = false;
        juce::String txt; for (int v : seq) txt << (v / 4 + 1) << (v % 4 ? "V" + juce::String (v % 4) : juce::String()) << " ";
        check (ok, "order 1 2 1 3 plays in that order, Var only on pattern 1: " + txt);

        // a hand-made pattern 2 plays as drawn and survives save / load and undo
        auto mine = cp::makeLinePattern (cp::melodyPresets()[3], p.buildSettings().timeSig, 1, cp::kMelodyRowOffset, cp::kMelodyRows);
        auto made = p.getPatternN (cp::MelodySection, 1);
        check (! p.isPatternOwned (cp::MelodySection, 1) && ! made.empty(), "pattern 2 is made from pattern 1 until it is edited");
        p.setPatternN (cp::MelodySection, 1, mine);
        check (p.isPatternOwned (cp::MelodySection, 1) && p.getPatternN (cp::MelodySection, 1).toString() == mine.toString(),
               "editing pattern 2 makes it your own");
        p.setOrderText (cp::MelodySection, "2");
        auto pr = play (48000 * 4 / 512);
        p.setOrderText (cp::MelodySection, "1 2 1 3");
        check (! pr.notes.empty(), "order '2' plays the hand-made pattern (" + juce::String ((int) pr.notes.size()) + " notes)");
        auto xml = p.createStateXml (false);
        p.clearPatternExtras();
        setParam (p, PID::sec (cp::MelodySection, "patterns"), 1);
        check (! p.isPatternOwned (cp::MelodySection, 1) && p.getOrderText (cp::MelodySection).isEmpty(), "clearing patterns 2-4 and the order");
        p.restoreStateXml (*xml);
        check (p.isPatternOwned (cp::MelodySection, 1) && p.getPatternN (cp::MelodySection, 1).toString() == mine.toString()
               && p.getOrderText (cp::MelodySection) == "1 2 1 3" && p.getPatternVar (cp::MelodySection, 0) && ! p.getPatternVar (cp::MelodySection, 1),
               "the order, the hand-made pattern 2 and each pattern's Var are saved with the session");
        // song MIDI export plays the order with the hand-made pattern
        auto song = p.renderAllSections();
        check (song[(size_t) cp::MelodySection].size() > 0 && p.songQuarters() >= 4.0 * 4 * 2, "song export covers the whole order with its variations ("
               + juce::String (p.songQuarters() / 4.0) + " bars)");
        // undo brings back the order and the pattern
        p.pushUndoSnapshot();
        p.setOrderText (cp::MelodySection, "3 3 1");
        p.resetPatternN (cp::MelodySection, 1);
        p.pushUndoSnapshot();
        p.undo();
        check (p.getOrderText (cp::MelodySection) == "1 2 1 3" && p.isPatternOwned (cp::MelodySection, 1), "undo brings back the order and pattern 2");
        // a v8 session (one Var switch) turns Var on for every pattern
        auto old = p.createStateXml (false);
        if (auto* st = old->getChildByName (p.apvts.state.getType()))
        {
            for (int i = st->getNumChildElements(); --i >= 0;)
                if (st->getChildElement (i)->getStringAttribute ("id").contains ("_var") && ! st->getChildElement (i)->getStringAttribute ("id").endsWith ("varLoop"))
                    st->removeChildElement (st->getChildElement (i), true);
            for (auto* pe : st->getChildIterator())
                if (pe->getStringAttribute ("id") == PID::sec (cp::BassSection, "varLoop")) pe->setAttribute ("value", 1.0);
        }
        p.restoreStateXml (*old);
        check (p.getPatternVar (cp::BassSection, 1) && p.getPatternVar (cp::BassSection, 3) && ! p.getPatternVar (cp::ArpSection, 2),
               "older sessions: their one Var switch now covers every pattern");
        // factory presets start clean: pattern 1 only, plain order
        for (auto& f : getFactoryPresets()) if (f.name.startsWith ("Band")) { f.apply (p); break; }
        check (! p.isPatternOwned (cp::MelodySection, 1) && p.getOrderText (cp::MelodySection).isEmpty() && p.viewPattern[cp::MelodySection] == 0,
               "a factory preset clears the hand-made patterns and the order");
    }

    // ---- v10: SoundFont player, per-track FX, the taiko replaced
    {
        std::printf ("v10: SoundFont + FX\n");
        const bool haveBank = juce::SystemStats::getEnvironmentVariable ("CHORDPEGGIO_SOUNDFONT", {}).isNotEmpty();
        p.waitForSoundFont (20000);
        auto bank = p.getSoundFontBank();
        if (! haveBank) std::printf ("  [skip] no CHORDPEGGIO_SOUNDFONT: SoundFont checks skipped (%s)\n", p.soundFontStatus().toRawUTF8());
        else
        {
            check (bank != nullptr && bank->presets.size() > 128, "factory SoundFont loads: " + p.soundFontStatus());
            p.prepareToPlay (48000, 512);   // the audio thread swaps the new bank in at the next block
            run (p, 2);
            // a factory preset: harp on the arp from the SoundFont, with its FX
            for (auto& f : getFactoryPresets()) if (f.name == "SoundFont + FX - Harp by the Fountain") { f.apply (p); break; }
            check (p.sectionUsesSoundFont (cp::ArpSection) && p.soundFontProgram (cp::ArpSection) == 46
                   && p.sectionSoundLabel (cp::ArpSection).startsWith ("SoundFont:"),
                   "SoundFont preset: the arp plays the bank's harp (" + p.sectionSoundLabel (cp::ArpSection) + ")");
            check (p.getFx (cp::ArpSection).reverbMix > 0.1f && p.getFx (cp::ArpSection).highCutHz < 19000.0f, "the harp gets the Soft Harp & Bells FX");
            setParam (p, "play", 1.0f);
            auto sf = run (p, 300);
            setParam (p, "play", 0.0f);
            run (p, 200);
            check (sf.peak > 0.01f && sf.peak < 1.01f, "SoundFont tracks make sound (peak " + juce::String (sf.peak, 3) + ")");
            // Auto follows the sound: a string sound plays strings, a synth pad stays on the synth
            p.setSectionSynthByName (cp::ChordSection, "String Ensemble");
            p.setSectionSource (cp::ChordSection, true, -1);
            check (p.soundFontProgram (cp::ChordSection) == 48 && p.sectionUsesSoundFont (cp::ChordSection), "Auto: String Ensemble -> GM strings");
            p.setSectionSynthByName (cp::ChordSection, "Moonlit Saw Pad");
            check (! p.sectionUsesSoundFont (cp::ChordSection) && p.sectionWantsSoundFont (cp::ChordSection),
                   "Auto: a synth pad has no SoundFont match and keeps the built-in synth");
            p.setSectionSource (cp::ChordSection, true, 19);
            check (p.sectionUsesSoundFont (cp::ChordSection) && p.sectionSoundLabel (cp::ChordSection).containsIgnoreCase ("organ"),
                   "choosing an instrument by hand: " + p.sectionSoundLabel (cp::ChordSection));
            // drums from the SoundFont: the orchestra kit (timpani) for the medieval war drums
            p.setSectionSynthByName (cp::DrumsSection, "Medieval War Drums");
            p.setSectionSource (cp::DrumsSection, true, -1);
            check (p.soundFontProgram (cp::DrumsSection) == 48, "Drums: the medieval war drums map to the orchestra kit (timpani)");
            // audio export renders the SoundFont and the FX
            auto wav = outDir.getChildFile ("selftest_v10_soundfont.wav");
            wav.deleteFile();
            juce::String e2;
            auto job = p.prepareAudioJob (wav);
            check (job != nullptr && job->tracks.bank != nullptr && job->tracks.usesSoundFont (cp::ArpSection), "audio export takes the SoundFont tracks");
            auto written = job != nullptr ? job->run (e2) : juce::File();
            check (written.existsAsFile() && written.getSize() > 10000, "audio export with SoundFont + FX: " + written.getFileName() + " " + e2);
            // a session remembers the bank it used
            auto sfFile = juce::File (juce::SystemStats::getEnvironmentVariable ("CHORDPEGGIO_SOUNDFONT", {}));
            auto copy = outDir.getChildFile ("Selftest Bank.sf2");
            sfFile.copyFileTo (copy);
            p.loadSoundFont (copy.getFullPathName());
            p.waitForSoundFont (20000);
            auto xml = p.createStateXml (false);
            check (xml->getStringAttribute ("soundFont") == copy.getFullPathName() && p.soundFontStatus().startsWith ("Selftest Bank"),
                   "a loaded .sf2 is used and saved with the session");
            p.loadSoundFont ({});
            p.waitForSoundFont (20000);
            check (p.soundFontStatus().startsWith ("GeneralUser"), "Factory bank button goes back to GeneralUser GS");
            p.loadSoundFont (outDir.getChildFile ("missing.sf2").getFullPathName());
            p.waitForSoundFont (20000);
            check (p.getSoundFontBank() == nullptr && ! p.sectionUsesSoundFont (cp::ArpSection), "a missing .sf2: tracks fall back to the built-in synth");
            p.loadSoundFont ({});
            p.waitForSoundFont (20000);
            copy.deleteFile();
        }
        // FX: a reverb tail rings on after the notes stop; dry it stops
        resetToDefaults (p);
        p.setSectionSource (cp::ArpSection, false);
        p.setSectionSynthByName (cp::ArpSection, "Concert Harp");
        p.setFx (cp::ArpSection, cp::FxSettings());
        auto tailOf = [&] (bool wet)
        {
            cp::FxSettings f;
            if (wet) { f.reverbMix = 0.6f; f.reverbSize = 0.95f; f.delayMix = 0.5f; f.delayFeedback = 0.6f; }
            p.setFx (cp::ArpSection, f);
            run (p, 20);
            run (p, 60, [] (int b, juce::MidiBuffer& m)
            {
                if (b == 1) for (int n : { 60, 64, 67 }) m.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0);
                if (b == 40) for (int n : { 60, 64, 67 }) m.addEvent (juce::MidiMessage::noteOff (1, n), 0);
            });
            setParam (p, PID::sec (cp::ArpSection, "mute"), 0.0f);
            run (p, 140);                       // the harp's own ring dies away
            return run (p, 60).peak;            // what's left: the FX tail
        };
        const float dry = tailOf (false), wet = tailOf (true);
        check (wet > dry * 3.0f && wet > 1e-4f, "FX: delay + reverb ring on after the notes (dry " + juce::String (dry, 5) + ", wet " + juce::String (wet, 5) + ")");
        {
            cp::FxSettings f; f.unisonVoices = 3; f.chorusMix = 0.4f; f.lowDb = 4; f.highCutHz = 6000;
            p.setFx (cp::CounterSection, f);
            auto back = p.getFx (cp::CounterSection);
            check (back.unisonVoices == 3 && std::abs (back.chorusMix - 0.4f) < 0.01f && std::abs (back.highCutHz - 6000) < 2.0f, "FX settings round trip through the parameters");
            auto st = p.createStateXml (false);
            ChordpeggioProcessor p3;
            p3.restoreStateXml (*st);
            check (p3.getFx (cp::CounterSection).unisonVoices == 3, "FX are saved with the session");
            p.setFx (cp::CounterSection, {});
            p.pushUndoSnapshot();
            p.setFx (cp::CounterSection, f);
            p.pushUndoSnapshot();
            p.undo();
            check (p.getFx (cp::CounterSection).unisonVoices == 1, "Undo takes an FX change back");
        }
        // the taiko is gone: old sessions get the medieval war drums
        check (p.setSectionSynthByName (cp::DrumsSection, "Taiko Ensemble") == false || p.getDrumKitName() == "Medieval War Drums",
               "old Taiko Ensemble kit name loads the Medieval War Drums");
        p.setSectionSynthByName (cp::DrumsSection, "Medieval War Drums");
        check (p.getDrumKitName() == "Medieval War Drums" && cp::findSynthPreset ("Taiko War Drum") != nullptr
               && cp::findSynthPreset ("Concert Timpani") != nullptr, "Medieval War Drums kit + timpani (taiko sessions still load)");
        // v9 sessions: real instruments move to the SoundFont with matching FX
        {
            auto st = p.createStateXml (false);
            st->setAttribute ("version", 9);
            st->setAttribute ("synthPreset4", "Tuba");
            if (auto* params = st->getChildByName (p.apvts.state.getType()))
            {
                juce::Array<juce::XmlElement*> drop;   // v9 had no source or FX parameters
                for (auto* pe : params->getChildIterator())
                {
                    auto id = pe->getStringAttribute ("id");
                    if (id.endsWith ("_src") || id.endsWith ("_sfprog") || id.contains ("_fx")) drop.add (pe);
                }
                for (auto* d : drop) params->removeChildElement (d, true);
            }
            ChordpeggioProcessor p4;
            p4.restoreStateXml (*st);
            check (p4.sectionWantsSoundFont (cp::BassSection) && p4.getFx (cp::BassSection).reverbMix > 0.0f,
                   "a v9 session: the tuba plays from the SoundFont, with FX");
        }
    }

    // ---- v11: Rhythm + Harmony per track, the Sound Enhancer, the new presets
    {
        std::printf ("v11: Rhythm, Harmony, Sound Enhancer\n");
        resetToDefaults (p);
        for (int s : { 0, 1, 3, 4, 5 })
            check (p.apvts.getParameter (PID::sec (s, "rhy")) != nullptr && p.apvts.getParameter (PID::sec (s, "harmType")) != nullptr,
                   sectionName (s) + ": Rhythm and Harmony switches");
        check (p.apvts.getParameter ("mEnhOn") != nullptr && p.apvts.getParameter ("mEnhPreset") != nullptr && p.apvts.getParameter ("mEnhAmt") != nullptr,
               "master Sound Enhancer parameters");
        auto countMelody = [&]
        {
            for (int s = 0; s < cp::NumSections; ++s) setParam (p, PID::sec (s, "solo"), s == cp::MelodySection ? 1.0f : 0.0f);
            setParam (p, "play", 1);
            auto rr = run (p, 400);
            setParam (p, "play", 0);
            run (p, 20);
            return rr;
        };
        setParam (p, PID::sec (cp::MelodySection, "enabled"), 1.0f);
        auto plain = countMelody();
        setParam (p, PID::sec (cp::MelodySection, "harm"), 1.0f);
        setParam (p, PID::sec (cp::MelodySection, "harmType"), 0.0f);
        auto harm = countMelody();
        check (plain.noteOns > 4 && harm.noteOns >= plain.noteOns * 3 / 2,
               "Harmony on: the melody plays harmony notes (" + juce::String (plain.noteOns) + " -> " + juce::String (harm.noteOns) + ")");
        setParam (p, PID::sec (cp::MelodySection, "harm"), 0.0f);
        setParam (p, PID::sec (cp::MelodySection, "rhy"), 1.0f);
        setParam (p, PID::sec (cp::MelodySection, "rhyType"), 1.0f);   // straight 16ths
        auto rhy = countMelody();
        check (rhy.noteOns > plain.noteOns * 3 / 2, "Rhythm on (16ths): the melody re-plays its notes in rhythm (" + juce::String (rhy.noteOns) + ")");
        setParam (p, PID::sec (cp::MelodySection, "rhy"), 0.0f);
        for (int s = 0; s < cp::NumSections; ++s) setParam (p, PID::sec (s, "solo"), 0.0f);
        // the enhancer changes the sound; amount 0 leaves it alone
        auto loud = [&] (bool on, float preset)
        {
            setParam (p, "mEnhOn", on ? 1.0f : 0.0f);
            setParam (p, "mEnhPreset", preset);
            setParam (p, "play", 1);
            run (p, 100);
            auto rr = run (p, 300);
            setParam (p, "play", 0);
            run (p, 200);
            return rr.peak;
        };
        setParam (p, "mEnhAmt", 1.0f);
        const float off = loud (false, 0), epic = loud (true, 5);
        check (epic > 0.01f && std::abs (epic - off) > 0.01f, "Sound Enhancer 'Epic Loud' changes the master (" + juce::String (off, 3) + " -> " + juce::String (epic, 3) + ")");
        // pans are spread out by default
        check (p.apvts.getRawParameterValue (PID::sec (cp::ArpSection, "pan"))->load() > 0.1f
               && p.apvts.getRawParameterValue (PID::sec (cp::ChordSection, "pan"))->load() < -0.1f, "default pans spread the tracks out");
        int themed = 0, withRhy = 0, withHarm = 0;
        for (auto& f : getFactoryPresets())
            if (f.name.startsWith ("Spooky") || f.name.startsWith ("Monster Intro") || f.name.startsWith ("Cozy") || f.name.startsWith ("Ambient")
                || f.name.startsWith ("Rhythm") || f.name.startsWith ("Harmony") || f.name.startsWith ("Battle") || f.name.startsWith ("Royal") || f.name.startsWith ("Elven"))
            {
                f.apply (p);
                ++themed;
                for (int s = 0; s < cp::NumSections; ++s)
                {
                    withRhy += p.apvts.getRawParameterValue (PID::sec (s, "rhy"))->load() > 0.5f;
                    withHarm += p.apvts.getRawParameterValue (PID::sec (s, "harm"))->load() > 0.5f;
                }
            }
        check (themed >= 30 && withRhy >= 4 && withHarm >= 4, "v11 theme presets load (" + juce::String (themed) + ", " + juce::String (withRhy)
               + " rhythm tracks, " + juce::String (withHarm) + " harmony tracks)");
        // the big dice sometimes turns on Rhythm / Harmony and always the enhancer
        std::mt19937 rng (11);
        int dr = 0, dh = 0, de = 0;
        for (int i = 0; i < 30; ++i)
        {
            randomizeAll (p, rng);
            for (int s = 0; s < cp::NumSections; ++s)
            {
                dr += p.apvts.getRawParameterValue (PID::sec (s, "rhy"))->load() > 0.5f;
                dh += p.apvts.getRawParameterValue (PID::sec (s, "harm"))->load() > 0.5f;
            }
            de += p.apvts.getRawParameterValue ("mEnhOn")->load() > 0.5f;
        }
        check (dr > 0 && dh > 0 && de == 30, "ROLL ALL: rhythm " + juce::String (dr) + ", harmony " + juce::String (dh) + ", enhancer " + juce::String (de) + "/30");
    }

    // ---- v12: 6 song patterns, "Plays in" per track, modal + granular synth presets
    {
        std::printf ("v12: song patterns, Plays in, modal and granular sounds\n");
        resetToDefaults (p);
        bool params = p.apvts.getParameter ("songSync") != nullptr && p.apvts.getParameter ("songParts") != nullptr;
        for (int s = 0; s < cp::NumSections; ++s)
        {
            for (int k = 1; k <= 6; ++k) params &= p.apvts.getParameter (PID::sec (s, "in" + juce::String (k))) != nullptr;
            auto* pat = dynamic_cast<juce::RangedAudioParameter*> (p.apvts.getParameter (PID::sec (s, "patterns")));
            params &= pat != nullptr && (int) pat->getNormalisableRange().end == 6;
        }
        check (params, "Song switch, song length and Plays in 1-6 on every track; up to 6 patterns");

        auto apply = [&] (const char* name)
        {
            for (auto& fp : getFactoryPresets()) if (fp.name == juce::String (name)) { fp.apply (p); return true; }
            return false;
        };
        int songs = 0, modal = 0, gran = 0;
        for (auto& fp : getFactoryPresets())
        {
            songs += fp.name.startsWith ("Song - ");
            modal += fp.name.startsWith ("Modal - ");
            gran += fp.name.startsWith ("Granular - ");
        }
        check (songs >= 6 && modal >= 5 && gran >= 5, "v12 presets: " + juce::String (songs) + " songs, " + juce::String (modal) + " modal, " + juce::String (gran) + " granular");

        // the melody starts in song pattern 2
        check (apply ("Song - Wizard's Cottage, Melody from 2"), "load Song - Wizard's Cottage, Melody from 2");
        const double songQ = p.songQuarters(), partQ = songQ / 6.0;
        auto melody = p.renderSectionNotes (cp::MelodySection);
        auto chordsN = p.renderSectionNotes (cp::ChordSection);
        double firstMel = 1e9; for (auto& n : melody) firstMel = std::min (firstMel, n.startQ);
        double firstChord = 1e9; for (auto& n : chordsN) firstChord = std::min (firstChord, n.startQ);
        check (! melody.empty() && firstMel >= partQ - 1e-3 && firstChord < partQ,
               "song export: chords from the start, the melody comes in at pattern 2 (" + juce::String (firstMel / 4.0, 2) + " of "
               + juce::String (songQ / 4.0, 1) + " bars)");
        check (p.getOrderText (cp::MelodySection).removeCharacters (" ") == "123234", "song presets use intro / verse / chorus / ending patterns");

        // the arp plays only in song patterns 2 and 4
        check (apply ("Song - Mummy's Tomb, Arp in 2 and 4"), "load Song - Mummy's Tomb, Arp in 2 and 4");
        bool arpOk = true; int arpNotes = 0;
        const double pq2 = p.songQuarters() / 6.0;
        for (auto& n : p.renderSectionNotes (cp::ArpSection))
        {
            int part = (int) ((n.startQ + 1e-4) / pq2);
            arpOk &= part == 1 || part == 3; ++arpNotes;
        }
        check (arpOk && arpNotes > 0, "Plays in: the arp only plays in song patterns 2 and 4 (" + juce::String (arpNotes) + " notes)");

        // order text can use patterns 5 and 6, and the state keeps it all
        setParam (p, PID::sec (cp::BassSection, "patterns"), 6);
        p.setOrderText (cp::BassSection, "1 6 5");
        check (p.getOrderText (cp::BassSection).removeCharacters (" ") == "165", "pattern order can use patterns 5 and 6");
        juce::MemoryBlock st; p.getStateInformation (st);
        ChordpeggioProcessor q; q.setStateInformation (st.getData(), (int) st.getSize());
        check (q.getOrderText (cp::BassSection).removeCharacters (" ") == "165"
               && q.apvts.getRawParameterValue (PID::sec (cp::ArpSection, "in1"))->load() < 0.5f
               && q.apvts.getRawParameterValue (PID::sec (cp::ArpSection, "in2"))->load() > 0.5f
               && q.apvts.getRawParameterValue ("songSync")->load() > 0.5f,
               "session round trip keeps Plays in, Song and the 6-pattern order");
        // a session saved before v12 keeps the old free-running patterns
        if (auto xml = juce::AudioProcessor::getXmlFromBinary (st.getData(), (int) st.getSize()))
        {
            xml->setAttribute ("version", 11);
            juce::MemoryBlock old; juce::AudioProcessor::copyXmlToBinary (*xml, old);
            ChordpeggioProcessor o; o.setStateInformation (old.getData(), (int) old.getSize());
            check (o.apvts.getRawParameterValue ("songSync")->load() < 0.5f, "a v11 session loads with Song off (patterns run as before)");
        }

        // the new sounds stay on the built-in synth and make sound
        for (const char* nm : { "Modal - Bell Tower", "Granular - Aurora" })
        {
            check (apply (nm), juce::String ("load ") + nm);
            check (p.getSectionSynthName (cp::ArpSection).startsWith ("Modal") && p.getSectionSynthName (cp::ChordSection).startsWith ("Granular"),
                   juce::String (nm) + ": arp " + p.getSectionSynthName (cp::ArpSection) + ", pad " + p.getSectionSynthName (cp::ChordSection));
        }
        setParam (p, "sound", 1);
        setParam (p, "play", 1);
        juce::AudioBuffer<float> buf (2, 512); juce::MidiBuffer mb; float peak = 0;
        p.prepareToPlay (44100, 512);
        for (int i = 0; i < 300; ++i) { buf.clear(); mb.clear(); p.processBlock (buf, mb); peak = std::max (peak, buf.getMagnitude (0, 512)); }
        setParam (p, "play", 0);
        check (peak > 0.02f && peak < 1.5f, "Granular - Aurora plays the modal chimes over the granular pad (peak " + juce::String (peak, 3) + ")");

        // the big dice sometimes arranges a song
        std::mt19937 rng (12);
        int arranged = 0;
        for (int i = 0; i < 30; ++i)
        {
            randomizeAll (p, rng);
            bool any = false;
            for (int s = 0; s < cp::NumSections; ++s)
                for (int k = 1; k <= 6; ++k) any |= p.apvts.getRawParameterValue (PID::sec (s, "in" + juce::String (k)))->load() < 0.5f;
            arranged += any;
        }
        check (arranged > 0 && arranged < 30, "ROLL ALL arranges a song some of the time (" + juce::String (arranged) + "/30)");
    }

    // ---- v13: bells and plucks on the modal synth, dice styles, style themes
    {
        std::printf ("v13: modal bells & plucks, dice styles, style themes\n");
        auto apply = [&] (const juce::String& name)
        {
            for (auto& fp : getFactoryPresets()) if (fp.name == name) { fp.apply (p); return true; }
            return false;
        };
        check (p.apvts.getParameter ("preferModal") != nullptr && p.apvts.getParameter ("diceStyle") != nullptr, "Modal Bells & Plucks switch and dice Style");
        setParam (p, "preferModal", 1);
        const bool harpLoaded = apply ("Init - Harp & Strings");
        check (harpLoaded && p.getSectionSynthName (cp::ArpSection) == "Modal Concert Harp" && ! p.sectionWantsSoundFont (cp::ArpSection),
               "a harp preset plays the modal harp on the built-in synth (" + p.getSectionSynthName (cp::ArpSection) + ")");
        p.setSectionSynthByName (cp::MelodySection, "Celesta");
        check (p.getSectionSynthName (cp::MelodySection) == "Modal Celesta", "picking Celesta gives the modal celesta");
        p.setSectionSynthByName (cp::MelodySection, "French Horns");
        check (p.getSectionSynthName (cp::MelodySection) == "French Horns", "other sounds stay as picked");
        setParam (p, "preferModal", 0);
        apply ("Init - Harp & Strings");
        check (p.getSectionSynthName (cp::ArpSection) == "Concert Harp", "Modal Bells & Plucks off: the older harp");
        setParam (p, "preferModal", 1);

        // styles
        auto names = diceStyleNames();
        auto problems = diceStyleProblems();
        for (auto& pr : problems) std::printf ("    %s\n", pr.toRawUTF8());
        check (names.size() >= 19 && problems.isEmpty(), "dice styles: " + juce::String (names.size() - 1) + " styles, every category and sound exists");
        bool soundsOk = true, bpmOk = true; int rolls = 0, drumsOnInAmbient = 0, modalArps = 0;
        std::mt19937 rng (13);
        for (int st = 1; st < names.size(); ++st)
            for (int k = 0; k < 3; ++k)
            {
                setParam (p, "diceStyle", (float) st);
                auto text = randomizeAll (p, rng);
                ++rolls;
                for (int s : { (int) cp::MelodySection, (int) cp::ArpSection, (int) cp::ChordSection, (int) cp::BassSection, (int) cp::CounterSection })
                {
                    auto allowed = diceStyleSounds (st, s);
                    // a pick may have been swapped for its modal version
                    juce::StringArray ok (allowed);
                    for (auto& a : allowed) ok.add (p.preferredSound (a));
                    if (! ok.contains (p.getSectionSynthName (s))) { soundsOk = false; std::printf ("    %s %d: %s\n", names[st].toRawUTF8(), s, p.getSectionSynthName (s).toRawUTF8()); }
                }
                modalArps += p.getSectionSynthName (cp::ArpSection).startsWith ("Modal");
                const float bpm = p.apvts.getRawParameterValue ("bpm")->load();
                if (! text.contains (names[st])) bpmOk = false;
                if (names[st] == "Relaxing Ambient" || names[st] == "Sorrow & Lament")
                    drumsOnInAmbient += p.apvts.getRawParameterValue (PID::sec (cp::DrumsSection, "enabled"))->load() > 0.5f;
                if (names[st] == "Relaxing Ambient" && bpm > 80.5f) bpmOk = false;
                if (names[st] == "Battle & War" && bpm < 119.5f) bpmOk = false;
            }
        check (soundsOk, "styled rolls use the style's sounds (" + juce::String (rolls) + " rolls)");
        check (bpmOk && drumsOnInAmbient == 0, "styled rolls: tempo in the style's range, no drums in ambient and laments");
        check (modalArps > rolls / 3, "styled rolls often play the arp on modal bells and plucks (" + juce::String (modalArps) + "/" + juce::String (rolls) + ")");
        setParam (p, "diceStyle", 0);

        // the style themes
        int themes = 0, withModal = 0, songs = 0;
        juce::StringArray seen; bool unique = true;
        for (auto& fp : getFactoryPresets()) { if (seen.contains (fp.name)) { unique = false; std::printf ("    duplicate %s\n", fp.name.toRawUTF8()); } seen.add (fp.name); }
        for (auto& fp : getFactoryPresets())
        {
            static const juce::StringArray v13Names = {
                "Undead - Lich King's Crypt", "Undead - Dancing Skeletons", "Undead - Vampire's Masquerade", "Undead - Phantom Ship", "Dungeon FX - Dripping Cavern", "Dungeon FX - Treasure Vault", "Dungeon FX - Trap Room", "Dungeon FX - Hidden Rune Door", "Dungeon FX - Torchlit Labyrinth", "Monster - Troll Toll Bridge", "Monster - Spider Queen's Nest", "Monster - Ogre Warlord", "Monster - Wyvern Peaks", "Monster - Minotaur's Maze", "Monster - Hydra Battle", "Monster - Kraken from the Deep", "Monster - Golem Awakens", "Monster - Werewolf Moonrise", "Monster - Lizardmen Ambush", "Monster - Cyclops Cave", "Monster - Gorgon's Lair", "Monster - Treant Awakening", "Monster - Dragon's Hoard Fury", "Monster - Swamp Bog Lurker", "Royal - Coronation Day", "Royal - Midnight Ballroom", "Royal - Queen's Garden Party", "Royal - Knight's Tournament Day", "Battle - Siege of the Citadel", "Battle - Lancers at Full Gallop", "Boss - The Dark Lord Rises", "Heroic - Legend Begins", "Tavern - Mead Hall Night", "Village - Harvest Festival", "Elven - Moon Elf Sanctum", "Magic - Wizard's Tower", "Magic - Spell Duel", "Cutscene - Prophecy Revealed", "Ambient - Crystal Grotto", "Ambient - Starlit Camp", "Ambient - Temple Garden Rain", "Ambient - Frozen Peaks", "Ambient - Ancient Ruins Dusk", "Cozy - Potion Shop", "Treasure - Quest Complete Fanfare", "Sea - Sails at Dawn", "Sorrow - Fallen Comrade", "Baroque - Fugue for the Court", "Desert - Silk Road Caravan", "Spooky - Witch's Cauldron Night" };
            if (! v13Names.contains (fp.name)) continue;
            fp.apply (p);
            ++themes;
            bool modal = false;
            for (int s = 0; s < cp::NumSections; ++s)
                modal |= p.apvts.getRawParameterValue (PID::sec (s, "enabled"))->load() > 0.5f && (p.getSectionSynthName (s).startsWith ("Modal") || p.getSectionSynthName (s).startsWith ("Granular"));
            withModal += modal;
            if (! modal) std::printf ("    no modal sound: %s\n", fp.name.toRawUTF8());
            songs += p.apvts.getRawParameterValue ("songParts")->load() > 0.5f;
        }
        check (unique, "every factory preset has its own name");
        check (themes == 50 && withModal >= 40 && songs >= 35,
               "50 style themes load, most with modal or granular sounds (" + juce::String (withModal) + "), " + juce::String (songs) + " arranged as songs");
    }

    std::printf ("%s (%d failures)\n", failures ? "SELF-TEST FAILED" : "All plugin checks passed", failures);
    return failures ? 1 : 0;
}
