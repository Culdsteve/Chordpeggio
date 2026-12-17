// Command-line renderer: produces audio + MIDI demos from the Chordpeggio engine
// and runs a few sanity checks. Usage: chordpeggio_render <output-folder>
#include "../Source/Engine/OfflineRender.h"
#include "../Source/Engine/Presets.h"
#include "../Source/Engine/HybridSynth.h"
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
    auto& pr = chordProgressions()[(size_t) findProg (prog)];
    d.pats[ChordSection] = makeChordPattern (pr, chordRhythms()[(size_t) (rhythm ? findRhythm (rhythm) : pr.rhythm)],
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

static bool sameNotes (const std::vector<SeqNote>& a, const std::vector<SeqNote>& b)
{
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i)
        if (a[i].start != b[i].start || a[i].length != b[i].length || a[i].row != b[i].row || a[i].inversion != b[i].inversion) return false;
    return true;
}

static std::vector<SeqNote> notesOutsideBar (const Pattern& p, int bar, int perBar)
{
    std::vector<SeqNote> v;
    for (auto& n : p.notes) if (n.start < bar * perBar || n.start >= (bar + 1) * perBar) v.push_back (n);
    return v;
}

static double rms (const std::vector<float>& x, size_t from, size_t to)
{
    double s = 0; to = std::min (to, x.size());
    for (size_t i = from; i < to; ++i) s += (double) x[i] * x[i];
    return to > from ? std::sqrt (s / (double) (to - from)) : 0.0;
}

