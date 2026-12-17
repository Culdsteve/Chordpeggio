// Command-line renderer: produces audio + MIDI demos from the Chordpeggio engine
// and runs a few sanity checks. Usage: chordpeggio_render <output-folder>
#include "../Source/Engine/OfflineRender.h"
#include "../Source/Engine/Presets.h"
#include <cstdio>
#include <fstream>
#include <random>
#include <string>
#include <cmath>

using namespace cp;

static int findArp (const char* name)
{
    auto& p = arpPresets();
    for (size_t i = 0; i < p.size(); ++i) if (std::string (p[i].name) == name) return (int) i;
    return 0;
}
static int findProg (const char* name)
{
    auto& p = chordProgressions();
    for (size_t i = 0; i < p.size(); ++i) if (std::string (p[i].name) == name) return (int) i;
    return 0;
}
static int findRhythm (const char* name)
{
    auto& p = chordRhythms();
    for (size_t i = 0; i < p.size(); ++i) if (std::string (p[i].name) == name) return (int) i;
    return 0;
}
static const SynthParams& synth (const char* name)
{
    for (auto& p : synthPresets()) if (std::string (p.name) == name) return p.params;
    return synthPresets().front().params;
}

static void save (const std::string& path, const std::vector<uint8_t>& bytes)
{
    std::ofstream f (path, std::ios::binary);
    f.write ((const char*) bytes.data(), (std::streamsize) bytes.size());
}

struct Demo
{
    std::string file;
    EngineSettings s;
    std::array<Pattern, NumSections> pats;
    std::vector<int> held;
    int bars = 4;
    const char* synthName;
};

static void setArp (Demo& d, const char* preset, int bars)
{
    auto& p = arpPresets()[(size_t) findArp (preset)];
    d.s.section[ArpSection].rate = p.rate;
    d.s.section[ArpSection].bars = bars;
    d.pats[ArpSection] = makeArpPattern (p, d.s.timeSig, bars);
}
static void setChords (Demo& d, const char* prog, const char* rhythm)
{
    int bars = 4;
    d.pats[ChordSection] = makeChordPattern (chordProgressions()[(size_t) findProg (prog)],
                                             chordRhythms()[(size_t) findRhythm (rhythm)],
                                             d.s.timeSig, d.s.section[ChordSection].rate, bars);
    d.s.section[ChordSection].bars = bars;
}

static void normalize (std::vector<float>& l, std::vector<float>& r)
{
    float peak = 1e-6f;
    for (size_t i = 0; i < l.size(); ++i) peak = std::max (peak, std::max (std::abs (l[i]), std::abs (r[i])));
    float g = 0.89f / peak;
    for (size_t i = 0; i < l.size(); ++i) { l[i] *= g; r[i] *= g; }
}

static int failures = 0;
static void check (bool ok, const char* what)
{
    std::printf ("  [%s] %s\n", ok ? "ok" : "FAIL", what);
    if (! ok) ++failures;
}

