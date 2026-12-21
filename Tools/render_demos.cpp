#include <functional>
// Command-line renderer: produces audio + MIDI demos from the Chordpeggio engine
// and runs a few sanity checks. Usage: chordpeggio_render <output-folder>
#include <set>
#include <map>
#include <algorithm>
#include "../Source/Engine/OfflineRender.h"
#include "../Source/Engine/Presets.h"
#include "../Source/Engine/HybridSynth.h"
#include <cstdio>
#include <fstream>
#include <random>
#include <string>
#include <cmath>
#include <cctype>
#include <cstdlib>

using namespace cp;

static int failures = 0;
static const char* sectionName (int s)
{
    static const char* n[] = { "Arp", "Chord", "Record", "Melody", "Bass", "Counter", "Drums" };
    return n[std::max (0, std::min (6, s))];
}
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
    std::printf ("    missing synth preset: %s\n", name); ++failures;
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


static const LinePreset& findLine (const std::vector<LinePreset>& v, const char* name)
{
    for (auto& x : v) if (std::string (x.name) == name) return x;
    std::printf ("missing line preset %s\n", name);
    return v[0];
}

/** A full-band demo: Melody + Arp + Chord + Bass, each with its own sound. */
struct Band
{
    std::string file;
    EngineSettings s;
    std::array<Pattern, NumSections> pats;
    std::vector<int> held;
    std::array<const char*, NumSections> sounds { "Concert Harp", "String Ensemble", "Concert Harp", "Solo Horn Call", "Cello & Bass Section",
                                                  "Hall Strings Soft", "Concert Harp" };
    int bars = 4;
    int kit = 0;          // Drums: built-in kit
    int renderBars = 0;   // 0 = two passes of the loop
    UserPatternSet user;  // v9: hand-made patterns 2..4
    // v10: what plays each section: -2 = Auto (the SoundFont when the sound has a real-instrument
    // match), -1 = the built-in synth, >= 0 = a GM program (Drums: a GS kit). FX: null = to suit it.
    std::array<int, NumSections> sf { -2, -2, -2, -2, -2, -2, -2 };
    std::array<const char*, NumSections> fx {};
};
static std::shared_ptr<const SoundFontBank> gBank;   // v10: the factory SoundFont (if found)

/** v10: the SoundFont programs and FX of a band, the way the plugin picks them. */
static TrackSetup trackSetupOf (const Band& b)
{
    TrackSetup ts;
    ts.bank = gBank;
    for (int s = 0; s < NumSections; ++s)
    {
        int prog = b.sf[(size_t) s];
        if (prog == -2) prog = s == DrumsSection ? gmKitForDrumKit (drumKits()[(size_t) b.kit].name) : gmProgramForSound (b.sounds[(size_t) s]);
        if (gBank == nullptr) prog = -1;
        ts.source[(size_t) s] = prog >= 0 ? 1 : 0;
        ts.sfProgram[(size_t) s] = prog;
        const char* fxName = b.fx[(size_t) s] != nullptr ? b.fx[(size_t) s] : autoFxPreset (prog, b.sounds[(size_t) s] != nullptr ? b.sounds[(size_t) s] : "", s);
        if (auto* f = findFxPreset (fxName)) ts.fx[(size_t) s] = *f;
        else { std::printf ("missing FX preset %s\n", fxName); ++failures; }
    }
    return ts;
}
static std::string instrumentOf (const Band& b, int s)
{
    auto ts = trackSetupOf (b);
    if (ts.usesSoundFont (s)) return "SF " + gBank->presetName (s == DrumsSection ? 128 : 0, ts.sfProgram[(size_t) s]);
    return s == DrumsSection ? std::string (drumKits()[(size_t) b.kit].name) : std::string (b.sounds[(size_t) s]);
}

static void bandLine (Band& b, int section, const char* name)
{
    const bool mel = section == MelodySection;
    auto& lp = findLine (mel ? melodyPresets() : bassPresets(), name);
    int bars = std::max (1, std::min (8, linePresetBars (lp, b.s.timeSig)));
    b.s.section[(size_t) section].enabled = true;
    b.s.section[(size_t) section].rate = lp.rate;
    b.s.section[(size_t) section].bars = bars;
    b.pats[(size_t) section] = makeLinePattern (lp, b.s.timeSig, bars, mel ? kMelodyRowOffset : kBassRowOffset, mel ? kMelodyRows : kBassRows);
}
static void bandArp (Band& b, const char* preset, int bars = 1)
{
    auto& p = arpPresets()[(size_t) findArp (preset)];
    b.s.section[ArpSection].rate = p.rate;
    b.s.section[ArpSection].bars = bars;
    b.pats[ArpSection] = makeArpPattern (p, b.s.timeSig, bars);
}
static void bandChords (Band& b, const char* prog, const char* rhythm = nullptr)
{
    int bars = 4;
    auto& pr = chordProgressions()[(size_t) findProg (prog)];
    b.s.scale = pr.scale;
    b.pats[ChordSection] = makeChordPattern (pr, chordRhythms()[(size_t) (rhythm ? findRhythm (rhythm) : pr.rhythm)],
                                             b.s.timeSig, b.s.section[ChordSection].rate, bars);
    b.s.section[ChordSection].bars = bars;
}
static Band newBand (const char* file, double bpm, int root)
{
    Band b; b.file = file; b.s.bpm = bpm; b.held = { root };
    b.s.section[MelodySection].enabled = false;
    b.s.section[BassSection].enabled = false;
    b.s.section[CounterSection].enabled = false;
    b.s.section[DrumsSection].enabled = false;
    b.s.thru = Thru::Off;
    return b;
}
static const ArpPreset& findStepPreset (const std::vector<ArpPreset>& v, const char* name)
{
    for (auto& x : v) if (std::string (x.name) == name) return x;
    std::printf ("missing step preset %s\n", name);
    ++failures;
    return v[0];
}
static void bandCounter (Band& b, const char* name, const char* sound)
{
    auto& lp = findLine (counterPresets(), name);
    int bars = std::max (1, std::min (8, linePresetBars (lp, b.s.timeSig)));
    auto& ss = b.s.section[CounterSection];
    ss.enabled = true; ss.rate = lp.rate; ss.bars = bars; ss.velocity = 0.85f;
    b.pats[CounterSection] = makeLinePattern (lp, b.s.timeSig, bars, kCounterRowOffset, kCounterRows);
    b.sounds[CounterSection] = sound;
}
static void bandDrums (Band& b, const char* name, const char* kit)
{
    auto& p = findStepPreset (drumPresets(), name);
    int bars = presetBars (p, b.s.timeSig);
    auto& ss = b.s.section[DrumsSection];
    ss.enabled = true; ss.rate = p.rate; ss.bars = bars; ss.gate = 0.5f;
    b.pats[DrumsSection] = makeArpPattern (p, b.s.timeSig, bars);
    b.kit = std::max (0, findDrumKit (kit));
    if (findDrumKit (kit) < 0) { std::printf ("missing kit %s\n", kit); ++failures; }
}
static void evolve (Band& b, int section, int patterns, bool varLoop, Behavior beh = Behavior::Off)
{
    auto& ss = b.s.section[(size_t) section];
    ss.patterns = patterns; ss.varLoop = varLoop; ss.varMore = { varLoop, varLoop, varLoop }; ss.behavior = beh;
}
/** v9: the order the section's patterns play in, e.g. "1 2 1 3". */
static void order (Band& b, int section, const char* text)
{
    auto& ss = b.s.section[(size_t) section];
    ss.orderLen = 0;
    for (const char* c = text; *c != 0; ++c)
        if (*c >= '1' && *c <= '4' && ss.orderLen < 16) ss.order[(size_t) ss.orderLen++] = (int8_t) (*c - '1');
}
/** Bars until every section has played its whole cycle of patterns and loop variations. */
static int cycleBars (const Band& b)
{
    int bars = 1;
    for (int i = 0; i < NumSections; ++i)
    {
        auto& ss = b.s.section[(size_t) i];
        if (ss.enabled && i != RecordSection) bars = std::max (bars, ss.bars * ss.orderLength() * (ss.anyVar() ? 2 : 1));   // first variation of each
    }
    return bars;
}

static void normalize (std::vector<float>& l, std::vector<float>& r)
{
    float peak = 1e-6f;
    for (size_t i = 0; i < l.size(); ++i) peak = std::max (peak, std::max (std::abs (l[i]), std::abs (r[i])));
    float g = 0.89f / peak;
    for (size_t i = 0; i < l.size(); ++i) { l[i] *= g; r[i] *= g; }
}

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

// ---- v5 checks -------------------------------------------------------------
/** Runs an engine with every section on and random key presses / setting changes, counting
    note-ons that arrive while the same note is already sounding and notes never switched off. */
static void stuckNoteFuzz (int& doubleOn, int& leftover)
{
    doubleOn = leftover = 0;
    for (int trial = 0; trial < 60; ++trial)
    {
        std::mt19937 r ((unsigned) trial);
        Engine e;
        e.prepare (44100);
        auto& st = e.settings;
        st.syncToHost = false;
        st.bpm = 80 + (double) (r() % 100);
        for (int sec = 0; sec < NumSections; ++sec)
        {
            st.section[(size_t) sec].enabled = sec != RecordSection;
            st.section[(size_t) sec].rate = (Rate) (r() % 6);
            st.section[(size_t) sec].noteLength = (NoteLength) (r() % 8);
            st.section[(size_t) sec].density = (float) (r() % 3) * 0.7f;
        }
        st.thru = (Thru) (r() % 7);
        st.thruSource = thruSourceSection ((int) (r() % 6));
        st.followSource = r() % 3 ? -1 : (int) (r() % NumSections);
        st.followTarget = followTargetSection ((int) (r() % 7));
        st.followMode = (FollowMode) (r() % 3);
        st.chordStyle = (ChordStyle) (r() % 7);
        st.globalOctave = (int) (r() % 3) - 1;
        for (int sec = 0; sec < NumSections; ++sec) { st.section[(size_t) sec].behavior = (Behavior) (r() % 6); st.section[(size_t) sec].varLoop = r() % 2; st.section[(size_t) sec].patterns = 1 + (int) (r() % 4);
            for (auto& v : st.section[(size_t) sec].varMore) v = r() % 2;
            st.section[(size_t) sec].orderLen = (int) (r() % 6);
            for (auto& o : st.section[(size_t) sec].order) o = (int8_t) (r() % 4);
            if (r() % 3 == 0) { e.userOwned[(size_t) sec][1] = true; e.userPatterns[(size_t) sec][1] = generateArp (r, st.timeSig, Rate::Sixteenth, 1); } }
        int bo = 4;
        e.patterns[ArpSection] = makeArpPattern (arpPresets()[r() % arpPresets().size()], st.timeSig, 1);
        auto& pr = chordProgressions()[r() % chordProgressions().size()];
        e.patterns[ChordSection] = makeChordPattern (pr, chordRhythms()[r() % chordRhythms().size()], st.timeSig, st.section[ChordSection].rate, bo);
        st.section[ChordSection].bars = bo;
        e.patterns[MelodySection] = makeLinePattern (melodyPresets()[r() % melodyPresets().size()], st.timeSig, 4, kMelodyRowOffset, kMelodyRows);
        e.patterns[BassSection] = makeLinePattern (bassPresets()[r() % bassPresets().size()], st.timeSig, 4, kBassRowOffset, kBassRows);
        e.patterns[CounterSection] = makeLinePattern (counterPresets()[r() % counterPresets().size()], st.timeSig, 4, kCounterRowOffset, kCounterRows);
        e.patterns[DrumsSection] = makeArpPattern (drumPresets()[r() % drumPresets().size()], st.timeSig, 1);
        std::map<int, int> depth;
        std::vector<MidiEvent> in, out;
        std::vector<int> keys;
        HostInfo h;
        for (int b = 0; b < 2400; ++b)
        {
            in.clear();
            if (b < 2000 && r() % 60 == 0) { int k = 48 + (int) (r() % 24); in.push_back (MidiEvent::noteOn (1, k, 100, (int) (r() % 200))); keys.push_back (k); }
            if (! keys.empty() && (r() % 50 == 0 || b == 2000)) { for (int k : keys) in.push_back (MidiEvent::noteOff (1, k, 255)); keys.clear(); }
            if (r() % 300 == 0) st.section[r() % 5].channel = (int) (r() % 4);
            if (r() % 200 == 0) e.refreshVariants();
            if (r() % 400 == 0) st.section[r() % 5].enabled = ! st.section[r() % 5].enabled;
            if (r() % 250 == 0) st.section[r() % 5].mute = ! st.section[r() % 5].mute;
            if (r() % 250 == 0) st.section[r() % 5].solo = ! st.section[r() % 5].solo;
            std::stable_sort (in.begin(), in.end(), [] (auto& a, auto& b2) { return a.sampleOffset < b2.sampleOffset; });
            e.process (in, 256, h, out);
            for (auto& ev : out)
            {
                int key = ev.channel() * 128 + ev.data1;
                if (ev.isNoteOn()) { if (depth[key] > 0) ++doubleOn; ++depth[key]; }
                else if (ev.isNoteOff() && depth[key] > 0) --depth[key];
            }
        }
        for (auto& [k, d] : depth) leftover += d;
    }
}