static void runChecks()
{
    std::printf ("Sanity checks\n");
    check (noteName (60) == "C4", "note names");
    check (snapToScale (61, 0, 0) == 60, "scale lock snaps C# to C in C major");
    check (chordName (60, 0, 5, ChordType::Triad) == "Am", "vi in C major is Am");
    check (chordName (60, 0, 4, ChordType::Seventh) == "G7", "V7 in C major is G7");
    check (chordNameWithBass (60, 0, 0, ChordType::Triad, 1, Voicing::Close) == "C/E", "first inversion is named C/E");
    check (chordName (62, 1, 5, ChordType::Triad) == "Bb", "D minor VI is spelled Bb");
    check (noteNameInKey (70, 2, 1) == "Bb4" && noteNameInKey (68, 4, 0) == "G#4", "note labels follow the key (Bb in D minor, G# in E major)");
    check (chordName (62, 2, 6, ChordType::Triad) == "C#dim", "D harmonic minor vii is spelled C#dim");
    check (chordName (64, 11, 0, ChordType::Triad) == "E" && chordName (64, 11, 1, ChordType::Triad) == "F", "E Phrygian Dominant I-bII = E-F");
    check (chordNameWithBass (62, 1, 5, ChordType::Triad, 2, Voicing::Close) == "Bb/F", "inversion bass is spelled in key (Bb/F)");
    check (buildChord (60, 0, 0, ChordType::EpicFifths, 0, Voicing::Close).size() == 4, "epic fifths chord has 4 notes");

    // ---- libraries
    check (arpPresets().size() >= 100, "at least 100 fantasy arp presets");
    check (chordProgressions().size() >= 100, "at least 100 fantasy chord progressions");
    bool rowsOk = true;
    for (auto& a : arpPresets()) { auto p = makeArpPattern (a, TimeSig(), 1); for (auto& n : p.notes) rowsOk &= n.row >= 0 && n.row <= 11; rowsOk &= ! p.empty(); }
    check (rowsOk, "every arp preset builds notes inside the 12-row grid");
    bool progOk = true;
    for (auto& c : chordProgressions())
    {
        progOk &= c.scale >= 0 && c.scale < (int) scales().size() - 1 && c.rhythm >= 0 && c.rhythm < (int) chordRhythms().size();
        for (int d : c.degrees) progOk &= d >= 0 && d <= 13;
        std::string n = c.name;
        progOk &= n.find ("Pop") == std::string::npos && n.find ("Jazz") == std::string::npos && n.find ("Blues") == std::string::npos;
    }
    check (progOk, "progressions have valid scales/rhythms and no pop/jazz/blues entries");
    bool noBlues = true; for (auto& s : scales()) noBlues &= std::string (s.name).find ("Blues") == std::string::npos;
    check (noBlues, "no blues scale");

    // ---- playback
    Demo d; d.s.section[ChordSection].enabled = false;
    setArp (d, "Mountain Pass", 1);
    auto notes = renderNotes (d.s, d.pats, { 60, 64, 67 }, 4.0);
    check (notes.size() == 16, "arp plays 16 sixteenth notes per bar");
    check (! notes.empty() && notes[0].note == 60 && notes[3].note == 72, "arp rows wrap upward through octaves");

    Demo f; setArp (f, "Mountain Pass", 1); setChords (f, "Hero's Dawn", "Sustained");
    auto fn = renderNotes (f.s, f.pats, { 60 }, 16.0);
    bool secondBarIsF = false;
    for (auto& n : fn) if (std::abs (n.startQ - 4.0) < 1e-3) secondBarIsF = (n.note % 12 == 5);
    check (secondBarIsF, "Follow: bar 2 arpeggiates the IV chord (F)");

    Demo c; c.s.section[ArpSection].enabled = false; setChords (c, "Hero's Dawn", "Sustained");
    auto cn = renderNotes (c.s, c.pats, { 60 }, 16.0);
    check (cn.size() == 12, "chord section plays 4 triads (12 notes)");

    Demo b; b.s.follow = false; setArp (b, "Mountain Pass", 1); setChords (b, "Hero's Dawn", "Sustained");
    auto bn = renderNotes (b.s, b.pats, { 60, 64, 67 }, 4.0);
    check (bn.size() == 16 + 3, "Follow off: arp and chord play separately");

    // ---- Invert / Vary / bar select
    std::mt19937 rng (11);
    const int pb = 16;
    {
        int bars = 4;
        auto prog = makeChordPattern (chordProgressions()[(size_t) findProg ("Oath of Knights")], chordRhythms()[0], TimeSig(), Rate::Sixteenth, bars);
        auto inv = invertChords (prog, rng, 60, 0, 0, ChordType::Triad, Voicing::Close, 0, pb, bars, -1);
        bool firstKept = inv.notes[0].inversion < 0 || inv.notes[0].inversion == 0;
        int set = 0; for (auto& n : inv.notes) if (n.inversion > 0) ++set;
        check (firstKept && set > 0, "Invert (chords) keeps the first chord and inverts the others");
        // voice leading: average top-note jump is smaller than with root positions
        auto jump = [&] (const Pattern& p)
        {
            double j = 0; std::vector<int> prev;
            for (auto& n : p.notes)
            {
                auto ch = buildChord (60, 0, n.row, ChordType::Triad, n.inversion < 0 ? 0 : n.inversion, Voicing::Close);
                if (! prev.empty()) j += std::abs ((ch.front() + ch.back()) - (prev.front() + prev.back()));
                prev = ch;
            }
            return j;
        };
        check (jump (inv) <= jump (prog), "Invert (chords) gives smoother voice leading than root position");
        auto inv2 = invertChords (prog, rng, 60, 0, 0, ChordType::Triad, Voicing::Close, 0, pb, bars, 2);
        check (sameNotes (notesOutsideBar (inv2, 2, pb), notesOutsideBar (prog, 2, pb)), "Invert on bar 3 leaves the other bars untouched");

        auto var = varyChords (prog, rng, pb, bars, -1, 13);
        check (! sameNotes (var.notes, prog.notes), "Vary (chords) changes the progression");
        check (var.notes[0].row == prog.notes[0].row && var.notes[0].start == 0, "Vary (chords) keeps the home chord");
        auto var2 = varyChords (prog, rng, pb, bars, 1, 13);
        check (sameNotes (notesOutsideBar (var2, 1, pb), notesOutsideBar (prog, 1, pb)) && ! sameNotes (var2.notes, prog.notes),
               "Vary on bar 2 only changes bar 2");
    }
    {
        auto arp = makeArpPattern (arpPresets()[(size_t) findArp ("Lute Fingerpicking")], TimeSig(), 4);
        auto inv = invertArp (arp, rng, pb, 4, -1, 11);
        std::vector<SeqNote> b1, i1; for (auto& n : arp.notes) if (n.start < pb) b1.push_back (n);
        for (auto& n : inv.notes) if (n.start < pb) i1.push_back (n);
        bool shifted = false;
        for (auto& n : inv.notes) if (n.start >= pb) for (auto& m : arp.notes) if (m.start == n.start && m.row != n.row) shifted = true;
        check (sameNotes (b1, i1) && shifted, "Invert (arp) keeps bar 1 as the motif and inverts the following bars");
        auto inv3 = invertArp (arp, rng, pb, 4, 3, 11);
        check (sameNotes (notesOutsideBar (inv3, 3, pb), notesOutsideBar (arp, 3, pb)) && ! sameNotes (inv3.notes, arp.notes),
               "Invert (arp) on bar 4 only changes bar 4");
        auto v = varyArp (arp, rng, pb, 4, -1, 11);
        check (! sameNotes (v.notes, arp.notes), "Vary (arp) makes a variation");
        auto v2 = varyArp (arp, rng, pb, 4, 2, 11);
        check (sameNotes (notesOutsideBar (v2, 2, pb), notesOutsideBar (arp, 2, pb)) && ! sameNotes (v2.notes, arp.notes),
               "Vary (arp) on bar 3 only changes bar 3");
        Pattern empty;
        auto merged = mergeRange (arp, empty, barRange (0, pb, 4));
        check (merged.notes.size() == arp.notes.size() - b1.size(), "Clear on a selected bar only clears that bar");
        auto gen = mergeRange (arp, generateArp (rng, TimeSig(), Rate::Sixteenth, 4), barRange (1, pb, 4));
        check (sameNotes (notesOutsideBar (gen, 1, pb), notesOutsideBar (arp, 1, pb)), "Generate on a selected bar only replaces that bar");
    }

    // ---- per-chord inversion reaches the engine
    {
        Demo iv; iv.s.section[ArpSection].enabled = false; setChords (iv, "Tonic Drone", "Sustained");
        iv.pats[ChordSection].notes[0].inversion = 1;
        auto in = renderNotes (iv.s, iv.pats, { 60 }, 4.0);
        int lowest = 127; for (auto& n : in) lowest = std::min (lowest, n.note);
        check (lowest == 64, "a chord's own inversion is played (C major 1st inversion starts on E)");
    }

    // ---- synth: plucked strings ring and decay, choir formants are stable
    {
        std::vector<MidiEvent> ev { MidiEvent::noteOn (1, 57, 110, 0) };
        HybridSynth sy; sy.prepare (44100, 44100); sy.params = synth ("Concert Harp");
        std::vector<float> l (44100 * 3), r (44100 * 3);
        for (int i = 0; i < 3; ++i) sy.render (i == 0 ? ev : std::vector<MidiEvent>(), l.data() + i * 44100, r.data() + i * 44100, 44100);
        double early = rms (l, 0, 8820), late = rms (l, 44100 * 2, 44100 * 3);
        check (early > 0.01 && late < early * 0.5, "Pluck (Karplus-Strong) harp rings and decays");
        HybridSynth ch; ch.prepare (44100, 44100); ch.params = synth ("Cathedral Choir");
        std::vector<float> cl (44100), cr (44100);
        ch.render ({ MidiEvent::noteOn (1, 60, 100, 0), MidiEvent::noteOn (1, 64, 100, 0) }, cl.data(), cr.data(), 44100);
        bool finite = true; for (auto x : cl) finite &= std::isfinite (x);
        check (finite && rms (cl, 22050, 44100) > 0.01, "choir formant filter renders a stable signal");
        check (synthPresets().size() >= 36, "at least 36 orchestral / medieval instrument presets");
    }

    // ---- cutscene / ambient / magic sound-effect content
    {
        auto countArp = [] (const char* cat) { int n = 0; for (auto& a : arpPresets()) n += std::string (a.category) == cat; return n; };
        auto countProg = [] (const char* cat) { int n = 0; for (auto& c : chordProgressions()) n += std::string (c.category) == cat; return n; };
        auto countSyn = [] (const char* cat) { int n = 0; for (auto& c : synthPresets()) n += std::string (c.category) == cat; return n; };
        check (countArp ("Ambient & Cutscene") >= 10 && countArp ("Magic FX") >= 12, "ambient/cutscene and magic FX arp categories");
        check (countProg ("Cutscene & Ambient") >= 10 && countProg ("Magic & Mystery") >= 5, "cutscene/ambient and magic progressions");
        check (countSyn ("Ambient & Cutscene") >= 10 && countSyn ("Magic Sound Effects") >= 12, "ambient pads and magic sound-effect synth presets");

        // pitch envelope: a riser starts low and glides up to the note
        SynthParams rp; rp.waveA = (int) Wave::Sine; rp.mixB = 0; rp.cutoff = 1; rp.filterEnv = 0; rp.reverb = 0; rp.chorus = 0;
        rp.aA = 0.001f; rp.aS = 1; rp.pitchEnv = -24; rp.pitchTime = 1.0f;
        HybridSynth sy; sy.prepare (44100, 44100 * 2); sy.params = rp;
        std::vector<float> l (44100 * 2), r (44100 * 2);
        sy.render ({ MidiEvent::noteOn (1, 69, 100, 0) }, l.data(), r.data(), 44100 * 2);
        auto zc = [&] (size_t a, size_t b) { int z = 0; for (size_t i = a + 1; i < b; ++i) z += (l[i - 1] < 0) != (l[i] < 0); return z; };
        int early = zc (0, 2205), late = zc (44100 + 22050, 44100 + 22050 + 2205);
        check (early * 3 < late, ("pitch envelope sweeps up (riser / zap effects): " + std::to_string (early) + " -> " + std::to_string (late) + " zero crossings").c_str());

        bool fxOk = true;
        for (auto& sp : synthPresets())
        {
            std::string c = sp.category;
            if (c != "Magic Sound Effects" && c != "Ambient & Cutscene") continue;
            HybridSynth fx; fx.prepare (44100, 44100); fx.params = sp.params;
            std::vector<float> a (44100), b (44100);
            fx.render ({ MidiEvent::noteOn (1, 64, 110, 0) }, a.data(), b.data(), 44100);
            bool fin = true; for (auto x : a) fin &= std::isfinite (x);
            if (! fin || rms (a, 0, 44100) < 0.002) { fxOk = false; std::printf ("    silent/unstable: %s\n", sp.name); }
        }
        check (fxOk, "every ambient and magic FX sound renders a stable, audible signal");
    }

    // ---- Record: capture what you hear and quantize it
    Engine e; e.settings.section[ChordSection].enabled = false;
    e.settings.bpm = 120; e.settings.syncToHost = false;
    e.patterns[ArpSection] = makeArpPattern (arpPresets()[(size_t) findArp ("Mountain Pass")], e.settings.timeSig, 1);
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
    // keys as MIDI roots: D=50/62, G=55, E=52, Bb=58, C#=49, A=57, F#=54, F=53

    { Demo d; d.file = "01_kingdom_overworld_pizzicato"; d.s.bpm = 112; d.s.scale = 0;
      setArp (d, "Overworld", 1); setChords (d, "World Map", nullptr); d.held = { 62 };
      d.synthName = "Pizzicato"; demos.push_back (d); }

    { Demo d; d.file = "02_tavern_jig_mandolin"; d.s.bpm = 132; d.s.scale = 7;
      setArp (d, "Jig", 1); setChords (d, "Tavern Round", "Ostinato Pulse"); d.held = { 55 };
      d.synthName = "Bard's Mandolin"; demos.push_back (d); }

    { Demo d; d.file = "03_elven_forest_harp"; d.s.bpm = 84; d.s.scale = 6; d.s.chordType = ChordType::Add9;
      setArp (d, "Elven Shimmer", 1); setChords (d, "Elven City", nullptr); d.held = { 52 };
      d.synthName = "Concert Harp"; demos.push_back (d); }

    { Demo d; d.file = "04_dragon_battle_low_brass"; d.s.bpm = 152; d.s.scale = 1;
      setArp (d, "Battle Charge", 1); setChords (d, "Clash of Armies", nullptr); d.held = { 50 };
      d.s.section[ArpSection].octave = -1; d.synthName = "Low Brass"; demos.push_back (d); }

    { Demo d; d.file = "05_royal_coronation_brass"; d.s.bpm = 100; d.s.scale = 0;
      setArp (d, "Royal Fanfare", 1); setChords (d, "Coronation Hymn", nullptr); d.held = { 58 };
      d.synthName = "Brass Fanfare"; demos.push_back (d); }

    { Demo d; d.file = "06_haunted_crypt_glass"; d.s.bpm = 72; d.s.scale = 2;
      setArp (d, "Haunted Crypt", 1); setChords (d, "Haunted Crypt", nullptr); d.held = { 61 };
      d.synthName = "Glass Harmonica"; demos.push_back (d); }

    { Demo d; d.file = "07_requiem_cathedral_choir"; d.s.bpm = 66; d.s.scale = 1; d.s.voicing = Voicing::Orchestral;
      d.s.section[ArpSection].enabled = false; setChords (d, "Requiem", nullptr); d.held = { 62 };
      d.synthName = "Cathedral Choir"; demos.push_back (d); }

    { Demo d; d.file = "08_desert_kingdom_oboe"; d.s.bpm = 104; d.s.scale = 11; d.s.arpMode = ArpMode::ScaleSteps;
      setArp (d, "Snake Charmer", 1); setChords (d, "Desert Kingdom", nullptr); d.held = { 64 };
      d.synthName = "Oboe"; demos.push_back (d); }

    { Demo d; d.file = "09_frozen_peaks_crystal"; d.s.bpm = 76; d.s.scale = 1; d.s.chordType = ChordType::Sus2;
      setArp (d, "Frozen Lake", 1); setChords (d, "Frozen Peaks", nullptr); d.held = { 54 };
      d.synthName = "Crystal Cave"; demos.push_back (d); }

    { Demo d; d.file = "10_final_boss_spiccato"; d.s.bpm = 164; d.s.scale = 2; d.s.chordType = ChordType::EpicFifths;
      setArp (d, "Boss Ostinato", 1); setChords (d, "Final Battle", nullptr); d.held = { 52 };
      d.s.section[ArpSection].octave = -1; d.synthName = "Spiccato Strings"; demos.push_back (d); }

    { Demo d; d.file = "11_invert_and_vary_lute"; d.s.bpm = 96; d.s.scale = 4; std::mt19937 rng (5);
      setArp (d, "Lute Fingerpicking", 4);
      d.pats[ArpSection] = invertArp (d.pats[ArpSection], rng, 16, 4, -1, 11);
      d.pats[ArpSection] = varyArp (d.pats[ArpSection], rng, 16, 4, 3, 11);
      setChords (d, "Minstrel's Lay", nullptr);
      d.pats[ChordSection] = varyChords (d.pats[ChordSection], rng, 16, 4, 2, 13);
      d.held = { 57 }; d.synthName = "Lute"; demos.push_back (d); }

    { Demo d; d.file = "13_cutscene_prologue"; d.s.bpm = 70; d.s.scale = 1; d.s.chordType = ChordType::Add9;
      setArp (d, "Slow Bloom", 2); setChords (d, "Prologue", nullptr); d.held = { 50 };
      d.synthName = "Cutscene Strings Swell"; demos.push_back (d); }

    { Demo d; d.file = "14_ambient_misty_ruins"; d.s.bpm = 60; d.s.scale = 5; d.s.chordType = ChordType::Sus2;
      d.s.section[ArpSection].enabled = false; setChords (d, "Misty Ruins", nullptr); d.held = { 52 };
      d.synthName = "Misty Vale"; demos.push_back (d); }

    { Demo d; d.file = "15_cutscene_starlit_camp"; d.s.bpm = 72; d.s.scale = 6;
      setArp (d, "Drifting Motes", 2); setChords (d, "Starlit Camp", nullptr); d.held = { 53 };
      d.synthName = "Starlit Sky"; demos.push_back (d); }

    { Demo d; d.file = "16_fx_spell_cast"; d.s.bpm = 100; d.s.scale = 6; d.bars = 2;
      setArp (d, "Spell Glissando Up", 1); setChords (d, "Spell Chord", nullptr); d.held = { 62 };
      d.synthName = "FX Spell Cast"; demos.push_back (d); }

    { Demo d; d.file = "17_fx_fairy_sparkle"; d.s.bpm = 96; d.s.scale = 9; d.bars = 2;
      setArp (d, "Sparkle Burst", 1); setChords (d, "Fairy Ring Chords", nullptr); d.held = { 64 };
      d.s.section[ArpSection].octave = 1; d.synthName = "FX Fairy Sparkle"; demos.push_back (d); }

    { Demo d; d.file = "18_fx_portal_swirl"; d.s.bpm = 90; d.s.scale = 14; d.bars = 2;
      setArp (d, "Portal Spiral", 1); setChords (d, "Portal Opens", nullptr); d.held = { 60 };
      d.synthName = "FX Portal Swirl"; demos.push_back (d); }

    { Demo d; d.file = "19_fx_healing_light"; d.s.bpm = 80; d.s.scale = 6; d.bars = 2;
      setArp (d, "Healing Cascade", 1); setChords (d, "Spell Chord", nullptr); d.held = { 55 };
      d.synthName = "FX Healing Light"; demos.push_back (d); }

    { Demo d; d.file = "20_fx_thunder_strike"; d.s.bpm = 70; d.s.scale = 12; d.bars = 2;
      setArp (d, "Thunder Roll", 1); setChords (d, "Curse Chord", nullptr); d.held = { 50 };
      d.s.section[ArpSection].octave = -2; d.synthName = "FX Thunder Strike"; demos.push_back (d); }

    std::printf ("\nRendering demos to %s\n", dir.c_str());
    for (auto& d : demos)
    {
        double quarters = d.bars * d.s.timeSig.quartersPerBar() * 2; // two passes of a 4-bar loop
        std::vector<float> l, r;
        renderAudio (d.s, d.pats, synth (d.synthName), d.held, quarters, 44100, 3.0, l, r);
        float peak = 0; for (auto x : l) peak = std::max (peak, std::abs (x));
        normalize (l, r);
        save (dir + "/" + d.file + ".wav", writeWav (l, r, 44100));
        auto notes = renderNotes (d.s, d.pats, d.held, quarters);
        save (dir + "/" + d.file + ".mid", writeMidiFile (notes, d.s.bpm, d.s.timeSig));
        std::printf ("  %-32s %5zu notes  peak %.2f  synth: %s\n", d.file.c_str(), notes.size(), peak, d.synthName);
    }

    // Record demo: capture the tavern jig's output, quantized, then replay it on the music box.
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
        renderAudio (s, pats, synth ("Music Box"), {}, quarters * 2, 44100, 2.5, l, r, true);
        normalize (l, r);
        save (dir + "/12_recorded_take_music_box.wav", writeWav (l, r, 44100));
        save (dir + "/12_recorded_take_music_box.mid", writeMidiFile (notes, s.bpm, s.timeSig));
        std::printf ("  %-32s %5zu notes  synth: Music Box (record playback)\n", "12_recorded_take_music_box", notes.size());
    }

    std::printf ("\n%s (%d failures)\n", failures ? "CHECKS FAILED" : "All checks passed", failures);
    return failures ? 1 : 0;
}
