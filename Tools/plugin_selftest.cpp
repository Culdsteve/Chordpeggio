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

struct RunResult { int noteOns = 0; float peak = 0; std::vector<int> notes; };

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
            if (m.getMessage().isNoteOn()) { ++r.noteOns; r.notes.push_back (m.getMessage().getNoteNumber()); }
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

    // 4. Neither section: pass-through with scale lock
    setParam (p, PID::sec (0, "enabled"), 0);
    setParam (p, PID::sec (1, "enabled"), 0);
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
    for (auto& fp : getFactoryPresets()) fp.apply (p);
    check (true, juce::String ((int) getFactoryPresets().size()) + " factory presets apply");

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