static void runChecks()
{
    std::printf ("Sanity checks\n");
    check (noteName (60) == "C4", "note names");
    check (snapToScale (61, 0, 0) == 60, "scale lock snaps C# to C in C major");
    check (chordName (60, 0, 5, ChordType::Triad) == "Am", "vi in C major is Am");
    check (chordName (60, 0, 4, ChordType::Seventh) == "G7", "V7 in C major is G7");
    check (chordName (60, 0, 6, ChordType::Seventh) == "Bm7b5", "vii7 in C major is Bm7b5");

    // Arp up over C-E-G for one bar of 16ths -> 16 notes, starting at C4
    Demo d; d.s.section[ChordSection].enabled = false;
    setArp (d, "Up", 1);
    auto notes = renderNotes (d.s, d.pats, { 60, 64, 67 }, 4.0);
    check (notes.size() == 16, "arp Up plays 16 sixteenth notes per bar");
    check (! notes.empty() && notes[0].note == 60 && notes[3].note == 72, "arp rows wrap upward through octaves");

    // Follow: chord progression drives arp pool
    Demo f; setArp (f, "Up", 1); setChords (f, "Pop I-V-vi-IV", "Whole");
    auto fn = renderNotes (f.s, f.pats, { 60 }, 16.0);
    bool secondBarIsG = false;
    for (auto& n : fn) if (std::abs (n.startQ - 4.0) < 1e-3) secondBarIsG = (n.note % 12 == 7);
    check (secondBarIsG, "Follow: bar 2 arpeggiates the V chord (G)");

    // Chord only
    Demo c; c.s.section[ArpSection].enabled = false; setChords (c, "Pop I-V-vi-IV", "Whole");
    auto cn = renderNotes (c.s, c.pats, { 60 }, 16.0);
    check (cn.size() == 12, "chord section plays 4 triads (12 notes)");

    // Follow off: both sound
    Demo b; b.s.follow = false; setArp (b, "Up", 1); setChords (b, "Pop I-V-vi-IV", "Whole");
    auto bn = renderNotes (b.s, b.pats, { 60, 64, 67 }, 4.0);
    check (bn.size() == 16 + 3, "Follow off: arp and chord play separately");

    // Record: capture what you hear and quantize it
    Engine e; e.settings.section[ChordSection].enabled = false;
    e.settings.bpm = 120; e.settings.syncToHost = false;
    e.patterns[ArpSection] = makeArpPattern (arpPresets()[0], e.settings.timeSig, 1);
    e.settings.section[RecordSection].bars = 1;
    e.prepare (48000);
    e.requestRecord();
    std::vector<MidiEvent> in, out;
    HostInfo host;
    for (int blk = 0; blk < 200; ++blk)
    {
        in.clear();
        if (blk == 3) { in.push_back (MidiEvent::noteOn (1, 60, 100, 17)); in.push_back (MidiEvent::noteOn (1, 64, 100, 17)); in.push_back (MidiEvent::noteOn (1, 67, 100, 17)); }
        e.process (in, 512, host, out);
    }
    check (e.getRecState() == Engine::RecState::Idle, "recording stops after its bar count");
    check (e.patterns[RecordSection].notes.size() == 16, "record captured the 16 arp notes");
}

