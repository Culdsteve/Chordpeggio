// Headless test of the real plugin processor: MIDI in -> MIDI out + audio, Follow,
// recording, presets, MIDI import/export and audio export.
#include <JuceHeader.h>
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

    std::printf ("%s (%d failures)\n", failures ? "SELF-TEST FAILED" : "All plugin checks passed", failures);
    return failures ? 1 : 0;
}