static void runV5Checks()
{
    std::printf ("v5 checks\n");
    {
        int dbl, left;
        stuckNoteFuzz (dbl, left);
        check (dbl == 0 && left == 0, ("no stuck notes: every note-on gets its note-off (double ons " + std::to_string (dbl)
                                       + ", left sounding " + std::to_string (left) + ")").c_str());
    }
    // the same pitch from two sections at the same instant: the output must read on, off, on
    {
        EngineSettings s;
        s.bpm = 120;
        for (auto& ss : s.section) ss.enabled = false;
        s.section[ArpSection].enabled = s.section[MelodySection].enabled = true;
        s.thru = Thru::Off;
        std::array<Pattern, NumSections> pats;
        SeqNote a; a.start = 0; a.length = 4; a.row = 0; pats[ArpSection].notes = { a };
        SeqNote m; m.start = 0; m.length = 2; m.row = kMelodyRowOffset; pats[MelodySection].notes = { m };  // the tonic
        s.section[MelodySection].rate = Rate::Sixteenth;
        Engine e; e.settings = s; e.patterns = pats; e.prepare (48000);
        std::vector<MidiEvent> in { MidiEvent::noteOn (1, 60, 100, 0) }, out;
        HostInfo h;
        std::vector<MidiEvent> all;
        for (int b = 0; b < 40; ++b) { e.process (in, 512, h, out); in.clear(); all.insert (all.end(), out.begin(), out.end()); }
        int depth = 0, maxDepth = 0;
        for (auto& ev : all) if (ev.data1 == 60) { if (ev.isNoteOn()) maxDepth = std::max (maxDepth, ++depth); else if (ev.isNoteOff()) --depth; }
        check (maxDepth == 1, "two sections on the same pitch: never two note-ons without a note-off");
    }
    // mute / solo
    {
        EngineSettings s; s.bpm = 120; s.thru = Thru::Off;
        std::array<Pattern, NumSections> pats;
        pats[ArpSection] = makeArpPattern (arpPresets()[(size_t) findArp ("Mountain Pass")], s.timeSig, 1);
        pats[ChordSection].notes = { SeqNote { 0, 8, 0 } };
        s.section[MelodySection].enabled = s.section[BassSection].enabled = false;
        auto count = [&] (const EngineSettings& st, int sec)
        {
            int c = 0;
            for (auto& n : renderNotes (st, pats, { 60, 64, 67 }, 4.0)) if (n.source == sec) ++c;
            return c;
        };
        auto m = s; m.section[ArpSection].mute = true;
        check (count (s, ArpSection) > 0 && count (m, ArpSection) == 0 && count (m, ChordSection) > 0, "Mute silences only its section");
        auto so = s; so.section[ChordSection].solo = true;
        check (count (so, ArpSection) == 0 && count (so, ChordSection) > 0, "Solo leaves only the soloed section playing");
    }
    // knob preview = what plays
    {
        EngineSettings s; s.bpm = 120;
        for (auto& ss : s.section) ss.enabled = false;
        s.section[MelodySection].enabled = true;
        std::array<Pattern, NumSections> pats;
        pats[MelodySection] = makeLinePattern (melodyPresets()[0], s.timeSig, 4, kMelodyRowOffset, kMelodyRows);
        bool same = true;
        for (float d : { 0.3f, 0.7f, 1.0f, 1.5f, 2.0f })
            for (float rest : { 0.0f, 0.4f })
            {
                s.section[MelodySection].density = d;
                s.section[MelodySection].rests = rest;
                int played = 0;
                for (auto& n : renderNotes (s, pats, { 60, 64, 67 }, s.section[MelodySection].bars * 4.0)) if (n.source == MelodySection) ++played;
                int shown = 0;
                for (auto& p : Engine::previewSection (s, pats[MelodySection], MelodySection))
                    if (p.state == PreviewNote::Plays || p.state == PreviewNote::Fill) ++shown;
                if (played != shown) { same = false; std::printf ("    density %.1f rests %.1f: played %d shown %d\n", d, rest, played, shown); }
            }
        check (same, "the grid's knob preview shows exactly the notes that play (density, rests, fills)");
        s.section[MelodySection].density = 0.5f; s.section[MelodySection].rests = 0;
        int dropped = 0;
        for (auto& p : Engine::previewSection (s, pats[MelodySection], MelodySection)) if (p.state == PreviewNote::Dropped) ++dropped;
        check (dropped > 0, "lower Density marks notes as dropped in the preview");
    }
    // 16 bars
    {
        EngineSettings s; s.section[ArpSection].bars = 16;
        Engine e; e.settings = s;
        check (e.totalSteps (ArpSection) == 16 * 16, "sections go up to 16 bars");
    }
    // recorded notes keep their section through the pattern text format
    {
        Pattern p; SeqNote n; n.start = 1; n.row = 64; n.source = BassSection; p.notes = { n };
        auto q = Pattern::fromString (p.toString());
        check (q.notes.size() == 1 && q.notes[0].source == BassSection, "a recorded note's section survives save / load");
    }
    // multi-track MIDI
    {
        std::vector<MidiTrack> tracks { { "Melody", { TimedNote { 0, 1, 72, 100, MelodySection, 3 } } },
                                        { "Bass", { TimedNote { 0, 2, 36, 100, BassSection, 4 } } } };
        auto f = writeMidiTracks (tracks, 120, TimeSig {});
        bool ok = f.size() > 14 && f[9] == 1 && f[11] == 3;   // format 1, 3 tracks (tempo + 2)
        check (ok, "song MIDI: format 1 with a tempo track plus one track per section");
    }
    // master bus
    {
        MixerSettings m;
        MasterBus bus; bus.prepare (48000);
        std::vector<float> l (48000), r (48000);
        for (int i = 0; i < 48000; ++i) l[i] = r[i] = 1.6f * (float) std::sin (2 * 3.14159 * 220 * i / 48000.0);
        bus.process (m, l.data(), r.data(), 48000);
        float pk = 0; for (int i = 4800; i < 48000; ++i) pk = std::max (pk, std::abs (l[i]));
        check (pk <= dbToGain (m.limiterCeilingDb) + 1e-4f, ("limiter keeps a hot mix under the ceiling (peak " + std::to_string (pk) + ")").c_str());
        MasterBus b2; b2.prepare (48000);
        MixerSettings m2; m2.enhOn = false; m2.rumbleHz = 80; m2.limiterOn = false; m2.compRatio = 1; m2.compMakeupDb = 0; m2.mudDb = 0;
        for (int i = 0; i < 48000; ++i) l[i] = r[i] = 0.5f * (float) std::sin (2 * 3.14159 * 25 * i / 48000.0);
        b2.process (m2, l.data(), r.data(), 48000);
        double e2 = 0; for (int i = 24000; i < 48000; ++i) e2 += l[i] * l[i];
        double rmsOut = std::sqrt (e2 / 24000);
        check (rmsOut < 0.5 / std::sqrt (2.0) * 0.2, "rumble filter removes 25 Hz rumble (-14 dB or more)");
    }
    // loudness: a sample of factory sounds land within a few dB of each other
    {
        const char* names[] = { "Elven Flute", "Low Brass", "War Horns", "Concert Harp", "String Ensemble", "Medieval War Drum", "Sub Drone Bass" };
        double lo = 1e9, hi = -1e9;
        for (auto* nm : names)
        {
            const SynthPreset* sp = nullptr;
            for (auto& x : synthPresets()) if (std::string (x.name) == nm) sp = &x;
            if (sp == nullptr) continue;
            HybridSynth sy; sy.prepare (44100, 256); sy.params = sp->params;
            std::vector<float> L (256), R (256);
            double sum = 0; long cnt = 0;
            for (int b = 0; b < 44100 * 2 / 256; ++b)
            {
                std::vector<MidiEvent> ev;
                if (b % 86 == 0) for (int n : { 48, 60, 64, 67 }) ev.push_back (MidiEvent::noteOn (1, n, 100, 0));
                if (b % 86 == 70) for (int n : { 48, 60, 64, 67 }) ev.push_back (MidiEvent::noteOff (1, n, 0));
                sy.render (ev, L.data(), R.data(), 256);
                for (int i = 0; i < 256; ++i) { sum += 0.5 * (L[i] * L[i] + R[i] * R[i]); ++cnt; }
            }
            double db = 10 * std::log10 (sum / cnt + 1e-12);
            lo = std::min (lo, db); hi = std::max (hi, db);
        }
        check (hi - lo < 12.0, ("factory sounds are level-matched (spread " + std::to_string (hi - lo) + " dB)").c_str());
    }
}

static void runV7Checks()
{
    std::printf ("v7 checks\n");
    auto onlyS = [] (std::initializer_list<int> on)
    {
        EngineSettings s; s.bpm = 120;
        for (int i = 0; i < NumSections; ++i) s.section[(size_t) i].enabled = false;
        for (int i : on) s.section[(size_t) i].enabled = true;
        s.thru = Thru::Off;
        return s;
    };
    auto src = [] (const std::vector<TimedNote>& v, int s) { std::vector<int> o; for (auto& n : v) if (n.source == s) o.push_back (n.note); return o; };
    std::array<Pattern, NumSections> pats;
    pats[MelodySection] = makeLinePattern (melodyPresets()[0], TimeSig {}, 4, kMelodyRowOffset, kMelodyRows);
    pats[ArpSection] = makeArpPattern (arpPresets()[(size_t) findArp ("Mountain Pass")], TimeSig {}, 1);
    pats[CounterSection] = makeLinePattern (counterPresets()[0], TimeSig {}, 4, kCounterRowOffset, kCounterRows);
    int bo = 4;
    pats[ChordSection] = makeChordPattern (chordProgressions()[0], chordRhythms()[0], TimeSig {}, Rate::Eighth, bo);
    pats[BassSection] = makeLinePattern (bassPresets()[0], TimeSig {}, 4, kBassRowOffset, kBassRows);
    {
        // Var: A, A1, A2, A3, A1 ...; with 2 patterns P1, P2, P1V1, P2V1 ...
        SectionSettings ss; ss.varLoop = true; ss.patterns = 1;
        std::string seq;
        for (int c = 0; c < 7; ++c) { int p, v; Engine::variantFor (ss, c, p, v); seq += std::to_string (p * 4 + v); }
        ss.patterns = 2; ss.varMore = { true, true, true };   // v9: each pattern has its own Var switch
        std::string seq2;
        for (int c = 0; c < 8; ++c) { int p, v; Engine::variantFor (ss, c, p, v); seq2 += std::to_string (p * 4 + v); }
        check (seq == "0123123" && seq2 == "04152637", ("Var: original once, then 3 variations in turn (" + seq + ", " + seq2 + ")").c_str());
    }
    {
        // a counter melody stays under the melody and in the key
        auto s = onlyS ({ MelodySection, CounterSection });
        auto n = renderNotes (s, pats, { 60, 64, 67 }, 16.0);
        auto c = src (n, CounterSection), m = src (n, MelodySection);
        int out = 0; for (int x : c) if (snapToScale (x, 0, 0) != x) ++out;
        double avgC = 0, avgM = 0; for (int x : c) avgC += x; for (int x : m) avgM += x;
        avgC /= std::max<size_t> (1, c.size()); avgM /= std::max<size_t> (1, m.size());
        check (! c.empty() && out == 0 && avgC < avgM, "Counter plays in the key, under the melody");
    }
    {
        // Thru from any section to any section
        auto s = onlyS ({ MelodySection, ArpSection });
        s.thru = Thru::Arp; s.thruSource = MelodySection;
        auto n = renderNotes (s, pats, { 60, 64, 67 }, 16.0);
        // in range: no higher than the same arp on a held chord in the melody's register
        int hiThru = 0; for (int x : src (n, ArpSection)) hiThru = std::max (hiThru, x);
        auto s2 = onlyS ({ ArpSection });
        int hiHeld = 0; for (int x : src (renderNotes (s2, pats, { 72, 76, 79 }, 16.0), ArpSection)) hiHeld = std::max (hiHeld, x);
        check (src (n, MelodySection).empty() && ! src (n, ArpSection).empty() && hiThru <= hiHeld + 2,
               ("Melody Thru Arp: melody silent, arp plays its notes (top " + std::to_string (hiThru) + ", held C5 chord top " + std::to_string (hiHeld) + ")").c_str());
        s = onlyS ({ MelodySection, ChordSection }); s.thru = Thru::Chord; s.thruSource = MelodySection;
        n = renderNotes (s, pats, { 60, 64, 67 }, 16.0);
        check (src (n, MelodySection).empty() && ! src (n, ChordSection).empty(), "Melody Thru Chord: the chords harmonize the melody");
        s = onlyS ({ MelodySection, ArpSection, CounterSection, BassSection }); s.thru = Thru::Arp; s.thruSource = kThruAll;
        n = renderNotes (s, pats, { 60, 64, 67 }, 16.0);
        check (src (n, MelodySection).empty() && src (n, CounterSection).empty() && src (n, BassSection).empty() && ! src (n, ArpSection).empty(),
               "All Thru Arp: every other section plays through the arp");
    }
    {
        // chord styles
        auto s = onlyS ({ ChordSection });
        auto full = renderNotes (s, pats, { 60, 64, 67 }, 16.0).size();
        s.chordStyle = ChordStyle::Power;
        auto pw = renderNotes (s, pats, { 60, 64, 67 }, 16.0);
        bool fifths = ! pw.empty();
        for (size_t i = 0; i + 2 < pw.size(); i += 3) if (pw[i + 1].note - pw[i].note != 7 && pw[i + 1].note - pw[i].note != 6) fifths = false;
        s.chordStyle = ChordStyle::TopNote;
        auto top = renderNotes (s, pats, { 60, 64, 67 }, 16.0).size();
        check (fifths && top * 3 == full, "Chord Style Power plays root + fifth + octave, Top Note one note per chord");
    }
    {
        // global octave, Bass behaviour
        auto s = onlyS ({ MelodySection, DrumsSection });
        pats[DrumsSection] = makeArpPattern (drumPresets()[0], TimeSig {}, 1);
        auto a = renderNotes (s, pats, { 60 }, 8.0);
        s.globalOctave = -1;
        auto b = renderNotes (s, pats, { 60 }, 8.0);
        auto am = src (a, MelodySection), bm = src (b, MelodySection);
        bool down = am.size() == bm.size() && ! am.empty();
        for (size_t i = 0; down && i < am.size(); ++i) down = bm[i] == am[i] - 12;
        check (down && src (a, DrumsSection) == src (b, DrumsSection), "global Octave -1 moves everything but the drums");
        s = onlyS ({ ArpSection });
        s.section[ArpSection].behavior = Behavior::Bass;
        auto bb = src (renderNotes (s, pats, { 60, 64, 67 }, 8.0), ArpSection);
        bool low = ! bb.empty(); for (int x : bb) low &= x >= 28 && x <= 55;
        check (low, "Bass behaviour folds an arp into the bass register");
    }
    {
        // the old drum-style arp / bass presets are Drums grooves now
        int moved = 0; for (auto& d : drumPresets()) if (std::string (d.category) == "Battle Drums" || std::string (d.category) == "Percussion") ++moved;
        bool gone = true;
        for (auto& a : arpPresets()) if (std::string (a.category) == "Battle Drums" || std::string (a.category) == "Percussion") gone = false;
        for (auto& b : bassPresets()) if (std::string (b.category) == "Battle Drums" || std::string (b.category) == "Percussion") gone = false;
        check (gone && moved >= 30, ("battle drums and percussion moved to the Drums section (" + std::to_string (moved) + " grooves)").c_str());
    }
}