int main (int argc, char** argv)
{
    runChecks();
    std::string dir = argc > 1 ? argv[1] : ".";
    std::vector<Demo> demos;

    { Demo d; d.file = "01_arp_up_glass_pluck"; d.s.section[ChordSection].enabled = false; d.s.bpm = 118;
      setArp (d, "Up-Down", 1); d.held = { 57, 60, 64 }; d.synthName = "Glass Pluck"; demos.push_back (d); }

    { Demo d; d.file = "02_follow_cascade_pop"; d.s.bpm = 124;
      setArp (d, "Cascade", 1); setChords (d, "Pop I-V-vi-IV", "Whole"); d.held = { 60 };
      d.synthName = "Trance Pluck"; demos.push_back (d); }

    { Demo d; d.file = "03_chords_charleston_7ths"; d.s.bpm = 100; d.s.section[ArpSection].enabled = false;
      d.s.chordType = ChordType::Seventh; d.s.voicing = Voicing::Open;
      setChords (d, "Circle vi-ii-V-I", "Charleston"); d.held = { 60 }; d.synthName = "FM E-Piano"; demos.push_back (d); }

    { Demo d; d.file = "04_fantasy_epic_minor"; d.s.bpm = 110; d.s.scale = 1; d.s.key = 9; // A minor
      setArp (d, "Fantasy", 1); setChords (d, "Epic i-VI-III-VII", "Whole"); d.held = { 57 };
      d.s.section[ArpSection].octave = 0; d.synthName = "Dream Keys"; demos.push_back (d); }

    { Demo d; d.file = "05_generated"; d.s.bpm = 128; std::mt19937 rng (7);
      d.s.section[ArpSection].bars = 2;
      d.pats[ArpSection] = generateArp (rng, d.s.timeSig, Rate::Sixteenth, 2);
      d.pats[ChordSection] = generateChords (rng, d.s.timeSig, d.s.section[ChordSection].rate, 4);
      d.held = { 62 }; d.synthName = "Wavetable Morph"; d.s.section[ArpSection].swing = 0.12f; demos.push_back (d); }

    { Demo d; d.file = "06_follow_off_pad_plus_arp"; d.s.bpm = 96; d.s.follow = false;
      setArp (d, "Pinky Up", 1); setChords (d, "Sad vi-IV-I-V", "Whole");
      d.s.section[ChordSection].octave = -1; d.s.section[ChordSection].velocity = 0.6f;
      d.held = { 64, 67, 71 }; d.synthName = "Celesta"; demos.push_back (d); }

    { Demo d; d.file = "07_trance_gate_supersaw"; d.s.bpm = 138; d.s.scale = 1; d.s.key = 2;
      setArp (d, "Trance Gate", 1); setChords (d, "Dark i-VI-iv-v", "Whole"); d.held = { 50 };
      d.s.section[ArpSection].gate = 0.6f; d.synthName = "Big Chords"; demos.push_back (d); }

    { Demo d; d.file = "08_acid_bassline"; d.s.bpm = 126; d.s.scale = 10; d.s.key = 4;
      d.s.section[ChordSection].enabled = false; setArp (d, "Bassline", 1); d.held = { 40, 47 };
      d.s.section[ArpSection].swing = 0.2f; d.synthName = "Acid Bass"; demos.push_back (d); }

    std::printf ("\nRendering demos to %s\n", dir.c_str());
    for (auto& d : demos)
    {
        double quarters = d.bars * d.s.timeSig.quartersPerBar() * 2; // two passes of a 4-bar loop
        std::vector<float> l, r;
        renderAudio (d.s, d.pats, synth (d.synthName), d.held, quarters, 44100, 2.5, l, r);
        float peak = 0; for (auto x : l) peak = std::max (peak, std::abs (x));
        normalize (l, r);
        save (dir + "/" + d.file + ".wav", writeWav (l, r, 44100));
        auto notes = renderNotes (d.s, d.pats, d.held, quarters);
        save (dir + "/" + d.file + ".mid", writeMidiFile (notes, d.s.bpm, d.s.timeSig));
        std::printf ("  %-32s %5zu notes  peak %.2f  synth: %s\n", d.file.c_str(), notes.size(), peak, d.synthName);
    }

    // Record demo: capture demo 2's output, quantized, then replay it on another synth.
    {
        auto& src = demos[1];
        double quarters = 16;
        auto notes = renderNotes (src.s, src.pats, src.held, quarters);
        EngineSettings s = src.s;
        s.section[RecordSection].rate = Rate::Sixteenth;
        s.section[RecordSection].bars = 4;
        std::array<Pattern, NumSections> pats;
        pats[RecordSection] = notesToRecordPattern (notes, rateToQuarters (Rate::Sixteenth));
        std::vector<float> l, r;
        renderAudio (s, pats, synth ("Crystal Bell"), {}, quarters * 2, 44100, 2.5, l, r, true);
        normalize (l, r);
        save (dir + "/09_recorded_take_replayed.wav", writeWav (l, r, 44100));
        save (dir + "/09_recorded_take_replayed.mid", writeMidiFile (notes, s.bpm, s.timeSig));
        std::printf ("  %-32s %5zu notes  synth: Crystal Bell (record playback)\n", "09_recorded_take_replayed", notes.size());
    }

    std::printf ("\n%s (%d failures)\n", failures ? "CHECKS FAILED" : "All checks passed", failures);
    return failures ? 1 : 0;
}