// ---- v10: SoundFont player, track FX, tamed plucks / bells, the taiko replaced
static double chordPeakDb (const SynthParams& params, double* hfDb = nullptr)
{
    HybridSynth sy; sy.prepare (44100, 256); sy.params = params;
    std::vector<float> L (256), R (256);
    double pk = 0, sum = 0, hf = 0, x1 = 0;
    for (int b = 0; b < 44100 * 3 / 256; ++b)
    {
        std::vector<MidiEvent> ev;
        if (b % 86 == 0) for (int n : { 48, 60, 64, 67 }) ev.push_back (MidiEvent::noteOn (1, n, 100, 0));
        if (b % 86 == 70) for (int n : { 48, 60, 64, 67 }) ev.push_back (MidiEvent::noteOff (1, n, 0));
        sy.render (ev, L.data(), R.data(), 256);
        for (int i = 0; i < 256; ++i)
        {
            double v = 0.5 * (L[(size_t) i] + R[(size_t) i]);
            pk = std::max (pk, std::abs (v)); sum += v * v; hf += (v - x1) * (v - x1); x1 = v;
        }
    }
    if (hfDb != nullptr) *hfDb = 10 * std::log10 (hf / (sum + 1e-20));
    return 20 * std::log10 (pk + 1e-9);
}

static void runV10Checks()
{
    std::printf ("v10 checks\n");
    // every built-in sound the SoundFont stands in for exists, and the taiko is gone
    {
        bool ok = true;
        for (auto& [name, prog] : gmSoundTable())
            if (findSynthPreset (name) == nullptr || prog < 0 || prog > 127) { ok = false; std::printf ("    no sound %s\n", name.c_str()); }
        check (ok, ("all " + std::to_string (gmSoundTable().size()) + " SoundFont matches name a real built-in sound").c_str());
        bool taiko = false;
        for (auto& sp : synthPresets()) if (std::string (sp.name).find ("Taiko") != std::string::npos) taiko = true;
        for (auto& k : drumKits()) if (std::string (k.name).find ("Taiko") != std::string::npos) taiko = true;
        check (! taiko && findDrumKit ("Taiko Ensemble") == findDrumKit ("Medieval War Drums") && findDrumKit ("Medieval War Drums") >= 0
               && findSynthPreset ("Taiko War Drum") == findSynthPreset ("Medieval War Drum") && findSynthPreset ("Concert Timpani") != nullptr,
               "the taiko is replaced by medieval war drums and timpani (old names still load)");
        auto& kit = drumKits()[(size_t) findDrumKit ("Medieval War Drums")];
        check (std::string (kit.pieces[4].sound) == "Concert Timpani" && std::string (kit.pieces[0].sound) == "Medieval War Drum",
               "Medieval War Drums kit: war drum kick, timpani toms");
    }
    // plucked strings and bells: no longer louder at the attack or shriller than sustained sounds
    {
        const double strings = chordPeakDb (*findSynthPreset ("String Ensemble"));
        double worst = -100; std::string worstName;
        std::vector<std::string> names { "Concert Harp", "Lute", "Hammered Dulcimer", "Harpsichord", "Bard's Mandolin", "Celesta", "Glockenspiel",
                                         "Music Box", "Tubular Bells", "Kalimba", "Crystal Chimes", "Moon Harp", "Crystal Lyre", "Elven Lute" };
        // v13: and every modal sound (the bells and plucks presets now use)
        for (auto& sp : synthPresets()) if (std::string (sp.category).rfind ("Modal", 0) == 0) names.push_back (sp.name);
        for (auto& nmS : names)
        {
            const char* nm = nmS.c_str();
            double d = chordPeakDb (*findSynthPreset (nm)) - strings;
            if (d > 5.0) std::printf ("    %s peaks %+.1f dB over the strings\n", nm, d);
            if (d > worst) { worst = d; worstName = nm; }
        }
        check (worst < 6.5, ("plucks and bells peak at most 6.5 dB over the strings (worst " + worstName + " +" + std::to_string (worst).substr (0, 4) + " dB)").c_str());
        double hfHarpsi = 0, hfDulc = 0, hfHarp = 0;
        chordPeakDb (*findSynthPreset ("Harpsichord"), &hfHarpsi);
        chordPeakDb (*findSynthPreset ("Hammered Dulcimer"), &hfDulc);
        chordPeakDb (*findSynthPreset ("Concert Harp"), &hfHarp);
        check (hfHarpsi < -8.0 && hfDulc < -11.0 && hfHarp < -16.0,
               ("plucked tone softened (high-frequency share: harpsichord " + std::to_string (hfHarpsi).substr (0, 5) + ", dulcimer "
                + std::to_string (hfDulc).substr (0, 5) + ", harp " + std::to_string (hfHarp).substr (0, 5) + " dB)").c_str());
    }
    // track FX
    {
        const double sr = 44100; const int n = 44100;
        auto sine = [&] (double hz) { std::vector<float> v ((size_t) n); for (int i = 0; i < n; ++i) v[(size_t) i] = 0.5f * (float) std::sin (2 * 3.14159265 * hz * i / sr); return v; };
        auto rms = [&] (const std::vector<float>& v, int from) { double e = 0; for (int i = from; i < (int) v.size(); ++i) e += v[(size_t) i] * v[(size_t) i]; return std::sqrt (e / std::max (1, (int) v.size() - from)); };
        auto runFx = [&] (const FxSettings& f, std::vector<float> l, double bpm = 120)
        {
            TrackFx fx; fx.prepare (sr, 512);
            auto r = l;
            for (int i = 0; i < (int) l.size(); i += 512) fx.process (f, l.data() + i, r.data() + i, std::min (512, (int) l.size() - i), bpm);
            return l;
        };
        auto in = sine (440);
        FxSettings neutral;
        auto out = runFx (neutral, in);
        check (out == in, "FX with nothing turned up leave the sound untouched");
        FxSettings lc; lc.lowCutHz = 400;
        check (rms (runFx (lc, sine (50)), 4000) < rms (sine (50), 4000) * 0.1, "EQ low cut removes 50 Hz");
        FxSettings hc; hc.highCutHz = 2000;
        check (rms (runFx (hc, sine (10000)), 4000) < rms (sine (10000), 4000) * 0.1, "EQ high cut removes 10 kHz");
        FxSettings hs; hs.highDb = -12;
        check (rms (runFx (hs, sine (10000)), 4000) < rms (sine (10000), 4000) * 0.4, "EQ high shelf softens the top");
        FxSettings un; un.unisonVoices = 4; un.unisonCents = 20; un.unisonMix = 0.8f;
        auto u = runFx (un, in);
        const double ur = rms (u, 4000) / rms (in, 4000);
        check (u != in && ur > 0.6 && ur < 1.6, ("Unison thickens without jumping in level (" + std::to_string (ur).substr (0, 4) + "x)").c_str());
        FxSettings ch; ch.chorusMix = 0.6f;
        check (runFx (ch, in) != in, "Chorus changes the sound");
        // delay: an impulse comes back a quarter note later (0.5 s at 120 BPM)
        std::vector<float> imp ((size_t) n, 0.0f); imp[100] = 1.0f;
        FxSettings dl; dl.delayMix = 0.5f; dl.delayDiv = 4; dl.delayFeedback = 0.3f;
        auto e = runFx (dl, imp);
        int at = 0; float best = 0;
        for (int i = 1000; i < n; ++i) if (std::abs (e[(size_t) i]) > best) { best = std::abs (e[(size_t) i]); at = i; }
        check (std::abs (at - (100 + 22050)) < 30 && best > 0.2f, ("Delay echoes on the beat (" + std::to_string (at) + " samples)").c_str());
        FxSettings rv; rv.reverbMix = 0.5f; rv.reverbSize = 0.9f;
        std::vector<float> burst ((size_t) n, 0.0f);
        for (int i = 0; i < 4410; ++i) burst[(size_t) i] = 0.5f * (float) std::sin (2 * 3.14159265 * 440 * i / sr);
        auto rt = runFx (rv, burst);
        check (rms (rt, 13230) > 3e-3 && rms (burst, 13230) == 0, "Reverb rings on after the note stops");
        FxSettings f2; f2.unisonVoices = 3; f2.delayDiv = 5; f2.reverbTone = 0.2f; f2.on = false;
        auto back = FxSettings::fromString (f2.toString());
        check (back.unisonVoices == 3 && back.delayDiv == 5 && std::abs (back.reverbTone - 0.2f) < 1e-4f && ! back.on && ! f2.active(), "FX settings save and load");
        check (fxPresets().size() >= 15 && findFxPreset ("Soft Harp & Bells") != nullptr, "FX presets");
    }
    // the SoundFont player
    if (gBank != nullptr)
    {
        check (gBank->presets.size() > 200 && gBank->has (0, 46) && gBank->has (128, 48), ("factory SoundFont: " + gBank->name + ", " + std::to_string (gBank->presets.size()) + " instruments").c_str());
        auto level = [&] (int prog, bool drums, int note)
        {
            SoundFontPlayer pl; pl.init (gBank, 44100); pl.setProgram (prog, drums);
            std::vector<float> L (512), R (512); double e = 0; double pk = 0;
            for (int b = 0; b < 80; ++b)
            {
                std::vector<MidiEvent> ev;
                if (b == 0) ev.push_back (MidiEvent::noteOn (1, note, 100, 0));
                if (b == 60) ev.push_back (MidiEvent::noteOff (1, note, 0));
                pl.render (ev, L.data(), R.data(), 512);
                for (int i = 0; i < 512; ++i) { e += L[(size_t) i] * L[(size_t) i]; pk = std::max (pk, (double) std::abs (L[(size_t) i])); }
            }
            return pk;
        };
        check (level (46, false, 60) > 0.01, "SoundFont harp plays");
        check (level (48, true, 41) > 0.01 && level (48, true, 36) > 0.01, "SoundFont orchestra kit: timpani and concert bass drum play");
        check (level (8, true, 38) > 0.01, "SoundFont room kit plays");
        const double whistle = level (78, false, 72), trumpet = level (56, false, 72);
        check (whistle > 0 && trumpet > 0 && std::abs (20 * std::log10 (whistle / trumpet)) < 9.0, "SoundFont instruments are level-matched (whistle vs trumpet)");
        // a whole band: Auto picks SoundFont instruments, synth pads stay on the synth
        Band b = newBand ("v10check", 110, 50); bandArp (b, "Silverleaf Harp"); bandChords (b, "Elven Woodland");
        b.sounds[ArpSection] = "Concert Harp"; b.sounds[ChordSection] = "Moonlit Saw Pad";
        auto ts = trackSetupOf (b);
        check (ts.usesSoundFont (ArpSection) && ts.sfProgram[ArpSection] == 46 && ! ts.usesSoundFont (ChordSection)
               && ts.fx[ArpSection].reverbMix > 0 && ! ts.fx[ChordSection].active(), "Auto: harp from the SoundFont with FX, synth pad stays on the synth");
        std::vector<float> l, r;
        std::array<SynthParams, NumSections> sp;
        for (int i = 0; i < NumSections; ++i) sp[(size_t) i] = i == DrumsSection ? SynthParams {} : *findSynthPreset (b.sounds[(size_t) i]);
        renderAudioMulti (b.s, b.pats, sp, b.held, 16, 44100, 2.0, l, r, false, nullptr, 0, nullptr, &ts);
        float pk = 0; for (auto x : l) pk = std::max (pk, std::abs (x));
        check (pk > 0.02f && pk < 1.5f, ("offline render with SoundFont + FX (peak " + std::to_string (pk).substr (0, 4) + ")").c_str());
    }
}

// ---- v11: Rhythm and Harmony buttons, master Enhancer, family FX presets, wider panning

static void runV12Checks()
{
    std::printf ("v12 checks\n");
    // song patterns: a 1-bar arp and a 4-bar melody, 2 patterns each
    EngineSettings st; st.bpm = 120; st.thru = Thru::Off;
    for (int i = 0; i < NumSections; ++i) st.section[(size_t) i].enabled = i == ArpSection || i == MelodySection;
    st.section[ArpSection].bars = 1; st.section[ArpSection].rate = Rate::Sixteenth; st.section[ArpSection].patterns = 2;
    st.section[MelodySection].bars = 4; st.section[MelodySection].rate = Rate::Eighth; st.section[MelodySection].patterns = 2;
    check (std::abs (st.songPartQuarters() - 16.0) < 1e-9 && st.songLength() == 2, "a song pattern is as long as the longest loop (4 bars), 2 of them");
    {
        auto own = Engine::placeStep (st, ArpSection, 16);   // bar 2
        st.songSync = true;
        auto sync = Engine::placeStep (st, ArpSection, 16);
        auto sync2 = Engine::placeStep (st, ArpSection, 64);  // bar 5 = song pattern 2
        auto mel2 = Engine::placeStep (st, MelodySection, 32);
        check (own.pattern == 1 && sync.pattern == 0 && sync2.pattern == 1 && mel2.pattern == 1 && sync.idx == 0 && sync2.idx == 0,
               "Song on: the 1-bar arp stays on pattern 1 for 4 bars and moves to pattern 2 with the melody");
    }
    // 6 patterns, order up to 6
    {
        SectionSettings ss; ss.patterns = 6;
        check (ss.patternCount() == 6 && ss.orderLength() == 6, "6 patterns per section");
        ss.orderLen = 3; ss.order[0] = 0; ss.order[1] = 5; ss.order[2] = 0;
        int p, v; Engine::variantFor (ss, 1, p, v);
        check (p == 5, "the order can use pattern 6");
        Engine::SectionVariants var;
        EngineSettings es; es.section[MelodySection].patterns = 6;
        auto base = makeLinePattern (melodyPresets()[0], TimeSig {}, 4, kMelodyRowOffset, kMelodyRows);
        Engine::buildVariants (es, base, MelodySection, var);
        check (var.count == 6 && ! var.pattern[4].empty() && ! var.pattern[5].empty(), "patterns 5 and 6 are made from pattern 1");
    }
    // Plays in: melody starts in song pattern 2, arp only in 2 and 4
    {
        std::array<Pattern, NumSections> pats;
        pats[MelodySection] = makeLinePattern (melodyPresets()[0], TimeSig {}, 4, kMelodyRowOffset, kMelodyRows);
        pats[ArpSection] = makeArpPattern (arpPresets()[0], TimeSig {}, 1);
        st.songSync = true; st.songParts = 6;
        st.section[ArpSection].patterns = 1; st.section[MelodySection].patterns = 1;
        st.section[MelodySection].playMask = 0b111110;
        st.section[ArpSection].playMask = 0b001010;
        auto notes = renderNotes (st, pats, { 60, 64, 67 }, 16.0 * 6);
        std::array<int, 6> mel {}, arp {};
        for (auto& n : notes)
        {
            int part = std::clamp ((int) ((n.startQ + 1e-4) / 16.0), 0, 5);
            if (n.source == MelodySection) ++mel[(size_t) part];
            if (n.source == ArpSection) ++arp[(size_t) part];
        }
        check (mel[0] == 0 && mel[1] > 0 && mel[5] > 0, ("Plays in: the melody is silent in song pattern 1 and comes in at 2 ("
               + std::to_string (mel[0]) + ", " + std::to_string (mel[1]) + ")").c_str());
        check (arp[0] == 0 && arp[1] > 0 && arp[2] == 0 && arp[3] > 0 && arp[4] == 0 && arp[5] == 0,
               "Plays in: the arp plays only in song patterns 2 and 4");
    }

    // ---- granular and modal synthesis
    {
        int modal = 0, gran = 0;
        for (auto& sp : synthPresets()) { std::string c = sp.category; modal += c == "Modal Bells & Percussion"; gran += c == "Granular Textures"; }
        check (modal >= 12 && gran >= 8 && (int) Wave::NumWaves == 9, "modal and granular synth presets exist (two new wave types)");
        bool allOk = true;
        for (auto& sp : synthPresets())
        {
            std::string c = sp.category;
            if (c != "Modal Bells & Percussion" && c != "Granular Textures" && c != "Modal Strings & Plucks") continue;
            HybridSynth sy; sy.prepare (44100, 44100); sy.params = sp.params;
            std::vector<float> a (44100 * 2), b (44100 * 2);
            sy.render ({ MidiEvent::noteOn (1, 64, 110, 0), MidiEvent::noteOn (1, 67, 100, 0) }, a.data(), b.data(), 44100);
            sy.render ({}, a.data() + 44100, b.data() + 44100, 44100);
            float pk = 0; bool fin = true;
            for (size_t i = 0; i < a.size(); ++i) { fin &= std::isfinite (a[i]) && std::isfinite (b[i]); pk = std::max ({ pk, std::abs (a[i]), std::abs (b[i]) }); }
            if (! fin || pk < 0.01f || pk > 1.2f) { allOk = false; std::printf ("    %s peak %.3f finite %d\n", sp.name, pk, (int) fin); }
        }
        check (allOk, "every modal / granular preset makes sound, finite and not clipped");

        // a struck bell keeps ringing after the key is released
        HybridSynth bell; bell.prepare (44100, 44100); bell.params = synth ("Modal Church Bell");
        std::vector<float> l (44100 * 3), r (44100 * 3);
        bell.render ({ MidiEvent::noteOn (1, 60, 110, 0), MidiEvent::noteOff (1, 60, 2000) }, l.data(), r.data(), 44100);
        for (int i = 1; i < 3; ++i) bell.render ({}, l.data() + i * 44100, r.data() + i * 44100, 44100);
        check (rms (l, 44100, 44100 + 8820) > 0.002, "modal bell rings on after a short note");

        // granular clouds are wide: left and right differ
        HybridSynth gr; gr.prepare (44100, 44100); gr.params = synth ("Granular Aurora Pad");
        std::vector<float> gl (44100 * 2), grr (44100 * 2);
        gr.render ({ MidiEvent::noteOn (1, 60, 100, 0) }, gl.data(), grr.data(), 44100 * 2);
        double side = 0, mid = 0;
        for (size_t i = 44100; i < gl.size(); ++i) { side += std::pow (gl[i] - grr[i], 2); mid += std::pow (gl[i] + grr[i], 2); }
        check (side > mid * 0.05, "granular cloud has stereo width");
    }

    // ---- v13: bells, plucks and bright percussion have modal versions
    {
        int mapped = 0; bool allExist = true;
        for (auto& sp : synthPresets())
            if (const char* mv = modalVersionOf (sp.name))
            {
                ++mapped;
                if (findSynthPreset (mv) == nullptr) { allExist = false; std::printf ("    missing %s\n", mv); }
            }
        check (mapped >= 35 && allExist, ("every bell / pluck / bright percussion sound has a modal version (" + std::to_string (mapped) + ")").c_str());
        check (modalVersionOf ("Modal Concert Harp") == nullptr && modalVersionOf ("French Horns") == nullptr, "modal sounds and other sounds stay as they are");
        // the plucked-string material: a sharp attack that decays like a harp
        HybridSynth h; h.prepare (44100, 44100); h.params = synth ("Modal Concert Harp");
        std::vector<float> l (44100 * 2), r (44100 * 2);
        h.render ({ MidiEvent::noteOn (1, 57, 110, 0), MidiEvent::noteOff (1, 57, 4410) }, l.data(), r.data(), 44100);
        h.render ({}, l.data() + 44100, r.data() + 44100, 44100);
        const double a = rms (l, 0, 2205), b = rms (l, 22050, 26460), c = rms (l, 66150, 70560);
        std::printf ("    harp rms %.4f %.4f %.4f\n", a, b, c);
        check (a > 0.01 && b < a && c < b && c > a * 0.005, "modal harp (string material): plucked attack, then a ringing decay");
    }
}

static void runV11Checks()
{
    std::printf ("v11 checks\n");
    check (rhythmTypes().size() >= 18 && harmonyTypeNames().size() == 10, ("rhythm types (" + std::to_string (rhythmTypes().size()) + ") and harmony types").c_str());
    std::array<Pattern, NumSections> pats;
    int bo = 4;
    // whole-bar chords, so Rhythm has long notes to re-strike
    pats[ChordSection] = makeChordPattern (chordProgressions()[0], chordRhythms()[0], TimeSig {}, Rate::Eighth, bo);
    pats[MelodySection] = makeLinePattern (melodyPresets()[0], TimeSig {}, 4, kMelodyRowOffset, kMelodyRows);
    auto only = [] (int sec)
    {
        EngineSettings s; s.bpm = 120; s.thru = Thru::Off;
        for (int i = 0; i < NumSections; ++i) s.section[(size_t) i].enabled = i == sec;
        s.chordStyle = ChordStyle::Pad;
        return s;
    };
    auto ofSrc = [] (const std::vector<TimedNote>& v, int s) { std::vector<TimedNote> o; for (auto& n : v) if (n.source == s) o.push_back (n); return o; };
    {
        auto s = only (ChordSection);
        auto plain = ofSrc (renderNotes (s, pats, { 60, 64, 67 }, 16.0), ChordSection);
        s.section[ChordSection].rhythm = true;
        int gallop = 0; for (size_t i = 0; i < rhythmTypes().size(); ++i) if (std::string (rhythmTypes()[i].name) == "Gallop") gallop = (int) i;
        s.section[ChordSection].rhythmType = gallop;
        auto rh = ofSrc (renderNotes (s, pats, { 60, 64, 67 }, 16.0), ChordSection);
        bool onGrid = true;
        for (auto& n : rh)
        {
            double f = n.startQ - std::floor (n.startQ + 1e-6);
            if (! (std::abs (f) < 0.03 || std::abs (f - 0.5) < 0.03 || std::abs (f - 0.75) < 0.03 || std::abs (f - 1) < 0.03)) onGrid = false;
        }
        check (! plain.empty() && rh.size() >= plain.size() * 4 && onGrid,
               ("Rhythm Gallop re-strikes held pad chords on 1, the 8th and the last 16th (" + std::to_string (plain.size()) + " -> " + std::to_string (rh.size()) + " notes)").c_str());
        s.section[ChordSection].rhythmType = 2;   // Pulsing Quarters
        auto q = ofSrc (renderNotes (s, pats, { 60, 64, 67 }, 16.0), ChordSection);
        bool quarters = true; for (auto& n : q) if (std::abs (n.startQ - std::round (n.startQ)) > 0.03) quarters = false;
        check (quarters && q.size() > plain.size() * 2, "Rhythm Pulsing Quarters plays on the beats");
    }
    {
        auto s = only (MelodySection);
        s.melodyMode = MelodyMode::Scale;
        auto plain = ofSrc (renderNotes (s, pats, { 60, 64, 67 }, 16.0), MelodySection);
        s.section[MelodySection].harmony = true; s.section[MelodySection].harmonyType = (int) HarmonyType::ThirdAbove;
        auto h = ofSrc (renderNotes (s, pats, { 60, 64, 67 }, 16.0), MelodySection);
        int thirds = 0, inKey = 0;
        for (auto& m : plain)
            for (auto& x : h)
                if (std::abs (x.startQ - m.startQ) < 1e-6 && (x.note - m.note == 3 || x.note - m.note == 4)) { ++thirds; break; }
        for (auto& x : h) if (snapToScale (x.note, 0, 0) == x.note) ++inKey;
        check (h.size() == plain.size() * 2 && thirds == (int) plain.size() && inKey == (int) h.size(),
               ("Harmony 3rd Above: every melody note gets a diatonic 3rd above (" + std::to_string (thirds) + "/" + std::to_string (plain.size()) + ")").c_str());
        s.section[MelodySection].harmonyType = (int) HarmonyType::Choir;
        auto c = ofSrc (renderNotes (s, pats, { 60, 64, 67 }, 16.0), MelodySection);
        check (c.size() == plain.size() * 3, "Harmony Choir adds a 3rd above and a 6th below");
        s.section[MelodySection].harmonyType = (int) HarmonyType::ChordToneAbove;
        bool ok = true;
        for (auto& x : ofSrc (renderNotes (s, pats, { 60, 64, 67 }, 16.0), MelodySection)) if (x.note < 0 || x.note > 127) ok = false;
        check (ok, "Harmony Chord Tone Above stays in range");
    }
    // the Enhancer
    {
        const double sr = 44100; const int n = 44100;
        auto tone = [&] (double hz, float amp, float side)
        {
            std::vector<float> l ((size_t) n), r ((size_t) n);
            for (int i = 0; i < n; ++i) { float x = amp * (float) std::sin (2 * 3.14159265 * hz * i / sr); l[(size_t) i] = x * (1 + side); r[(size_t) i] = x * (1 - side); }
            return std::make_pair (l, r);
        };
        auto run = [&] (MixerSettings m, std::pair<std::vector<float>, std::vector<float>> io)
        {
            MasterBus b; b.prepare (sr);
            b.process (m, io.first.data(), io.second.data(), n);
            return io;
        };
        auto lvl = [&] (const std::vector<float>& x) { return 20 * std::log10 (rms (x, (size_t) n / 2, (size_t) n) + 1e-12); };
        MixerSettings flat; flat.limiterOn = false; flat.compRatio = 1; flat.compMakeupDb = 0; flat.mudDb = 0; flat.rumbleHz = 20; flat.hissHz = 20000;
        MixerSettings zero = flat; zero.enhOn = true; zero.enhAmount = 0;
        double worst = 0;
        for (double hz : { 100.0, 220.0, 1000.0, 3200.0, 8000.0 })
        {
            auto in = tone (hz, 0.3f, 0);
            worst = std::max (worst, std::abs (lvl (run (zero, in).first) - lvl (in.first)));
        }
        check (worst < 0.5, ("Enhancer crossover is flat at amount 0 (within " + std::to_string (worst).substr (0, 4) + " dB)").c_str());
        MixerSettings off = flat; off.enhOn = false;
        MixerSettings loud = flat; loud.enhOn = true; loud.enhAmount = 1; loud.enhPreset = 5;   // Epic Loud
        auto q = tone (1000, 0.05f, 0);
        const double gain = lvl (run (loud, q).first) - lvl (run (off, q).first);
        check (gain > 2.0 && gain < 14.0, ("Enhancer Epic Loud lifts a quiet mix (" + std::to_string (gain).substr (0, 4) + " dB)").c_str());
        MixerSettings wide = flat; wide.enhOn = true; wide.enhAmount = 1; wide.enhPreset = 4;   // Wide Cinematic
        auto st = tone (5000, 0.2f, 0.3f);
        auto w = run (wide, st), o = run (off, st);
        auto sideOf = [&] (const std::pair<std::vector<float>, std::vector<float>>& x)
        { std::vector<float> d ((size_t) n); for (int i = 0; i < n; ++i) d[(size_t) i] = x.first[(size_t) i] - x.second[(size_t) i]; return lvl (d); };
        auto lowSt = tone (80, 0.2f, 0.3f);
        check (sideOf (w) > sideOf (o) + 1.0 && sideOf (run (wide, lowSt)) < sideOf (run (off, lowSt)),
               "Enhancer Wide Cinematic widens the highs and keeps the lows centred");
        bool finite = true;
        for (size_t pi = 0; pi < enhancerPresets().size(); ++pi)
        {
            MixerSettings m; m.enhPreset = (int) pi; m.enhAmount = 1;
            auto x = run (m, tone (440, 0.9f, 0.2f));
            for (float v : x.first) if (! std::isfinite (v) || std::abs (v) > 1.0f) finite = false;
        }
        check (finite && enhancerPresets().size() >= 8, ("all " + std::to_string (enhancerPresets().size()) + " Enhancer presets stay clean and under the limiter").c_str());
    }
    // family FX presets
    {
        bool all = true;
        for (const char* nm : { "Brass Section", "Brass Fanfare Bright", "Low Brass Power", "Strings Section", "Strings Lush", "Strings Pizzicato",
                                "Bass Tight", "Bass Deep Orchestral", "Woodwinds Breath", "Woodwinds Pastoral", "Percussion Punch", "Drums Big Room",
                                "Timpani & Toms Thunder" })
            if (findFxPreset (nm) == nullptr) all = false;
        check (all, "family FX presets: brass, strings, bass, woodwinds, percussion and drums");
        auto is = [] (const char* a, const char* b) { return std::string (a) == b; };
        check (is (autoFxPreset (61, "", ArpSection), "Brass Section") && is (autoFxPreset (73, "", MelodySection), "Woodwinds Breath")
               && is (autoFxPreset (48, "", ChordSection), "Strings Section") && is (autoFxPreset (42, "", BassSection), "Bass Deep Orchestral")
               && is (autoFxPreset (48, "", DrumsSection), "Drums Big Room") && is (autoFxPreset (47, "", BassSection), "Timpani & Toms Thunder")
               && is (autoFxPreset (-1, "Elven Flute", MelodySection), "Woodwinds Breath") && is (autoFxPreset (-1, "Moonlit Saw Pad", ChordSection), "Dry (no FX)"),
               "Auto FX picks the family preset for SoundFont and built-in instruments");
        bool brassEq = findFxPreset ("Brass Section")->lowCutHz > 50 && findFxPreset ("Bass Tight")->highCutHz < 8000
                       && findFxPreset ("Woodwinds Breath")->lowCutHz > 100 && findFxPreset ("Drums Big Room")->lowDb > 2;
        check (brassEq, "family EQ: brass and winds cut the lows, bass rolls off the top, drums get weight");
    }
    {
        MixerSettings m; m.pan = { 0.35f, -0.3f, 0.0f, -0.1f, 0.0f, 0.4f, 0.0f };
        float al, ar, cl, cr; sectionGains (m, ArpSection, al, ar); sectionGains (m, ChordSection, cl, cr);
        check (ar > al * 1.4f && cl > cr * 1.4f, "default panning spreads the arp right and the chords left");
    }
}

static void runV9Checks()
{
    std::printf ("v9 checks\n");
    auto seqOf = [] (const SectionSettings& ss, int n)
    {
        std::string out;
        for (int c = 0; c < n; ++c) { int p, v; Engine::variantFor (ss, c, p, v); out += (c ? " " : "") + std::to_string (p * 4 + v); }
        return out;
    };
    {
        // order 1 2 1 3 with Var on pattern 1 only (values are pattern * 4 + variation)
        SectionSettings ss; ss.patterns = 1; ss.varLoop = true;
        ss.orderLen = 4; ss.order[0] = 0; ss.order[1] = 1; ss.order[2] = 0; ss.order[3] = 2;
        auto a = seqOf (ss, 9);
        check (ss.patternCount() == 3 && ss.orderLength() == 4, "order 1 2 1 3 makes 3 patterns, 4 loops per pass");
        check (a == "0 4 1 8 2 4 3 8 1", ("order 1 2 1 3, Var on pattern 1 only (" + a + ")").c_str());
        ss.varLoop = false; ss.varMore = { false, true, false };
        auto b = seqOf (ss, 8);
        check (b == "0 4 0 8 0 4 0 9", ("Var on pattern 3 only (" + b + ")").c_str());
        SectionSettings plain; plain.patterns = 3;
        check (seqOf (plain, 6) == "0 4 8 0 4 8", "no order = 1 2 3 in turn");
    }
    {
        // a hand-made pattern 2 plays instead of the one made from pattern 1
        EngineSettings s;
        for (int i = 0; i < NumSections; ++i) s.section[(size_t) i].enabled = i == ArpSection;
        s.section[ArpSection].bars = 1;
        std::array<Pattern, NumSections> pats, solo;
        pats[ArpSection] = makeArpPattern (arpPresets()[0], s.timeSig, 1);
        auto mine = makeArpPattern (arpPresets()[5], s.timeSig, 1);
        solo[ArpSection] = mine;
        UserPatternSet u; u.owned[ArpSection][0] = true; u.patterns[ArpSection][0] = mine;
        auto so = s; so.section[ArpSection].orderLen = 1; so.section[ArpSection].order[0] = 1;   // order "2"
        auto a = renderNotes (so, pats, { 60, 64, 67 }, 8.0, false, &u);
        auto b = renderNotes (s, solo, { 60, 64, 67 }, 8.0);
        bool same = a.size() == b.size() && ! a.empty();
        for (size_t i = 0; same && i < a.size(); ++i) same = a[i].note == b[i].note && std::abs (a[i].startQ - b[i].startQ) < 1e-6;
        check (same, "a hand-made pattern 2 plays as drawn (order \"2\")");
        auto c = renderNotes (so, pats, { 60, 64, 67 }, 8.0);   // not hand-made: made from pattern 1
        bool differs = c.size() != b.size();
        for (size_t i = 0; ! differs && i < c.size(); ++i) differs = c[i].note != b[i].note;
        check (differs && ! c.empty(), "without it pattern 2 is made from pattern 1");
        // order 1 2: bar 1 = pattern 1, bar 2 = the hand-made pattern
        auto s12 = s; s12.section[ArpSection].orderLen = 2; s12.section[ArpSection].order[0] = 0; s12.section[ArpSection].order[1] = 1;
        auto d = renderNotes (s12, pats, { 60, 64, 67 }, 8.0, false, &u);
        auto e1 = renderNotes (s, pats, { 60, 64, 67 }, 4.0);
        std::vector<int> bar2, mineBar;
        for (auto& n : d) if (n.startQ >= 3.99 && n.startQ < 7.99) bar2.push_back (n.note);
        for (auto& n : b) if (n.startQ < 3.99) mineBar.push_back (n.note);
        size_t bar1 = 0; for (auto& n : d) if (n.startQ < 3.99) ++bar1;
        e1.erase (std::remove_if (e1.begin(), e1.end(), [] (const TimedNote& n) { return n.startQ >= 3.99; }), e1.end());
        if (! (bar2 == mineBar && bar1 == e1.size())) std::printf ("    bar2 %zu mine %zu bar1 %zu e1 %zu\n", bar2.size(), mineBar.size(), bar1, e1.size());
        check (bar2 == mineBar && bar1 == e1.size(), "order 1 2: pattern 1, then the hand-made pattern 2");
    }
}

static void runV8Checks()
{
    std::printf ("v8 checks\n");
    // generated phrases sometimes start late and sometimes end early, never empty, always in the grid
    struct G { const char* name; std::function<Pattern (std::mt19937&)> gen; int rows; int bars; Rate rate; };
    std::vector<G> gens {
        { "melody",  [] (std::mt19937& r) { return generateMelody (r, TimeSig {}, Rate::Eighth, 4); },     kMelodyRows,  4, Rate::Eighth },
        { "counter", [] (std::mt19937& r) { return generateCounter (r, TimeSig {}, Rate::Eighth, 4); },    kCounterRows, 4, Rate::Eighth },
        { "bass",    [] (std::mt19937& r) { return generateBass (r, TimeSig {}, Rate::Eighth, 4); },       kBassRows,    4, Rate::Eighth },
        { "arp",     [] (std::mt19937& r) { return generateArp (r, TimeSig {}, Rate::Sixteenth, 2); },     12,           2, Rate::Sixteenth },
        { "chords",  [] (std::mt19937& r) { return generateChords (r, TimeSig {}, Rate::Eighth, 4); },     7,            4, Rate::Eighth },
        { "drums",   [] (std::mt19937& r) { return generateDrums (r, TimeSig {}, Rate::Sixteenth, 2); },   kDrumRows,    2, Rate::Sixteenth } };
    for (auto& g : gens)
    {
        int lateStart = 0, earlyEnd = 0, bad = 0, downbeatLost = 0;
        const double total = stepsPerBar (TimeSig {}, g.rate) * (double) g.bars;
        for (unsigned seed = 1; seed <= 80; ++seed)
        {
            std::mt19937 r (seed);
            auto p = g.gen (r);
            if (p.notes.size() < 2) { ++bad; continue; }
            double first = 1e9, last = 0;
            for (auto& n : p.notes)
            {
                if (n.row < 0 || n.row >= g.rows || n.start < 0 || n.start + n.length > total + 1e-6) ++bad;
                first = std::min (first, n.start); last = std::max (last, n.start + n.length);
            }
            if (first > 0) ++lateStart;
            if (last < total - 1e-6) ++earlyEnd;
            if ((std::string (g.name) == "chords" || std::string (g.name) == "drums") && first > 0) ++downbeatLost;
        }
        const bool wantsLate = std::string (g.name) != "chords" && std::string (g.name) != "drums";
        check (bad == 0 && downbeatLost == 0 && earlyEnd >= 8 && earlyEnd <= 72 && (! wantsLate || (lateStart >= 8 && lateStart <= 72)),
               ("Gen " + std::string (g.name) + ": " + std::to_string (lateStart) + "/80 start late, " + std::to_string (earlyEnd)
                + "/80 end early, none empty or off the grid").c_str());
    }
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

    Demo b; b.s.thru = Thru::Off; setArp (b, "Mountain Pass", 1); setChords (b, "Hero's Dawn", "Sustained");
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

    // ---- v4: Melody + Bass sections, note length / rests / accents / range / density, channels
    {
        check (melodyPresets().size() >= 80 && bassPresets().size() >= 45, "80+ melody and 45+ bass presets");
        check (arpPresets().size() >= 210 && chordProgressions().size() >= 190 && synthPresets().size() >= 150,
               "210+ arps, 190+ progressions, 150+ synth sounds");
        bool linesOk = true;
        for (auto& lp : melodyPresets())
        {
            auto pat = makeLinePattern (lp, TimeSig {}, std::max (1, linePresetBars (lp, TimeSig {})), kMelodyRowOffset, kMelodyRows);
            if (pat.empty()) { linesOk = false; std::printf ("    empty melody: %s\n", lp.name); }
            for (auto& n : pat.notes) if (n.row < 0 || n.row >= kMelodyRows) { linesOk = false; std::printf ("    melody row out of grid: %s\n", lp.name); break; }
        }
        for (auto& lp : bassPresets())
        {
            auto pat = makeLinePattern (lp, TimeSig {}, std::max (1, linePresetBars (lp, TimeSig {})), kBassRowOffset, kBassRows);
            if (pat.empty()) { linesOk = false; std::printf ("    empty bass: %s\n", lp.name); }
            for (auto& n : pat.notes) if (n.row < 0 || n.row >= kBassRows) { linesOk = false; std::printf ("    bass row out of grid: %s\n", lp.name); break; }
        }
        for (auto& lp : counterPresets())
        {
            auto pat = makeLinePattern (lp, TimeSig {}, std::max (1, linePresetBars (lp, TimeSig {})), kCounterRowOffset, kCounterRows);
            if (pat.empty()) { linesOk = false; std::printf ("    empty counter: %s\n", lp.name); }
            for (auto& n : pat.notes) if (n.row < 0 || n.row >= kCounterRows) { linesOk = false; std::printf ("    counter row out of grid: %s\n", lp.name); break; }
        }
        bool drumsOk = true;
        for (auto& dp : drumPresets())
        {
            auto pat = makeArpPattern (dp, TimeSig {}, 1);
            if (pat.empty()) { drumsOk = false; std::printf ("    empty groove: %s\n", dp.name); }
            for (auto& n : pat.notes) if (n.row < 0 || n.row >= kDrumRows) { drumsOk = false; std::printf ("    groove row out of kit: %s\n", dp.name); break; }
        }
        check (linesOk && drumsOk, "every melody, bass, counter and drum preset builds notes inside its grid");

        auto only = [] (int section)
        {
            EngineSettings s; s.bpm = 120;
            for (int i = 0; i < NumSections; ++i) s.section[(size_t) i].enabled = (i == section);
            return s;
        };
        auto bySource = [] (const std::vector<TimedNote>& v, int src)
        {
            std::vector<TimedNote> o; for (auto& n : v) if (n.source == src) o.push_back (n); return o;
        };
        // melody: degree rows from the key's tonic, placed around middle C
        {
            auto s = only (MelodySection); s.melodyMode = MelodyMode::Scale;
            std::array<Pattern, NumSections> pats;
            for (int k = 0; k < 8; ++k) pats[MelodySection].addOrReplace ({ (double) k, 1.0, kMelodyRowOffset + k, 0.8f });
            s.section[MelodySection].bars = 1;
            auto n = renderNotes (s, pats, { 60, 64, 67 }, 4.0);
            bool ok = n.size() == 8 && n[0].note == 60 && n[2].note == 64 && n[7].note == 72;
            check (ok, "melody rows are scale degrees from the tonic (C D E ... C)");
            s.section[MelodySection].rests = 1.0f;
            check (renderNotes (s, pats, { 60 }, 4.0).empty(), "Rests 100% silences every note");
            s.section[MelodySection].rests = 0.0f; s.section[MelodySection].accents = 0.5f;
            auto acc = renderNotes (s, pats, { 60 }, 8.0);
            int loud = 0; for (auto& x : acc) if (x.velocity > 110) ++loud;
            check (loud > 0 && loud < (int) acc.size(), "Accents make some notes louder");
            s.section[MelodySection].accents = 0.0f; s.section[MelodySection].range = 1;
            auto rg = renderNotes (s, pats, { 60 }, 8.0);
            check (rg.size() == 16 && rg[8].note == rg[0].note + 12, "Range +1 plays the second pass an octave higher");
            s.section[MelodySection].range = 0; s.section[MelodySection].noteLength = NoteLength::Quarter; s.section[MelodySection].gate = 1.0f;
            auto nl = renderNotes (s, pats, { 60 }, 8.0);
            bool allQ = ! nl.empty();
            for (auto& x : nl) if (x.startQ < 6.5) allQ &= std::abs (x.lengthQ - 1.0) < 2e-3;   // (the last ones are cut at the end of the render)
            if (! allQ) for (auto& x : nl) std::printf ("      %.3f len %.3f\n", x.startQ, x.lengthQ);
            check (allQ, "Note Length 1/4 sets every note to a quarter");
            s.section[MelodySection].noteLength = NoteLength::Random;
            auto rl = renderNotes (s, pats, { 60 }, 4.0);
            std::set<int> lens; for (auto& x : rl) lens.insert ((int) std::lround (x.lengthQ * 100));
            check (lens.size() >= 2, "Note Length Random gives notes different lengths");
            s.section[MelodySection].noteLength = NoteLength::AsDrawn;
            s.section[MelodySection].density = 0.0f;
            check (renderNotes (s, pats, { 60 }, 4.0).empty(), "Density 0% plays no notes");
            Pattern sparse; sparse.addOrReplace ({ 0.0, 1.0, kMelodyRowOffset, 0.8f });
            pats[MelodySection] = sparse;
            s.section[MelodySection].density = 1.0f;
            auto d1 = renderNotes (s, pats, { 60 }, 16.0).size();
            s.section[MelodySection].density = 2.0f;
            auto d2 = renderNotes (s, pats, { 60 }, 16.0).size();
            check (d2 > d1 * 3, ("Density 200% fills empty steps with extra notes (" + std::to_string (d1) + " -> " + std::to_string (d2) + ")").c_str());
            s.section[MelodySection].density = 1.0f; s.section[MelodySection].channel = 5;
            auto ch = renderNotes (s, pats, { 60 }, 4.0);
            check (! ch.empty() && ch[0].channel == 5 && ch[0].source == MelodySection, "a section can send on its own MIDI channel");
        }
        // bass follows the chord sequencer's root, low register
        {
            auto s = only (BassSection);
            s.section[ChordSection].enabled = true;
            s.thru = Thru::Off;
            std::array<Pattern, NumSections> pats;
            pats[ChordSection].addOrReplace ({ 0.0, 8.0, 0, 0.8f });   // I  (C)
            pats[ChordSection].addOrReplace ({ 8.0, 8.0, 3, 0.8f });   // IV (F)
            s.section[ChordSection].bars = 2;
            pats[BassSection].addOrReplace ({ 0.0, 8.0, kBassRowOffset, 0.8f });
            s.section[BassSection].bars = 1;
            auto b = bySource (renderNotes (s, pats, { 60, 64, 67 }, 8.0), BassSection);
            check (b.size() == 2 && b[0].note % 12 == 0 && b[1].note % 12 == 5 && b[0].note <= 50 && b[1].note <= 50,
                   "bass follows the chord root (C then F, low register)");
            s.bassDouble = BassDouble::OctaveUp;
            auto d = bySource (renderNotes (s, pats, { 60, 64, 67 }, 8.0), BassSection);
            check (d.size() == 4, "bass doubling adds an octave");
            s.bassDouble = BassDouble::Off; s.bassMode = BassMode::PedalTonic;
            auto pt = bySource (renderNotes (s, pats, { 60, 64, 67 }, 8.0), BassSection);
            check (pt.size() == 2 && pt[1].note % 12 == 0, "Pedal Tonic stays on the key's tonic");
        }
        // a slower rate change keeps the arp going (it used to wait for the old step position)
        {
            Engine e;
            e.settings.section[ChordSection].enabled = false;
            e.settings.section[MelodySection].enabled = false;
            e.settings.section[BassSection].enabled = false;
            e.settings.bpm = 120; e.settings.syncToHost = false;
            e.patterns[ArpSection] = makeArpPattern (arpPresets()[(size_t) findArp ("Mountain Pass")], e.settings.timeSig, 1);
            e.prepare (48000);
            std::vector<MidiEvent> in, out;
            HostInfo host;
            int after = 0;
            for (int blk = 0; blk < 400; ++blk)
            {
                in.clear(); out.clear();
                if (blk == 2) for (int nn : { 60, 64, 67 }) in.push_back (MidiEvent::noteOn (1, nn, 100, 0));
                if (blk == 150) e.settings.section[ArpSection].rate = Rate::Quarter;
                e.process (in, 512, host, out);
                if (blk > 150 && blk < 150 + 94)   // within one bar at 120 BPM
                    for (auto& ev : out) if (ev.isNoteOn()) ++after;
            }
            check (after >= 1, "switching the arp to a slower rate keeps it playing");
        }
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
    bool allTagged = true;
    for (auto& n : e.patterns[RecordSection].notes) allTagged = allTagged && n.source == ArpSection;
    check (allTagged, "recorded notes remember they came from the Arp (played back on its instrument)");

    runV5Checks();
    runV7Checks();
    runV8Checks();
    runV9Checks();
    runV10Checks();
    runV11Checks();
    runV12Checks();
}

int main (int argc, char** argv)
{
    {
        // v10: demos play real instruments from the factory SoundFont (GeneralUser GS)
        const char* env = std::getenv ("CHORDPEGGIO_SOUNDFONT");
        std::string err;
        if (env != nullptr && *env) gBank = SoundFontBank::load (env, err);
        if (gBank == nullptr) { std::printf ("No SoundFont (set CHORDPEGGIO_SOUNDFONT): SoundFont checks skipped, demos use the built-in synth. %s\n", err.c_str()); }
    }
    runChecks();
    if (argc > 1 && std::string (argv[1]) == "--checks-only") return failures == 0 ? 0 : 1;
    std::string dir = argc > 1 ? argv[1] : ".";
    std::printf ("\nRendering v10 demos to %s\n", dir.c_str());
    // The plugin's default mix: section faders and pans, master EQ / compressor / limiter on.
    MixerSettings mix;
    mix.volumeDb = { -3.0f, -4.0f, 0.0f, -1.0f, -2.0f, -4.0f, -3.0f };
    mix.pan = { 0.35f, -0.3f, 0.0f, -0.1f, 0.0f, 0.4f, 0.0f };

    std::vector<Band> bands;
    // sounds order: Arp, Chord, Record, Melody, Bass, (Counter set by bandCounter), (Drums = kit)
    auto add = [&] (Band b, std::array<const char*, 5> s5)
    {
        for (int i = 0; i < 5; ++i) b.sounds[(size_t) i] = s5[(size_t) i];
        if (b.renderBars == 0) b.renderBars = std::min (24, std::max (8, cycleBars (b)));
        bands.push_back (b);
    };
    // ---- v9 demos
    auto pad = [&] (const char* file, double bpm, int root, const char* arpName, const char* prog, const char* arpSnd, const char* padSnd)
    {
        auto b = newBand (file, bpm, root); bandArp (b, arpName, 2); bandChords (b, prog); b.s.chordStyle = ChordStyle::Pad;
        b.s.section[ChordSection].velocity = 0.7f; b.s.section[ArpSection].velocity = 0.85f;
        b.sounds[ArpSection] = arpSnd; b.sounds[ChordSection] = padSnd; b.renderBars = 8;
        return b;
    };
    auto five = [] (Band& b) { return std::array<const char*, 5> { b.sounds[0], b.sounds[1], b.sounds[2], b.sounds[3], b.sounds[4] }; };
    { auto b = pad ("01_respite_healing_fountain_pad_and_arp", 72, 55, "Fountain Ripples", "Healing Fountain", "Moon Harp", "Fountain Mist Pad"); add (b, five (b)); }
    { auto b = pad ("02_respite_inn_at_twilight", 76, 50, "Quiet Hearth", "Inn at Twilight", "Elven Lute", "Warm Analog Pad"); add (b, five (b)); }
    { auto b = pad ("03_respite_peaceful_weapon_shop", 84, 53, "Peaceful Weapon Shop", "Quiet Weapon Shop", "Bard's Lute Bright", "Soft Square Pad");
      bandLine (b, BassSection, "Resting Roots"); b.sounds[BassSection] = "Harp Bass"; add (b, five (b)); }
    { auto b = pad ("04_respite_save_crystal", 70, 48, "Save Point Glow", "Save Crystal", "Crystal Lyre", "Glass Choir Pad"); add (b, five (b)); }
    { auto b = pad ("05_respite_wishing_well_with_counter", 72, 51, "Wishing Well", "Healing Fountain", "Spirit Bells", "Shimmer Pad");
      bandCounter (b, "Fountain Echo", "Faerie Ocarina"); add (b, five (b)); }
    { auto b = pad ("06_respite_temple_garden", 64, 55, "Healing Spring", "Temple Garden", "Rune Kalimba", "Dreamweaver Pad"); add (b, five (b)); }
    { auto b = newBand ("07_monster_intro_lizardmen_ambush", 138, 52); bandLine (b, MelodySection, "Lizardman Warcry"); bandArp (b, "Lizardmen Ambush");
      bandChords (b, "Lizardmen Swamp"); bandLine (b, BassSection, "Swamp Creep"); bandDrums (b, "Lizardmen Drums", "Medieval War Drums");
      evolve (b, MelodySection, 2, true, Behavior::Brass); order (b, MelodySection, "1 2 1 2");
      add (b, { "Spiccato Strings", "Low Strings Ominous", "Concert Harp", "Dwarven Horn", "Cello & Bass Section" }); }
    { auto b = newBand ("08_monster_intro_golem_awakens", 84, 45); bandLine (b, MelodySection, "The Golem Rises"); bandArp (b, "Golem Awakens", 2);
      bandChords (b, "Stone Golem"); bandLine (b, BassSection, "Golem Steps"); bandDrums (b, "Golem Footfalls", "Dungeon Percussion");
      b.s.chordStyle = ChordStyle::Power; b.renderBars = 8;
      add (b, { "Titan Hammer Harp", "Dark Matter Pad", "Concert Harp", "Imperial Trombones", "Tuba Section" }); }
    { auto b = newBand ("09_monster_intro_werewolf_moonrise", 150, 50); bandLine (b, MelodySection, "Howl at the Moon"); bandArp (b, "Werewolf Moonrise");
      bandChords (b, "Werewolf Hunt"); bandLine (b, BassSection, "Werewolf Chase Bass"); bandDrums (b, "Werewolf Pounce", "Orchestral Battle Kit");
      evolve (b, ArpSection, 3, true, Behavior::Strings); order (b, ArpSection, "1 2 1 3");
      add (b, { "Spiccato Strings", "Tremolo Strings", "Concert Harp", "Wyrm Cello", "Cello & Bass Section" }); }
    { auto b = newBand ("10_monster_intro_cyclops_rampage", 120, 55); bandLine (b, MelodySection, "Cyclops Charge"); bandArp (b, "Cyclops Stomp");
      bandChords (b, "Cyclops Cave"); bandLine (b, BassSection, "Golem Steps"); bandDrums (b, "Cyclops Rampage", "Medieval War Drums");
      b.s.chordStyle = ChordStyle::Power; evolve (b, DrumsSection, 2, true, Behavior::Percussion);
      add (b, { "Low Brass", "Epic Brass Stabs", "Concert Harp", "War Horns", "Tuba" }); }
    { auto b = newBand ("11_spooky_ghoul_feast", 104, 57); b.s.timeSig.num = 3; bandLine (b, MelodySection, "Ghoul's Dance"); bandArp (b, "Ghoul Crawl");
      bandChords (b, "Ghoul Banquet", "Waltz 1-2-3"); bandLine (b, BassSection, "Skeleton Shuffle"); b.renderBars = 12;
      add (b, { "Pizzicato", "Vampire Castle Organ", "Concert Harp", "Glass Harmonica", "Contrabass Pizzicato" }); }
    { auto b = newBand ("12_spooky_wight_barrow", 60, 59); bandLine (b, MelodySection, "Wight's Lament"); bandArp (b, "Wight Procession", 2);
      bandChords (b, "Wight Barrow"); bandLine (b, BassSection, "Crypt Pedal"); bandDrums (b, "Wight Funeral Toll", "Dungeon Percussion");
      add (b, { "Tubular Bells", "Undead Choir", "Concert Harp", "Sirens Choir", "Low Choir Bass" }); }
    { auto b = newBand ("13_spooky_skeleton_warriors", 126, 52); bandLine (b, MelodySection, "Bones Rise Again"); bandArp (b, "Skeleton Warrior March");
      bandChords (b, "Skeleton Warriors"); bandLine (b, BassSection, "Skeleton Shuffle"); bandDrums (b, "Skeleton Warrior Drums", "Dungeon Percussion");
      evolve (b, MelodySection, 2, true); order (b, MelodySection, "1 1 2 1");
      add (b, { "Pizzicato", "Low Strings Ominous", "Concert Harp", "Marimba", "Contrabass Pizzicato" }); }
    { auto b = pad ("14_spooky_ghast_hollow", 70, 49, "Ghast Lullaby", "Ghast Hollow", "Music Box", "Dark Matter Pad");
      bandCounter (b, "Monster Approaches", "FX Ghoul Moan"); add (b, five (b)); }
    { auto b = newBand ("15_fanfare_throne_room_brass", 104, 58); bandLine (b, MelodySection, "Throne Room Herald"); bandArp (b, "Throne Room Entrance");
      bandChords (b, "Throne Room Fanfare"); bandLine (b, BassSection, "Royal Steps"); bandCounter (b, "Trombone Countertheme", "Imperial Trombones");
      bandDrums (b, "Fanfare Snare Roll", "Marching Army Kit"); evolve (b, MelodySection, 2, true, Behavior::Brass);
      add (b, { "Royal Brass Ensemble", "Brass Swell", "Concert Harp", "Fanfare Trumpets Bright", "Tuba Section" }); }
    { auto b = newBand ("16_fanfare_for_the_crown", 112, 51); bandLine (b, MelodySection, "Fanfare for the Crown"); bandArp (b, "Royal Proclamation");
      bandChords (b, "King's Arrival"); bandLine (b, BassSection, "Coronation Steps"); bandCounter (b, "Horn Echo Fanfare", "French Horns");
      bandDrums (b, "Throne Room Timpani", "Marching Army Kit");
      add (b, { "Herald Brass Section", "Royal Brass Ensemble", "Concert Harp", "Royal Trumpets", "Tuba" }); }
    { auto b = newBand ("17_tavern_brewers_reel", 138, 50); bandLine (b, MelodySection, "Brewer's Reel"); bandArp (b, "Ale House Reel");
      bandChords (b, "Ale and Song"); bandLine (b, BassSection, "Barrel Roll Bass"); bandDrums (b, "Mead Hall Thump", "Medieval Folk Kit");
      evolve (b, MelodySection, 2, true, Behavior::Strings);
      add (b, { "Bard's Lute Bright", "Tavern Accordion", "Concert Harp", "Tavern Fiddle", "Contrabass Pizzicato" }); }
    { auto b = newBand ("18_tavern_one_more_round", 120, 55); bandLine (b, MelodySection, "One More Round"); bandArp (b, "Tankard Strum");
      bandChords (b, "Mead Hall Chorus"); bandLine (b, BassSection, "Oompah Tavern"); bandCounter (b, "Squeezebox Answer", "Goblin Squeezebox");
      bandDrums (b, "Tavern Stomp & Clap", "Medieval Folk Kit");
      add (b, { "Bard's Mandolin", "Hurdy-Gurdy", "Concert Harp", "Tavern Accordion", "Tuba" }); }
    { auto b = newBand ("19_pre_battle_low_strings_armies_gather", 132, 50); bandArp (b, "Pre-Battle Cellos"); b.s.section[ArpSection].octave = -1;
      bandChords (b, "The Armies Gather"); bandLine (b, BassSection, "Pre-Battle Pulse"); bandCounter (b, "Low Strings Brace", "Low Strings");
      bandDrums (b, "Low Toms Before Battle", "Medieval War Drums"); evolve (b, ArpSection, 2, true, Behavior::Strings); order (b, ArpSection, "1 1 2 1");
      add (b, { "Cello Ostinato Marcato", "Low Strings Ominous", "Concert Harp", "War Horns", "Cello & Bass Section" }); }
    { auto b = newBand ("20_pre_battle_war_council", 108, 52); bandLine (b, MelodySection, "Rally the Troops"); bandArp (b, "War Council");
      bandChords (b, "Before the Battle"); bandLine (b, BassSection, "Marching Cellos"); bandCounter (b, "Low Strings Brace", "Wyrm Cello");
      bandDrums (b, "Low Toms Before Battle", "Medieval War Drums");
      add (b, { "Cello Ostinato Marcato", "Low Strings Ominous", "Concert Harp", "Horn Section Warm", "Cello & Bass Section" }); }
    { auto b = newBand ("21_elven_forest_flute_over_pad", 80, 52); bandLine (b, MelodySection, "Elvenwood Flute"); bandArp (b, "Silverleaf Harp");
      bandChords (b, "Elven Woodland"); b.s.chordStyle = ChordStyle::Pad; bandCounter (b, "Forest Strings Answer", "Hall Strings Soft");
      add (b, { "Moon Harp", "Elysian Fields Pad", "Concert Harp", "Elven Alto Flute", "Harp Bass" }); }
    { auto b = newBand ("22_elven_silverbirch_flute_and_strings", 86, 55); bandLine (b, MelodySection, "Silverbirch Song"); bandArp (b, "Silverleaf Harp");
      bandChords (b, "Whispering Willows"); bandCounter (b, "Flute Descant Weave", "Forest Piccolo"); evolve (b, MelodySection, 2, true, Behavior::Woodwinds);
      add (b, { "Concert Harp", "Court Strings", "Concert Harp", "Sylvan Panpipes", "Harp Bass" }); }
    { auto b = newBand ("23_baroque_harpsichord_prelude", 92, 48); bandArp (b, "Harpsichord Prelude", 2); bandChords (b, "Circle of Fifths Prelude");
      b.s.section[ChordSection].velocity = 0.45f; bandLine (b, BassSection, "Walking Continuo"); b.renderBars = 16;
      add (b, { "Baroque Harpsichord", "Chamber Organ", "Concert Harp", "Baroque Recorder", "Cello & Bass Section" }); }
    { auto b = newBand ("24_baroque_court_gavotte", 100, 55); bandLine (b, MelodySection, "Court Gavotte"); bandArp (b, "Alberti Court");
      bandChords (b, "Pachelbel's Court"); bandLine (b, BassSection, "Walking Continuo"); bandCounter (b, "Continuo Answer", "Bassoon Reedy");
      add (b, { "Baroque Harpsichord", "Baroque Strings", "Concert Harp", "Baroque Recorder", "Cello & Bass Section" }); }
    { auto b = newBand ("25_shop_item_shop", 112, 48); bandLine (b, MelodySection, "Welcome, Traveler!"); bandArp (b, "Item Shop Bounce");
      bandChords (b, "Item Shop"); bandLine (b, BassSection, "Shopkeeper Stroll"); bandDrums (b, "Shop Bell Shuffle", "Medieval Folk Kit");
      add (b, { "Merchant's Music Box", "Soft Square Pad", "Concert Harp", "Faerie Ocarina", "Contrabass Pizzicato" }); }
    { auto b = newBand ("26_shop_potion_seller", 104, 50); bandLine (b, MelodySection, "Potions and Charms"); bandArp (b, "Potion Shelf");
      bandChords (b, "Potion Seller"); bandLine (b, BassSection, "Shopkeeper Stroll");
      add (b, { "Starglass Marimba", "Wisp Lantern Glass", "Concert Harp", "Clarinet", "Contrabass Pizzicato" }); }
    { auto b = newBand ("27_shop_weapon_smithy", 100, 55); bandArp (b, "Blacksmith's Rhythm"); bandChords (b, "Weapon Smithy");
      bandLine (b, BassSection, "Barrel Roll Bass"); bandDrums (b, "Anvil Forge", "Medieval Folk Kit"); b.renderBars = 8;
      add (b, { "Bard's Lute Bright", "Hurdy-Gurdy Drone", "Concert Harp", "Dwarven Horn", "Contrabass Pizzicato" }); }
    { auto b = pad ("28_synth_pad_dreamweaver", 64, 52, "Starlit Respite", "Elven Woodland", "Wisp Lantern Glass", "Dreamweaver Pad"); add (b, five (b)); }
    { auto b = pad ("29_synth_pad_moonlit_saw", 70, 57, "Slow Bloom", "Moon Elf Sanctum", "Crystal Chimes", "Moonlit Saw Pad"); add (b, five (b)); }
    { auto b = pad ("30_synth_pad_dark_matter", 60, 49, "Creeping Shadow", "Ghast Hollow", "Glass Harmonica", "Dark Matter Pad"); add (b, five (b)); }
    { auto b = pad ("31_synth_pad_sunbeam", 76, 55, "Healing Spring", "Silvan Sunrise", "Celesta", "Sunbeam Pad"); add (b, five (b)); }
    { auto b = newBand ("32_fantasy_instruments_dragonbone_flute", 66, 50); bandLine (b, MelodySection, "Moonlit Clearing");
      b.s.section[ArpSection].enabled = false; bandChords (b, "Moon Elf Sanctum"); b.s.chordStyle = ChordStyle::Pad;
      add (b, { "Moon Harp", "Elysian Fields Pad", "Concert Harp", "Dragonbone Flute", "Sub Drone Bass" }); }
    { auto b = newBand ("33_fantasy_instruments_wyrm_cello_and_moon_harp", 70, 57); bandLine (b, MelodySection, "Wight's Lament");
      bandArp (b, "Lullaby Harp"); bandChords (b, "Fallen Hero");
      add (b, { "Moon Harp", "Hall Strings Soft", "Concert Harp", "Wyrm Cello", "Low Strings" }); }
    { auto b = pad ("34_fantasy_instruments_titan_hammer_harp", 80, 48, "Golem Awakens", "Stone Golem", "Titan Hammer Harp", "Dark Matter Pad"); add (b, five (b)); }
    { auto b = newBand ("35_fantasy_instruments_panpipes_and_zither", 88, 55); bandLine (b, MelodySection, "Silverbirch Song"); bandArp (b, "Forest Canopy Light");
      bandChords (b, "Whispering Willows");
      add (b, { "Elven Zither", "Glass Choir Pad", "Concert Harp", "Sylvan Panpipes", "Harp Bass" }); }
    auto fx = [&] (const char* file, double bpm, int root, Rate rate, const char* steps, int bars, const char* sound, const char* padProg = nullptr, const char* padSnd = nullptr)
    {
        auto b = newBand (file, bpm, root);
        ArpPreset pr { "FX", "FX", rate, steps };
        b.s.section[ArpSection].rate = rate; b.s.section[ArpSection].bars = bars;
        b.pats[ArpSection] = makeArpPattern (pr, b.s.timeSig, bars);
        b.sounds[ArpSection] = sound;
        if (padProg != nullptr) { bandChords (b, padProg); b.s.chordStyle = ChordStyle::Pad; b.sounds[ChordSection] = padSnd; b.s.section[ChordSection].velocity = 0.5f; }
        else b.s.section[ChordSection].enabled = false;
        b.renderBars = std::max (4, bars * 2);
        add (b, five (b));
    };
    fx ("36_fx_magical_aura", 60, 52, Rate::Quarter, "0+2+4 - - - - - - - - - - - - - - -", 4, "FX Magical Aura");
    fx ("37_fx_mysterious_light", 70, 49, Rate::Eighth, "7 . 4 . 9 . 5 . 8 . 4 . 6 . 2 .", 2, "FX Mysterious Light", "Moon Elf Sanctum", "Fountain Mist Pad");
    fx ("38_fx_sirens_singing", 64, 57, Rate::Quarter, "4 - - - 5 - 4 - 2 - - - . . . .", 4, "FX Sirens Singing", "Moon Elf Sanctum", "Sirens Choir");
    fx ("39_fx_bubbling_creek", 96, 55, Rate::Sixteenth, "4 . 6 9 . 5 . 8 . . 3 7 . 5 9 .", 1, "Bubbling Creek", "Healing Fountain", "Underground Waterfall");
    fx ("40_fx_fountain_sparkle", 90, 55, Rate::Sixteenth, "7 . . 9 . . 11 . . . 8 . 10 . . .", 1, "FX Fountain Sparkle", "Healing Fountain", "Fountain Mist Pad");
    fx ("41_fx_echoing_cavern_wind", 56, 41, Rate::Quarter, "0 - - - - - - - 1 - - - - - - -", 4, "Echoing Cavern Wind");
    fx ("42_fx_golem_footsteps", 70, 31, Rate::Quarter, "0 . 0 . 0 . 0 .", 2, "FX Golem Footsteps");
    fx ("43_fx_werewolf_howl", 72, 50, Rate::Quarter, "0 - - - . . . . 2 - - - . . . .", 2, "FX Werewolf Howl");
    fx ("44_fx_cyclops_roar", 80, 43, Rate::Quarter, "0 - - . . . . .", 2, "FX Cyclops Roar");
    fx ("45_fx_ghoul_moan", 70, 49, Rate::Quarter, "0 - - - . . 1 - - . . . . . . .", 2, "FX Ghoul Moan");
    fx ("46_fx_wight_whisper", 80, 47, Rate::Eighth, "0 - - . 2 - - . . . 1 - - - . .", 2, "FX Wight Whisper");
    // ---- v9 pattern features
    { auto b = newBand ("47_pattern_order_1_2_1_3", 112, 55); bandLine (b, MelodySection, "Welcome, Traveler!"); bandChords (b, "Item Shop");
      b.s.section[ArpSection].enabled = false; bandLine (b, BassSection, "Shopkeeper Stroll");
      b.pats[MelodySection] = makeLinePattern (findLine (melodyPresets(), "Welcome, Traveler!"), b.s.timeSig, 2, kMelodyRowOffset, kMelodyRows);
      b.s.section[MelodySection].bars = 2; evolve (b, MelodySection, 3, false); order (b, MelodySection, "1 2 1 3"); b.renderBars = 16;
      add (b, { "Concert Harp", "Soft Square Pad", "Concert Harp", "Faerie Ocarina", "Contrabass Pizzicato" }); }
    { auto b = newBand ("48_var_on_pattern_1_only_order_1_2_1_2", 104, 52); bandLine (b, MelodySection, "Silverbirch Song"); bandChords (b, "Whispering Willows");
      bandArp (b, "Silverleaf Harp");
      b.pats[MelodySection] = makeLinePattern (findLine (melodyPresets(), "Silverbirch Song"), b.s.timeSig, 2, kMelodyRowOffset, kMelodyRows);
      b.s.section[MelodySection].bars = 2; b.s.section[MelodySection].patterns = 2; b.s.section[MelodySection].varLoop = true;   // Var on pattern 1 only
      order (b, MelodySection, "1 2 1 2"); b.renderBars = 16;
      add (b, { "Concert Harp", "Court Strings", "Concert Harp", "Elven Alto Flute", "Harp Bass" }); }
    { auto b = newBand ("49_hand_made_pattern_2_order_1_1_2_1", 120, 50); bandArp (b, "Item Shop Bounce"); bandChords (b, "Ale and Song");
      bandLine (b, BassSection, "Oompah Tavern");
      b.user.owned[ArpSection][0] = true; b.user.patterns[ArpSection][0] = makeArpPattern (arpPresets()[(size_t) findArp ("Ale House Reel")], b.s.timeSig, 1);
      b.s.section[ArpSection].patterns = 2; order (b, ArpSection, "1 1 2 1"); b.renderBars = 8;
      add (b, { "Bard's Lute Bright", "Tavern Accordion", "Concert Harp", "Tavern Fiddle", "Contrabass Pizzicato" }); }

    // ---- v10: the scenes above now play SoundFont instruments with FX on every track. The synth-only
    // FX sounds (36..46) are left out; the rest are renumbered and joined by FX / SoundFont showcases.
    {
        std::vector<Band> kept;
        for (auto& b : bands)
        {
            const int num = std::atoi (b.file.substr (0, 2).c_str());
            if (num >= 36 && num <= 46) continue;
            kept.push_back (b);
        }
        bands.clear();
        auto push = [&] (Band b)
        {
            char nm[16]; std::snprintf (nm, sizeof (nm), "%02d_", (int) bands.size() + 1);
            const auto us = b.file.find ('_');
            b.file = nm + (us != std::string::npos && std::isdigit ((unsigned char) b.file[0]) ? b.file.substr (us + 1) : b.file);
            if (b.renderBars == 0) b.renderBars = std::min (24, std::max (8, cycleBars (b)));
            bands.push_back (b);
        };
        auto find = [&] (const char* prefix) { for (auto& b : kept) if (b.file.rfind (prefix, 0) == 0) return b; std::printf ("no band %s\n", prefix); ++failures; return kept[0]; };
        // showcases first: one effect or one SoundFont feature at a time
        { auto b = pad ("sf_concert_harp_soft_harp_and_bells_fx_over_unison_pad", 72, 55, "Fountain Ripples", "Healing Fountain", "Concert Harp", "Fountain Mist Pad");
          b.fx[ChordSection] = "Huge Unison Pad"; push (b); }
        { auto b = pad ("fx_unison_4_voices_wide_synth_pad", 64, 52, "Starlit Respite", "Elven Woodland", "Concert Harp", "Moonlit Saw Pad");
          b.fx[ChordSection] = "Huge Unison Pad"; b.fx[ArpSection] = "Dreamy Delay"; push (b); }
        { auto b = pad ("fx_dreamy_delay_harp", 70, 57, "Slow Bloom", "Moon Elf Sanctum", "Concert Harp", "Glass Choir Pad");
          b.fx[ArpSection] = "Dreamy Delay"; push (b); }
        { auto b = pad ("fx_elven_shimmer_chorus_lute", 80, 52, "Silverleaf Harp", "Elven Woodland", "Elven Lute", "Elysian Fields Pad");
          b.fx[ArpSection] = "Elven Shimmer"; push (b); }
        { auto b = find ("22_elven"); b.file = "sf_elven_flute_strings_harp_elven_shimmer"; b.fx[MelodySection] = "Elven Shimmer";
          b.sounds[MelodySection] = "Elven Flute"; b.sounds[CounterSection] = "Forest Piccolo"; push (b); }
        { auto b = pad ("fx_cathedral_reverb_choir", 60, 50, "Slow Bloom", "Fallen Hero", "Celesta", "Cathedral Choir");
          b.fx[ChordSection] = "Cathedral"; push (b); }
        { auto b = pad ("fx_dungeon_echo_harp", 66, 45, "Creeping Shadow", "Ghast Hollow", "Concert Harp", "Dungeon Depths");
          b.fx[ArpSection] = "Dungeon Echo"; push (b); }
        { auto b = pad ("fx_ghostly_unison_choir", 60, 49, "Ghast Lullaby", "Ghast Hollow", "Music Box", "Ethereal Choir");
          b.fx[ChordSection] = "Ghostly"; b.fx[ArpSection] = "Lo-Fi Music Box"; push (b); }
        { auto b = pad ("sf_celesta_and_glockenspiel_soft_bells", 84, 55, "Healing Spring", "Silvan Sunrise", "Celesta", "Hall Strings Soft");
          bandLine (b, MelodySection, "Silverbirch Song"); b.sounds[MelodySection] = "Glockenspiel"; b.s.section[MelodySection].velocity = 0.7f; push (b); }
        { auto b = pad ("builtin_synth_harp_and_celesta_tamed_v10", 84, 55, "Healing Spring", "Silvan Sunrise", "Concert Harp", "Hall Strings Soft");
          bandLine (b, MelodySection, "Silverbirch Song"); b.sounds[MelodySection] = "Celesta";
          b.sf = { -1, -1, -1, -1, -1, -1, -1 }; b.fx[ArpSection] = "Concert Hall"; b.fx[MelodySection] = "Concert Hall"; push (b); }
        { auto b = find ("19_pre_battle"); b.file = "builtin_medieval_war_drums_and_timpani_synth_kit"; b.sf[DrumsSection] = -1; b.fx[DrumsSection] = "Battle Drums"; push (b); }
        // then every v9 scene, now with SoundFont instruments and FX
        for (auto& b : kept) push (b);
    }

    auto renderBand = [&] (const Band& b, bool recordOnly, const std::string& file, const MixerSettings* m)
    {
        double quarters = (b.renderBars > 0 ? b.renderBars : b.bars * 2) * b.s.timeSig.quartersPerBar();
        std::array<SynthParams, NumSections> sp;
        for (int i = 0; i < NumSections; ++i) sp[(size_t) i] = i == DrumsSection ? SynthParams {} : synth (b.sounds[(size_t) i]);
        std::vector<float> l, r;
        TrackSetup ts = trackSetupOf (b);
        renderAudioMulti (b.s, b.pats, sp, recordOnly ? std::vector<int>{} : b.held, quarters, 44100, 4.0, l, r, recordOnly, m, b.kit, &b.user, &ts);
        float peak = 0; for (auto x : l) peak = std::max (peak, std::abs (x));
        normalize (l, r);
        save (dir + "/" + file + ".wav", writeWav (l, r, 44100));
        return peak;
    };

    for (auto& b : bands)
    {
        float peak = renderBand (b, false, b.file, &mix);
        double quarters = (b.renderBars > 0 ? b.renderBars : b.bars * 2) * b.s.timeSig.quartersPerBar();
        auto notes = renderNotes (b.s, b.pats, b.held, quarters, false, &b.user);
        // One format-1 MIDI file per demo, one track per section (like "Song MIDI" in the plugin).
        std::vector<MidiTrack> tracks;
        for (int s : { MelodySection, ArpSection, ChordSection, BassSection, CounterSection, DrumsSection })
        {
            MidiTrack t; t.name = std::string (sectionName (s)) + " - " + instrumentOf (b, s);
            if (s == DrumsSection) for (auto& n : notes) if (n.source == s) n.channel = 10;
            for (auto& n : notes) if (n.source == s) t.notes.push_back (n);
            if (! t.notes.empty()) tracks.push_back (t);
        }
        save (dir + "/" + b.file + ".mid", writeMidiTracks (tracks, b.s.bpm, b.s.timeSig, b.file));
        std::string inst;
        for (int s : { MelodySection, ArpSection, ChordSection, BassSection, CounterSection, DrumsSection })
            if (b.s.section[(size_t) s].enabled && (s != ArpSection || ! b.pats[ArpSection].empty())) inst += (inst.empty() ? "" : ", ") + instrumentOf (b, s);
        std::printf ("  %-56s %5zu notes, peak %.2f  [%s]\n", b.file.c_str(), notes.size(), peak, inst.c_str());
        if (peak < 0.01f) { std::printf ("    SILENT demo\n"); ++failures; }
    }

    // Record playback with every note on its own section's instrument (v5): record the
    // Paladin band, then play the take back from the Record section alone.
    {
        Band b = bands[0];
        for (auto& x : bands) if (x.file.find ("_tavern_brewers_reel") != std::string::npos) b = x;
        double quarters = b.bars * b.s.timeSig.quartersPerBar();
        auto notes = renderNotes (b.s, b.pats, b.held, quarters);
        b.pats[RecordSection] = notesToRecordPattern (notes, rateToQuarters (Rate::Sixteenth));
        b.s.section[RecordSection].rate = Rate::Sixteenth;
        b.s.section[RecordSection].bars = b.bars;
        b.s.section[RecordSection].enabled = true;
        char nm[16]; std::snprintf (nm, sizeof (nm), "%02d_", (int) bands.size() + 1);
        b.file = std::string (nm) + "record_playback_each_section_its_own_instrument";
        b.renderBars = b.bars * 2;
        float peak = renderBand (b, true, b.file, &mix);
        std::printf ("  %-36s %5zu recorded notes, peak %.2f\n", b.file.c_str(), notes.size(), peak);
        if (peak < 0.01f) ++failures;
    }

    std::printf ("\n%s (%d failures)\n", failures ? "CHECKS FAILED" : "All checks passed", failures);
    return failures ? 1 : 0;
}
