#include "Engine.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace cp
{
static constexpr int kPassThrough = 9;

std::vector<std::string> noteLengthNames()
{
    return { "As Drawn", "1/32", "1/16", "1/8", "1/4", "1/2", "1 Bar", "Random" };
}
std::vector<std::string> thruNames() { return { "Off", "Arp", "Melody", "Bass", "Counter", "Chord", "All" }; }
std::vector<std::string> thruSourceNames() { return { "Chord", "Melody", "Arp", "Bass", "Counter", "All" }; }
int thruSourceSection (int c)
{
    static const int m[] = { ChordSection, MelodySection, ArpSection, BassSection, CounterSection, kThruAll };
    return m[std::clamp (c, 0, 5)];
}
std::vector<std::string> followTargetNames() { return { "All", "Melody", "Arp", "Chord", "Bass", "Counter", "Drums" }; }
int followTargetSection (int c)
{
    static const int m[] = { kFollowAll, MelodySection, ArpSection, ChordSection, BassSection, CounterSection, DrumsSection };
    return m[std::clamp (c, 0, 6)];
}
std::vector<std::string> chordStyleNames() { return { "Chords", "Pad", "Root", "Third", "Fifth", "Top Note", "Power" }; }
std::vector<std::string> counterModeNames() { return { "Scale", "Chord Snap", "Chord Tones", "Against Melody" }; }
std::vector<std::string> followModeNames() { return { "Rhythm", "Harmony", "Rhythm + Harmony" }; }
std::vector<std::string> behaviorNames() { return { "Off", "Strings", "Brass", "Woodwinds", "Drums / Perc", "Bass" }; }

const std::vector<RhythmType>& rhythmTypes()
{
    static const std::vector<RhythmType> r = {
        { "Straight 8ths",           0.5,  { { 0, true } } },
        { "Straight 16ths",          0.25, { { 0, true } } },
        { "Pulsing Quarters",        1.0,  { { 0, true } } },
        { "Gallop",                  1.0,  { { 0, true }, { 0.5, false }, { 0.75, false } } },
        { "Reverse Gallop",          1.0,  { { 0, true }, { 0.25, false }, { 0.5, false } } },
        { "Dotted 8th + 16th",       1.0,  { { 0, true }, { 0.75, false } } },
        { "Triplets",                1.0,  { { 0, true }, { 1.0 / 3, false }, { 2.0 / 3, false } } },
        { "Shuffle",                 1.0,  { { 0, true }, { 2.0 / 3, false } } },
        { "Tresillo 3+3+2",          2.0,  { { 0, true }, { 0.75, true }, { 1.5, true } } },
        { "Cinematic Ostinato",      4.0,  { { 0, true }, { 0.25, false }, { 0.5, false }, { 0.75, true }, { 1.0, false }, { 1.25, false },
                                             { 1.5, true }, { 1.75, false }, { 2.0, true }, { 2.25, false }, { 2.5, false }, { 2.75, true },
                                             { 3.0, false }, { 3.25, false }, { 3.5, true }, { 3.75, false } } },
        { "Syncopated",              2.0,  { { 0, true }, { 0.5, false }, { 1.25, true }, { 1.75, false } } },
        { "Offbeats",                1.0,  { { 0.5, true } } },
        { "March",                   2.0,  { { 0, true }, { 1.0, true }, { 1.5, false }, { 1.75, false } } },
        { "Waltz Oom-Pah-Pah",       3.0,  { { 0, true }, { 1.0, false }, { 2.0, false } } },
        { "Jig 6/8",                 1.5,  { { 0, true }, { 0.5, false }, { 1.0, false } } },
        { "Heartbeat",               2.0,  { { 0, true }, { 0.375, false } } },
        { "Battle Charge",           1.0,  { { 0, true }, { 0.25, false }, { 0.5, false }, { 0.75, false } } },
        { "Half-Note Swells",        2.0,  { { 0, true } } },
        { "Sparkle 32nds",           0.125,{ { 0, true } } },
        { "Habanera",                2.0,  { { 0, true }, { 0.75, false }, { 1.0, true }, { 1.5, false } } },
    };
    return r;
}

std::vector<std::string> rhythmTypeNames()
{
    std::vector<std::string> v;
    for (auto& r : rhythmTypes()) v.push_back (r.name);
    return v;
}

std::vector<std::string> harmonyTypeNames()
{
    return { "3rd Above", "3rd Below", "6th Below", "Triad (3rd + 5th)", "Octave Up", "Octave Down", "5th Above (Power)",
             "Chord Tone Above", "Choir (3rd Up + 6th Down)", "10th Below" };
}

int drumRowNote (int row)
{
    static const int notes[kDrumRows] = { 36, 37, 38, 39, 41, 45, 48, 42, 46, 54, 49, 51 };
    return notes[std::clamp (row, 0, kDrumRows - 1)];
}

const std::vector<std::string>& drumRowNames()
{
    static const std::vector<std::string> n = { "Kick", "Stick", "Snare", "Clap", "Lo Tom", "Mid Tom", "Hi Tom",
                                                "Cl Hat", "Op Hat", "Tamb", "Crash", "Ride" };
    return n;
}

int sectionRows (int s)
{
    switch (s)
    {
        case ChordSection:  return kChordRows;
        case MelodySection: return kMelodyRows;
        case BassSection:   return kBassRows;
        case CounterSection: return kCounterRows;
        case DrumsSection:  return kDrumRows;
        case RecordSection: return 128;
        default:            return kArpRows;
    }
}

static int degreeIndexOf (int snapped, int key, int scale, int& keyTonic)
{
    keyTonic = snapped - (((snapped - key) % 12) + 12) % 12;
    int n = (int) scales()[(size_t) std::clamp (scale, 0, (int) scales().size() - 1)].intervals.size();
    for (int d = 0; d < n; ++d)
        if (degreeToNote (keyTonic, scale, d) == snapped) return d;
    return 0;
}

int shiftDiatonic (int note, int degrees, int key, int scale)
{
    if (degrees == 0) return note;
    int snapped = snapToScale (note, key, scale), kt;
    int d = degreeIndexOf (snapped, key, scale, kt);
    return degreeToNote (kt, scale, d + degrees);
}

// Small stable hash so rests / accents / random lengths stay on the same notes every loop.
static uint32_t mix32 (uint32_t x)
{
    x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16;
    return x;
}
static float stableRand (int seed, int section, const SeqNote& n, int salt)
{
    uint32_t h = mix32 ((uint32_t) seed * 2654435761U ^ (uint32_t) (section * 7919 + salt * 104729));
    h = mix32 (h ^ (uint32_t) std::lround (n.start * 64.0) * 40503U);
    h = mix32 (h ^ (uint32_t) (n.row + 1000) * 9973U);
    return (float) (h & 0xFFFFFF) / (float) 0x1000000;
}

/** Same idea for an empty step (density fills). */
static float stepRand (int seed, int section, int step, int salt)
{
    uint32_t h = mix32 ((uint32_t) seed * 2246822519U ^ (uint32_t) (section * 6007 + salt * 92821));
    h = mix32 (h ^ (uint32_t) (step + 17) * 2654435761U);
    return (float) (h & 0xFFFFFF) / (float) 0x1000000;
}

static int recSlot (int source) { return source >= 0 && source < NumSections ? source + 1 : 0; }

// ---- knob decisions shared by playback (fireStep) and the grid preview ----
static double effectiveLengthQ (const SectionSettings& ss, int s, const SeqNote& n, int total, double sq, double qpb)
{
    static const double fixedQ[] = { 0, 0.125, 0.25, 0.5, 1.0, 2.0, -1 };
    int nl = (int) ss.noteLength;
    double gate = ss.gate;
    if (nl == (int) NoteLength::Random)
    {
        static const double choices[] = { 0.25, 0.5, 1.0, 2.0 };
        return std::max (0.02, choices[(int) (stableRand (ss.seed, s, n, 3) * 3.999f)] * gate);
    }
    if (nl > 0 && nl < (int) NoteLength::Random)
        return std::max (0.02, (nl == (int) NoteLength::Bar ? qpb : fixedQ[nl]) * gate);
    return std::max (0.02, std::min (n.length, total - n.start) * sq * gate);
}

static bool isAccent (const SectionSettings& ss, int s, const SeqNote& n)
{
    return ss.accents > 0 && stableRand (ss.seed, s, n, 2) < ss.accents;
}

static float effectiveVelocity (const SectionSettings& ss, int s, const SeqNote& n)
{
    float v = n.velocity * ss.velocity;
    if (isAccent (ss, s, n)) v = std::min (1.0f, v * 1.25f + 0.18f);
    return std::clamp (v, 0.0f, 1.0f);
}

static bool isRest (const SectionSettings& ss, int s, const SeqNote& n)
{
    return ss.rests > 0 && stableRand (ss.seed, s, n, 1) < ss.rests;
}

/** Density below 100%: a fixed set of notes (chosen by the seed) drops out, more as it goes down. */
static bool isDropped (const SectionSettings& ss, int s, const SeqNote& n)
{
    return ss.density < 1.0f && stableRand (ss.seed, s, n, 4) >= ss.density;
}

/** Density above 100%: an empty step gets a fill note near the previous note. */
static bool fillFor (const SectionSettings& ss, int s, const Pattern& pat, int idx, int total, SeqNote& out)
{
    if (ss.density <= 1.0f || s == RecordSection || pat.empty()) return false;
    const SeqNote* prev = nullptr;
    for (auto& n : pat.notes)
    {
        if (n.start >= total) continue;
        if (n.start >= idx - 1e-9 && n.start < idx + 1 - 1e-9) return false;   // step is not empty
        if (n.start < idx - 1e-9) prev = &n;
    }
    if (prev == nullptr)
        for (auto& n : pat.notes) if (n.start < total) prev = &n;   // wrap to the last note
    if (prev == nullptr || stepRand (ss.seed, s, idx, 5) >= ss.density - 1.0f) return false;
    out = *prev;
    out.start = idx;
    out.length = 1;
    out.velocity = prev->velocity * 0.75f;
    if (s != ChordSection)
    {
        int maxRow = sectionRows (s) - 1;
        int step = (int) (stepRand (ss.seed, s, idx, 6) * 5.0f) - 2;   // -2..+2 rows from the previous note
        out.row = std::clamp (prev->row + step, 0, maxRow);
    }
    return true;
}

bool Engine::audible (const EngineSettings& st, int section)
{
    if (section < 0 || section >= NumSections) return true;
    if (st.section[(size_t) section].mute) return false;
    bool anySolo = false;
    for (auto& ss : st.section) anySolo = anySolo || ss.solo;
    return ! anySolo || st.section[(size_t) section].solo;
}

std::vector<PreviewNote> Engine::previewSection (const EngineSettings& st, const Pattern& pat, int s)
{
    std::vector<PreviewNote> res;
    const auto& ss = st.section[(size_t) s];
    const int total = stepsPerBar (st.timeSig, ss.rate) * std::clamp (ss.bars, 1, kMaxBars);
    const double sq = rateToQuarters (ss.rate);
    const double qpb = st.timeSig.quartersPerBar();
    for (auto& n : pat.notes)
    {
        if (n.start >= total) continue;
        PreviewNote p;
        p.start = n.start; p.row = n.row;
        p.length = effectiveLengthQ (ss, s, n, total, sq, qpb) / sq;
        p.accent = isAccent (ss, s, n);
        p.velocity = effectiveVelocity (ss, s, n);
        p.state = isRest (ss, s, n) ? PreviewNote::Rest : isDropped (ss, s, n) ? PreviewNote::Dropped : PreviewNote::Plays;
        res.push_back (p);
    }
    if (ss.density > 1.0f && s != RecordSection)
    {
        // a chord step holds several rows: fill every row of the previous chord
        for (int idx = 0; idx < total; ++idx)
        {
            SeqNote f;
            if (! fillFor (ss, s, pat, idx, total, f)) continue;
            auto add = [&] (const SeqNote& x)
            {
                PreviewNote p;
                p.start = idx; p.row = x.row; p.length = std::max (0.02, sq * ss.gate) / sq;
                p.velocity = std::clamp (x.velocity * ss.velocity, 0.0f, 1.0f);
                p.state = PreviewNote::Fill;
                res.push_back (p);
            };
            if (s == ChordSection)
            {
                double prevStart = -1;
                for (auto& n : pat.notes) if (n.start < total && n.start < idx) prevStart = n.start;
                if (prevStart < 0) for (auto& n : pat.notes) if (n.start < total) prevStart = n.start;
                for (auto& n : pat.notes) if (n.start == prevStart) { SeqNote x = n; x.velocity *= 0.75f; add (x); }
            }
            else add (f);
        }
    }
    return res;
}

Engine::Engine()
{
    for (auto& p : playStep) p.store (-1);
    for (auto& p : playingVariant) p.store (-1);
    for (auto& p : playingPart) p.store (-1);
    for (auto& p : labelPool) p.store (0);
    voices.reserve (512);
    pendingCC.reserve (256);
    lastCCOn.fill (-1e9); lastOff.fill (-1e9);
    inputMap.fill (-1);
    for (auto& a : recOnClock) a.fill (-1);
    wasAudible.fill (true);
}

void Engine::prepare (double sr) { sampleRate = sr > 0 ? sr : 44100.0; reset(); }

void Engine::reset()
{
    voices.clear();
    pendingCC.clear();
    held.clear(); latched.clear(); chordPool.clear();
    inputMap.fill (-1);
    active = false;
    pos.fill (0); nextK.fill (0); running.fill (false); lastStepQ.fill (0);
    for (auto& p : playStep) p.store (-1);
    recState = RecState::Idle; recStateAtomic.store (0);
}

int Engine::totalSteps (int s) const
{
    auto& ss = settings.section[(size_t) s];
    return stepsPerBar (settings.timeSig, ss.rate) * std::clamp (ss.bars, 1, kMaxBars);
}

double Engine::stepTime (int s, long long k) const
{
    return k * stepQuarters (s);
}

long long Engine::firstStepAtOrAfter (int s, double p) const
{
    long long k = (long long) std::floor (p / stepQuarters (s)) - 1;
    if (k < 0) k = 0;
    while (stepTime (s, k) < p - 1e-9) ++k;
    return k;
}

void Engine::resetSection (int s, double p)
{
    pos[(size_t) s] = p;
    nextK[(size_t) s] = firstStepAtOrAfter (s, p);
}

std::vector<int> Engine::defaultTriad (const EngineSettings& s)
{
    int tonic = 60 + s.key - (s.key > 6 ? 12 : 0);
    return { degreeToNote (tonic, s.scale, 0), degreeToNote (tonic, s.scale, 2), degreeToNote (tonic, s.scale, 4) };
}

std::vector<int> Engine::effectiveHeld() const
{
    if (! held.empty()) return held;
    if (settings.latch && ! latched.empty()) return latched;
    if (settings.play) return defaultTriad (settings);
    return {};
}

void Engine::chordTonic (int lowest, const EngineSettings& s, int& tonic, int& degreeOffset)
{
    degreeOffset = 0;
    tonic = lowest;
    if (s.scaleLock)
    {
        // stay inside the key: the held note selects the starting degree
        int snapped = snapToScale (lowest, s.key, s.scale);
        int keyTonic = snapped - (((snapped - s.key) % 12) + 12) % 12;
        int n = (int) scales()[(size_t) std::clamp (s.scale, 0, (int) scales().size() - 1)].intervals.size();
        for (int d = 0; d < n; ++d)
            if (degreeToNote (keyTonic, s.scale, d) == snapped) { degreeOffset = d; break; }
        tonic = keyTonic;
    }
}

std::vector<int> Engine::chordNotesForRow (int row, int inversion) const
{
    auto h = effectiveHeld();
    int lowest = h.empty() ? defaultTriad (settings)[0] : h.front();
    int tonic, off;
    chordTonic (lowest, settings, tonic, off);
    auto notes = buildChord (tonic, settings.scale, row + off, settings.chordType,
                             inversion >= 0 ? inversion : settings.inversion, settings.voicing);
    return notes;
}

int Engine::arpRowToNote (const std::vector<int>& pool, int row, ArpMode mode, int key, int scale)
{
    if (pool.empty()) return -1;
    if (mode == ArpMode::ScaleSteps)
    {
        int base = snapToScale (pool.front(), key, scale);
        int keyTonic = base - (((base - key) % 12) + 12) % 12;
        int n = (int) scales()[(size_t) std::clamp (scale, 0, (int) scales().size() - 1)].intervals.size();
        int d0 = 0;
        for (int d = 0; d < n; ++d)
            if (degreeToNote (keyTonic, scale, d) == base) { d0 = d; break; }
        return degreeToNote (keyTonic, scale, d0 + row);
    }
    int n = (int) pool.size();
    return pool[(size_t) (row % n)] + 12 * (row / n);
}

int Engine::melodyRowToNote (int row, const EngineSettings& s, int tonic, int degreeOffset,
                             const std::vector<int>& chordPcs, bool strongBeat)
{
    int t = tonic;
    while (t < 60) t += 12;
    while (t > 71) t -= 12;
    int deg = row - kMelodyRowOffset;
    const int scaleSize = (int) scales()[(size_t) std::clamp (s.scale, 0, (int) scales().size() - 1)].intervals.size();
    if (s.melodyMode == MelodyMode::Pentatonic && scaleSize == 7)
    {
        static const int pent[5] = { 0, 1, 2, 4, 5 };
        int oct = (int) std::floor (deg / 5.0);
        deg = pent[((deg % 5) + 5) % 5] + 7 * oct;
    }
    int note = degreeToNote (t, s.scale, deg + degreeOffset);
    const bool snap = ! chordPcs.empty()
                      && (s.melodyMode == MelodyMode::ChordTones || (s.melodyMode == MelodyMode::ChordSnap && strongBeat));
    if (snap)
    {
        int best = note, bestDist = 99;
        for (int d = 0; d <= 6 && bestDist > 0; ++d)
            for (int cand : { note - d, note + d })
                if (std::find (chordPcs.begin(), chordPcs.end(), ((cand % 12) + 12) % 12) != chordPcs.end() && d < bestDist)
                { best = cand; bestDist = d; }
        note = best;
    }
    return note;
}

int Engine::bassRowToNote (int row, const EngineSettings& s, int tonic, int rootDegree)
{
    int t = tonic;
    while (t < 36) t += 12;
    while (t > 47) t -= 12;
    int root = degreeToNote (t, s.scale, rootDegree);
    while (root > 50) root -= 12;   // keep the root in the low register
    int deg = row - kBassRowOffset;
    // scale steps measured from the root's own degree
    return degreeToNote (t, s.scale, rootDegree + deg) - (degreeToNote (t, s.scale, rootDegree) - root);
}

int Engine::counterRowToNote (int row, const EngineSettings& s, int tonic, int degreeOffset,
                              const std::vector<int>& chordPcs, bool strongBeat, int melodyNote)
{
    EngineSettings st = s;
    st.melodyMode = s.counterMode == CounterMode::Scale ? MelodyMode::Scale
                  : s.counterMode == CounterMode::ChordTones ? MelodyMode::ChordTones : MelodyMode::ChordSnap;
    int note = melodyRowToNote (row, st, tonic, degreeOffset, chordPcs, strongBeat) - 12;   // under the melody
    if (s.counterMode != CounterMode::AgainstMelody || melodyNote < 0) return note;
    const int keyPc = ((tonic % 12) + 12) % 12;
    auto clash = [&] (int n)
    {
        int iv = (((melodyNote - n) % 12) + 12) % 12;
        return iv == 0 || iv == 1 || iv == 2 || iv == 6 || iv == 10 || iv == 11;
    };
    if (clash (note))
    {
        // the nearest scale note a 3rd or 6th from the melody
        for (int d = 1; d <= 4; ++d)
        {
            bool done = false;
            for (int c : { note - d, note + d })
                if (snapToScale (c, keyPc, s.scale) == c && ! clash (c)) { note = c; done = true; break; }
            if (done) break;
        }
    }
    if (note > melodyNote) note -= 12;   // the counter line stays under the tune
    return note;
}

std::vector<int> Engine::styleChord (const std::vector<int>& voiced, const std::vector<int>& closed, ChordStyle style)
{
    if (voiced.empty() || closed.empty()) return voiced;
    // single notes sit in the register of the voiced chord
    const int ref = voiced.front();
    auto near = [&] (int n) { while (n < ref - 6) n += 12; while (n > ref + 6) n -= 12; return n; };
    switch (style)
    {
        case ChordStyle::Root:    return { near (closed[0]) };
        case ChordStyle::Third:   return { near (closed[std::min<size_t> (1, closed.size() - 1)]) };
        case ChordStyle::Fifth:   return { near (closed[std::min<size_t> (2, closed.size() - 1)]) };
        case ChordStyle::TopNote: return { *std::max_element (voiced.begin(), voiced.end()) };
        case ChordStyle::Power:
        {
            int r = near (closed[0]), f = closed[std::min<size_t> (2, closed.size() - 1)];
            while (f <= r) f += 12;
            while (f > r + 12) f -= 12;
            return { r, f, r + 12 };
        }
        default: return voiced;
    }
}

int Engine::channelFor (int source) const
{
    if (source >= 0 && source < NumSections)
    {
        int c = settings.section[(size_t) source].channel;
        if (c >= 1 && c <= 16) return c;
    }
    return std::clamp (settings.outChannel, 1, 16);
}

int Engine::currentChordDegree() const
{
    auto h = effectiveHeld();
    int tonic, off;
    chordTonic (h.empty() ? defaultTriad (settings)[0] : h.front(), settings, tonic, off);
    // no chord sequencer running: the bass follows the held chord's root
    if (lastChordRows.empty() || ! settings.section[ChordSection].enabled) return off;
    int r = lastChordRows.front().first;
    for (auto& [row, inv] : lastChordRows) r = std::min (r, row);
    return r + off;
}

std::vector<int> Engine::currentChordPcs() const
{
    std::vector<int> pcs;
    std::vector<int> src = (settings.section[ChordSection].enabled && ! chordPool.empty()) ? chordPool : effectiveHeld();
    for (int n : src)
    {
        int pc = ((n % 12) + 12) % 12;
        if (std::find (pcs.begin(), pcs.end(), pc) == pcs.end()) pcs.push_back (pc);
    }
    return pcs;
}

bool Engine::sectionRunning (int s) const
{
    if (s == RecordSection) return settings.recordPlayback && ! patterns[RecordSection].empty();
    return active && settings.section[(size_t) s].enabled;
}

void Engine::primeChordPool()
{
    // Use the chord at or before the current position, so Follow has notes from the first step.
    auto& p = patterns[ChordSection];
    chordPool.clear();
    lastChordRows.clear();
    if (p.empty()) return;
    int total = totalSteps (ChordSection);
    long long k = nextK[ChordSection];
    int idx = (int) (((k % total) + total) % total);
    const SeqNote* best = nullptr;
    for (auto& n : p.notes)
        if (n.start <= idx + 1e-9 && n.start < total) best = &n;
    if (! best)
        for (auto& n : p.notes) if (n.start < total) best = &n; // wrap to last chord
    lastChordRows.clear();
    if (best)
        for (auto& n : p.notes)
            if (n.start == best->start) lastChordRows.push_back ({ n.row, n.inversion });
    rebuildChordPool();
}

// ---------------------------------------------------------------------------
void Engine::schedule (int note, int vel, double on, double off, int source, int route)
{
    // the global Octave moves everything but the drums (and played-through input)
    const int owner = route >= 0 ? route : source;
    if (settings.globalOctave != 0 && owner != DrumsSection && source != kPassThrough) note += 12 * settings.globalOctave;
    if (note < 0 || note > 127) return;
    Voice v;
    v.note = note; v.vel = std::clamp (vel, 1, 127);
    v.onClock = on; v.offClock = std::max (off, on + 0.01);
    v.source = source; v.route = route >= 0 ? route : source; v.alive = true;
    voices.push_back (v);
}

void Engine::emitOn (Voice& v, int offset, std::vector<MidiEvent>& out)
{
    // retrigger: one sounding instance per pitch
    const int ch = channelFor (v.route);
    for (auto& o : voices)
        if (&o != &v && o.alive && o.started && o.note == v.note && o.channel == ch)
            emitOff (o, offset, out);
    v.channel = ch;
    auto e = MidiEvent::noteOn (ch, v.note, v.vel, offset);
    e.source = (int8_t) (v.route < NumSections ? v.route : -1);
    out.push_back (e);
    v.started = true;
    if (v.source != RecordSection) recordNoteOn (v.note, v.vel, clock, v.route < NumSections ? v.route : -1);
}

void Engine::emitOff (Voice& v, int offset, std::vector<MidiEvent>& out)
{
    if (v.alive && v.started)
    {
        auto e = MidiEvent::noteOff (v.channel, v.note, offset);
        e.source = (int8_t) (v.route < NumSections ? v.route : -1);
        out.push_back (e);
        if (v.source != RecordSection) recordNoteOff (v.note, clock, v.route < NumSections ? v.route : -1);
    }
    v.alive = false;
}

void Engine::killSource (int source, int offset, std::vector<MidiEvent>& out)
{
    for (auto& v : voices)
        if (v.alive && v.source == source) emitOff (v, offset, out);
}

void Engine::killAll (int offset, std::vector<MidiEvent>& out)
{
    for (auto& v : voices) if (v.alive) emitOff (v, offset, out);
}

// ---- Var Loop / Patterns ---------------------------------------------------------------
void Engine::variantFor (const SectionSettings& ss, long long cycle, int& p, int& var)
{
    // patterns play in the section's order (1 2 1 3 ...); the first time a pattern plays it is the
    // original, every later time a variation when that pattern's Var is on
    const int len = std::max (1, ss.orderLength());
    const long long c = std::max (0LL, cycle);
    const int idx = (int) (c % len);
    const long long full = c / len;
    p = ss.orderAt (idx);
    int perPass = 0, before = 0;
    for (int i = 0; i < len; ++i)
        if (ss.orderAt (i) == p) { ++perPass; if (i < idx) ++before; }
    const long long rep = full * perPass + before;
    var = (ss.varOn (p) && rep > 0) ? (int) ((rep - 1) % kVariations) + 1 : 0;
}

// v12: song patterns ----------------------------------------------------------------------
double EngineSettings::songPartQuarters() const
{
    double q = 0;
    for (int i = 0; i < NumSections; ++i)
    {
        if (i == RecordSection || ! section[(size_t) i].enabled) continue;
        const auto& ss = section[(size_t) i];
        q = std::max (q, stepsPerBar (timeSig, ss.rate) * std::clamp (ss.bars, 1, kMaxBars) * rateToQuarters (ss.rate));
    }
    return q;
}

int EngineSettings::songLength() const
{
    if (songParts > 0) return std::clamp (songParts, 1, kMaxPatterns);
    int n = 1;
    for (int i = 0; i < NumSections; ++i)
        if (i != RecordSection && section[(size_t) i].enabled) n = std::max (n, section[(size_t) i].orderLength());
    return std::min (n, 16);
}

Engine::StepPlace Engine::placeStep (const EngineSettings& st, int s, long long k)
{
    StepPlace pl;
    const auto& ss = st.section[(size_t) s];
    const int total = std::max (1, stepsPerBar (st.timeSig, ss.rate) * std::clamp (ss.bars, 1, kMaxBars));
    k = std::max (0LL, k);
    const double partQ = st.songPartQuarters();
    const double sq = rateToQuarters (ss.rate);
    if (! st.songSync || s == RecordSection || partQ <= 0 || sq <= 0)
    {
        pl.idx = (int) (k % total);
        pl.cycle = k / total;
        variantFor (ss, pl.cycle, pl.pattern, pl.variation);
        pl.part = (int) (pl.cycle % std::max (1, st.songLength()));
        pl.silent = s != RecordSection && ! ss.playsIn (pl.part);
        return pl;
    }
    // every section moves on together, once per song pattern; a shorter loop repeats inside it
    const long long partSteps = std::max (1LL, std::llround (partQ / sq));
    const long long part = k / partSteps;
    const long long local = k - part * partSteps;
    const long long loopsPerPart = (partSteps + total - 1) / total;
    const long long ownLoop = local / total;
    pl.idx = (int) (local % total);
    pl.cycle = part * loopsPerPart + ownLoop;
    const int len = std::max (1, ss.orderLength());
    const int at = (int) (part % len);
    pl.pattern = ss.orderAt (at);
    int perPass = 0, before = 0;
    for (int i = 0; i < len; ++i)
        if (ss.orderAt (i) == pl.pattern) { ++perPass; if (i < at) ++before; }
    const long long rep = ((part / len) * perPass + before) * loopsPerPart + ownLoop;
    pl.variation = (ss.varOn (pl.pattern) && rep > 0) ? (int) ((rep - 1) % kVariations) + 1 : 0;
    pl.part = (int) (part % std::max (1, st.songLength()));
    pl.silent = ! ss.playsIn (pl.part);
    return pl;
}

const Pattern& Engine::patternAt (int s, const StepPlace& pl)
{
    auto& v = variants[(size_t) s];
    int p = std::clamp (pl.pattern, 0, std::max (0, v.count - 1));
    int var = v.var[(size_t) p] ? pl.variation : 0;
    playingVariant[(size_t) s].store (p * 4 + var);
    playingPart[(size_t) s].store (pl.part);
    return variantPattern (v, patterns[(size_t) s], p, var);
}

const Pattern& Engine::variantPattern (const SectionVariants& v, const Pattern& base, int p, int var)
{
    p = std::clamp (p, 0, std::max (0, v.count - 1));
    if (var > 0 && v.var[(size_t) p]) return v.variation[(size_t) p][(size_t) std::clamp (var - 1, 0, kVariations - 1)];
    if (p > 0) return v.pattern[(size_t) p];
    return base;   // pattern 1 is always the live, editable one
}

const Pattern& Engine::patternFor (int s, long long cycle)
{
    auto& v = variants[(size_t) s];
    int p, var;
    variantFor (settings.section[(size_t) s], cycle, p, var);
    p = std::clamp (p, 0, std::max (0, v.count - 1));
    if (! v.var[(size_t) p]) var = 0;
    playingVariant[(size_t) s].store (p * 4 + var);
    return variantPattern (v, patterns[(size_t) s], p, var);
}

static uint64_t hashPattern (const Pattern& p)
{
    uint64_t h = 1469598103934665603ULL;
    auto add = [&] (uint64_t x) { h ^= x + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2); };
    for (auto& n : p.notes)
    {
        add ((uint64_t) std::llround (n.start * 1024.0)); add ((uint64_t) std::llround (n.length * 1024.0));
        add ((uint64_t) (n.row + 4096)); add ((uint64_t) std::lround (n.velocity * 1000.0f));
        add ((uint64_t) (n.inversion + 8)); add ((uint64_t) (n.source + 8));
    }
    return h;
}

void Engine::refreshVariants()
{
    for (int s = 0; s < NumSections; ++s)
    {
        auto& ss = settings.section[(size_t) s];
        auto& v = variants[(size_t) s];
        if (ss.patternCount() <= 1 && ! ss.varLoop) { v.count = 1; v.varLoop = false; v.var = {}; v.signature = 0; continue; }
        uint64_t sig = hashPattern (patterns[(size_t) s]);
        for (int k = 0; k < kMaxPatterns - 1; ++k)
            sig = sig * 31 ^ (userOwned[(size_t) s][(size_t) k] ? hashPattern (userPatterns[(size_t) s][(size_t) k]) + (uint64_t) k : 7);
        for (int x : { ss.patternCount(), ss.varLoop ? 1 : 0, ss.varMore[0] ? 1 : 0, ss.varMore[1] ? 1 : 0, ss.varMore[2] ? 1 : 0,
                       ss.varMore[3] ? 1 : 0, ss.varMore[4] ? 1 : 0, ss.seed, ss.bars, (int) ss.rate, settings.timeSig.num, settings.timeSig.den, settings.key, settings.scale })
            sig = sig * 1099511628211ULL ^ (uint64_t) (x + 77);
        if (sig == 0) sig = 1;
        if (sig == v.signature) continue;
        buildVariants (settings, patterns[(size_t) s], s, v, userPatternsOf (s));
        v.signature = sig;
    }
}

// ---- Follow ------------------------------------------------------------------------------
bool Engine::isRhythmFollower (int s) const
{
    const int lead = settings.followSource;
    if (! settings.follows (s)) return false;
    if (settings.followMode == FollowMode::Harmony) return false;
    return settings.section[(size_t) lead].enabled && settings.section[(size_t) s].enabled;
}

int Engine::followerHarmonyShift (int s) const
{
    const int lead = settings.followSource;
    if (! settings.follows (s)) return 0;
    if (settings.followMode == FollowMode::Rhythm || lead == DrumsSection) return 0;
    if (s == DrumsSection || ! settings.section[(size_t) lead].enabled) return 0;
    // already taking their notes from the leader through Thru
    if (settings.thruTo (s) && settings.isThruSource (lead)) return 0;
    // the bass already takes its root from the chords
    if (lead == ChordSection && s == BassSection && settings.bassMode == BassMode::FollowChord) return 0;
    return followDegree;
}

void Engine::playFollowers (double on, double len)
{
    for (int f = 0; f < NumSections; ++f)
    {
        if (! isRhythmFollower (f) || ! running[(size_t) f] || ! audible (settings, f)) continue;
        if (settings.thruSilent (f)) continue;
        auto& ss = settings.section[(size_t) f];
        const double sq = stepQuarters (f);
        const int total = totalSteps (f);
        const double stepPos = std::max (0.0, (pos[(size_t) f] + (on - segE0)) / sq);
        const long long k = (long long) std::floor (stepPos + 1e-9);
        const auto place = placeStep (settings, f, k);
        if (place.silent) continue;   // v12: switched off in this song pattern
        const int idx = place.idx;
        const long long cycle = place.cycle;
        const Pattern& pat = patternAt (f, place);
        // the follower's notes that are "current" at this moment: the latest start at or before it
        double best = -1;
        for (auto& n : pat.notes) if (n.start < total && n.start <= idx + 1e-9) best = std::max (best, n.start);
        if (best < 0) for (auto& n : pat.notes) if (n.start < total) best = std::max (best, n.start);
        if (best < 0) continue;
        for (auto& n : pat.notes)
        {
            if (std::abs (n.start - best) > 1e-9 || isRest (ss, f, n) || isDropped (ss, f, n)) continue;
            int vel = (int) std::lround (effectiveVelocity (ss, f, n) * 127.0f);
            soundNote (f, n, on, std::max (0.03, len), vel, cycle);
        }
    }
}

void Engine::fireStep (int s, long long k, double clockAt)
{
    auto& ss = settings.section[(size_t) s];
    const int total = totalSteps (s);
    const auto place = placeStep (settings, s, k);
    const int idx = place.idx;
    const long long cycle = place.cycle;
    playStep[(size_t) s].store (idx);
    const double sq = stepQuarters (s);
    const double qpb = settings.timeSig.quartersPerBar();
    const Pattern& pat = patternAt (s, place);
    // v12: a section switched off in this song pattern keeps time but plays nothing (like Mute)
    const bool canSound = audible (settings, s) && ! place.silent;
    const bool silentSrc = settings.thruSilent (s);   // plays through its Thru target instead
    const bool follower = isRhythmFollower (s);
    const bool leads = settings.followSource == s && s != RecordSection;
    const bool leadRhythm = leads && settings.followMode != FollowMode::Harmony;
    const bool leadHarmony = leads && settings.followMode != FollowMode::Rhythm;

    std::vector<std::pair<int, int>> newRows;
    std::vector<std::pair<double, double>> onsets;
    for (auto& n : pat.notes)
    {
        if (n.start < idx - 1e-9 || n.start >= idx + 1 - 1e-9 || n.start >= total) continue;
        double on = clockAt + (n.start - idx) * sq;
        double len = effectiveLengthQ (ss, s, n, total, sq, qpb);
        int vel = (int) std::lround (effectiveVelocity (ss, s, n) * 127.0f);
        if (s == ChordSection) newRows.push_back ({ n.row, n.inversion });
        if (isRest (ss, s, n) || isDropped (ss, s, n)) continue;
        if (leadRhythm) onsets.push_back ({ on, len });
        if (silentSrc)
        {
            // feeds its Thru target: work out the notes without sounding them
            if (s != ChordSection) soundNote (s, n, on, len, vel, cycle, false);
            continue;
        }
        if (follower) continue;   // plays on the leader's rhythm instead
        if (s == ChordSection && settings.chordStyle == ChordStyle::Pad)
        {
            // pad: hold each chord until the next one, softer
            double next = -1;
            for (auto& m : pat.notes) if (m.start > n.start + 1e-9 && m.start < total && (next < 0 || m.start < next)) next = m.start;
            if (next < 0) { for (auto& m : pat.notes) if (m.start < total && (next < 0 || m.start < next)) next = m.start; next += total; }
            len = std::max (len, (next - n.start) * sq - 0.01);
            vel = (int) std::lround (vel * 0.82);
        }
        if (! canSound && ! (leadHarmony && s != ChordSection)) continue;   // muted: keep time, play nothing
        if (s == RecordSection) vel = (int) std::lround (std::min (1.0f, n.velocity * ss.velocity) * 127.0f);
        soundNote (s, n, on, len, vel, cycle, canSound);
    }

    if (s == ChordSection && ! newRows.empty())
    {
        lastChordRows = newRows;
        rebuildChordPool();
        if (leadHarmony)
        {
            int n = (int) scales()[(size_t) std::clamp (settings.scale, 0, (int) scales().size() - 1)].intervals.size();
            int d = ((currentChordDegree() % n) + n) % n;
            followDegree = d > n / 2 ? d - n : d;
        }
    }

    // Density above 100%: add fill notes on empty steps (the same ones the grid shows)
    SeqNote f;
    if (! silentSrc && ! follower && fillFor (ss, s, pat, idx, total, f))
    {
        double len = std::max (0.02, sq * ss.gate);
        int vel = (int) std::lround (std::min (1.0f, f.velocity * ss.velocity) * 127.0f);
        if (leadRhythm) onsets.push_back ({ clockAt, len });
        if (canSound)
        {
            if (s == ChordSection)
            {
                // repeat the whole previous chord
                double prevStart = -1;
                for (auto& n : pat.notes) if (n.start < total && n.start < idx) prevStart = n.start;
                if (prevStart < 0) for (auto& n : pat.notes) if (n.start < total) prevStart = n.start;
                for (auto& n : pat.notes)
                    if (n.start == prevStart) { SeqNote x = n; x.start = idx; soundNote (s, x, clockAt, len, vel, cycle); }
            }
            else soundNote (s, f, clockAt, len, vel, cycle);
        }
    }

    // Follow (rhythm): every follower plays its current notes on each of the leader's onsets
    if (leadRhythm)
    {
        std::sort (onsets.begin(), onsets.end());
        for (size_t i = 0; i < onsets.size(); ++i)
        {
            if (i > 0 && std::abs (onsets[i].first - onsets[i - 1].first) < 1e-9) continue;
            double len = onsets[i].second;
            for (size_t j = i + 1; j < onsets.size() && std::abs (onsets[j].first - onsets[i].first) < 1e-9; ++j)
                len = std::max (len, onsets[j].second);
            playFollowers (onsets[i].first, len);
        }
    }
}

void Engine::soundNote (int s, const SeqNote& n, double on, double len, int vel, long long cycle, bool sound)
{
    auto& ss = settings.section[(size_t) s];
    int rangeShift = 0;
    if (ss.range != 0 && s != DrumsSection)
    {
        int span = std::abs (ss.range) + 1;
        rangeShift = 12 * (int) (std::max (0LL, cycle) % span) * (ss.range > 0 ? 1 : -1);
    }
    const int transpose = s == DrumsSection ? 0 : 12 * ss.octave + rangeShift;
    const int sh = followerHarmonyShift (s);
    const bool leadHarmony = settings.followSource == s && settings.followMode != FollowMode::Rhythm && s != ChordSection;

    auto h = effectiveHeld();
    int lowest = h.empty() ? defaultTriad (settings)[0] : h.front();
    int tonic = 60, degOff = 0;
    chordTonic (lowest, settings, tonic, degOff);
    const int keyPc = ((tonic % 12) + 12) % 12;
    const int scaleN = (int) scales()[(size_t) std::clamp (settings.scale, 0, (int) scales().size() - 1)].intervals.size();
    const bool thru = settings.thruTo (s);
    const std::vector<int> tp = thru ? thruPool (s) : std::vector<int> {};

    auto degreeOf = [&] (int note)   // scale degree (0..n-1) from the key tonic
    {
        int kt;
        return degreeIndexOf (snapToScale (note, keyPc, settings.scale), keyPc, settings.scale, kt);
    };
    auto noteLeader = [&] (int note)
    {
        if (! leadHarmony) return;
        int d = ((degreeOf (note) - degOff) % scaleN + scaleN) % scaleN;
        followDegree = d > scaleN / 2 ? d - scaleN : d;
    };
    if (std::abs (lastNotesOn[(size_t) s] - on) > 1e-6) { lastNotes[(size_t) s].clear(); lastNotesOn[(size_t) s] = on; }
    const bool harm = ss.harmony && s != DrumsSection && s != RecordSection;
    auto out = [&] (int note, int v, bool chordMember, int route = -1, bool remember = true, bool harmonize = true)
    {
        if (remember && s != DrumsSection && s != RecordSection) lastNotes[(size_t) s].push_back (note - transpose);
        if (! sound) return;
        play (s, note, v, on, on + len, chordMember, route);
        // v11 Harmony: extra voices in the key (the chords harmonize their top note only)
        if (harm && harmonize && (s != ChordSection || ! chordMember))
            for (int x : harmonyNotes (s, note, keyPc))
                if (x >= 0 && x <= 127 && x != note) play (s, x, std::max (1, (int) std::lround (v * 0.8)), on, on + len, true, route);
    };
    auto shifted = [&] (std::vector<int> pool)
    {
        if (sh != 0) for (auto& x : pool) x = shiftDiatonic (x, sh, keyPc, settings.scale);
        std::sort (pool.begin(), pool.end());
        return pool;
    };
    auto pcsOf = [&] (const std::vector<int>& notes)
    {
        std::vector<int> pcs;
        for (int x : notes) { int pc = ((x % 12) + 12) % 12; if (std::find (pcs.begin(), pcs.end(), pc) == pcs.end()) pcs.push_back (pc); }
        return pcs;
    };
    double beatQ = 4.0 / settings.timeSig.den;
    double posQ = n.start * stepQuarters (s);
    const bool strong = std::abs (posQ / beatQ - std::round (posQ / beatQ)) < 1e-6;

    switch (s)
    {
        case ArpSection:
        {
            auto pool = shifted (! tp.empty() ? tp : h);
            int note = arpRowToNote (pool, n.row, settings.arpMode, settings.key, settings.scale);
            if (note < 0) return;
            noteLeader (note);
            out (note + transpose, vel, false);
            break;
        }
        case MelodySection:
        case CounterSection:
        {
            auto pcs = currentChordPcs();
            if (sh != 0 && settings.followSource != ChordSection)
                for (auto& pc : pcs) pc = ((shiftDiatonic (60 + pc, sh, keyPc, settings.scale) % 12) + 12) % 12;
            EngineSettings st = settings;
            if (! tp.empty())
            {
                // another section plays through this one: every note lands on one of its notes
                pcs = pcsOf (shifted (tp));
                st.melodyMode = MelodyMode::ChordTones;
                if (s == CounterSection) st.counterMode = CounterMode::ChordTones;
            }
            int note = s == MelodySection ? melodyRowToNote (n.row, st, tonic, degOff + sh, pcs, strong)
                                          : counterRowToNote (n.row, st, tonic, degOff + sh, pcs, strong, melodyNow (on));
            noteLeader (note);
            out (note + transpose, vel, false);
            break;
        }
        case BassSection:
        {
            const BassMode mode = thru ? BassMode::FollowChord : settings.bassMode;
            int t = tonic, off = degOff;
            if (mode == BassMode::PedalTonic) { t = 48 + settings.key; off = 0; }
            int rootDeg = mode == BassMode::FollowChord ? currentChordDegree() : off;
            // through another section (not the chords): the root is that section's lowest note
            if (thru && ! tp.empty() && ! settings.isThruSource (ChordSection)) rootDeg = degreeOf (tp.front());
            rootDeg += sh;
            int note = bassRowToNote (n.row, settings, t, rootDeg) + transpose;
            noteLeader (note);
            out (note, vel, false);
            int extra = -1;
            switch (settings.bassDouble)
            {
                case BassDouble::OctaveUp:   extra = note + 12; break;
                case BassDouble::OctaveDown: extra = note - 12; break;
                case BassDouble::Fifth:      extra = bassRowToNote (n.row + 4, settings, t, rootDeg) + transpose; break;
                default: break;
            }
            if (extra >= 0) out (extra, (int) (vel * 0.85f), true, -1, false, false);
            break;
        }
        case ChordSection:
        {
            int row = n.row + sh;
            if (! tp.empty())
            {
                // harmonize what plays through: the chord nearest the drawn one that holds its top note
                const int src = degreeOf (tp.back());
                const int rowAbs = row + degOff;
                int bestDelta = 0, bestCost = 99;
                for (int c : { src, src - 2, src - 4 })
                {
                    int d = ((c - rowAbs) % scaleN + scaleN) % scaleN;
                    if (d > scaleN / 2) d -= scaleN;
                    if (std::abs (d) < bestCost) { bestCost = std::abs (d); bestDelta = d; }
                }
                row += bestDelta;
            }
            auto voiced = chordNotesForRow (row, n.inversion);
            if (settings.chordStyle != ChordStyle::Chords && settings.chordStyle != ChordStyle::Pad)
            {
                int ct, co;
                chordTonic (lowest, settings, ct, co);
                auto closed = buildChord (ct, settings.scale, row + co, settings.chordType, 0, Voicing::Close);
                voiced = styleChord (voiced, closed, settings.chordStyle);
            }
            for (size_t vi = 0; vi < voiced.size(); ++vi)
                out (voiced[vi] + transpose, vel, vi + 1 < voiced.size());   // the top note is the one Harmony harmonizes
            break;
        }
        case DrumsSection:
            out (drumRowNote (n.row), vel, false);
            break;
        default:
            // a recorded note plays on the channel / instrument of the section that made it
            out (n.row + transpose, vel, false, n.source >= 0 ? n.source : RecordSection);
            break;
    }
}

std::vector<int> Engine::thruPool (int target) const
{
    std::vector<int> pool;
    for (int src : { (int) ChordSection, (int) ArpSection, (int) MelodySection, (int) BassSection, (int) CounterSection })
    {
        if (src == target || ! settings.isThruSource (src)) continue;
        const auto& v = src == ChordSection ? chordPool : lastNotes[(size_t) src];
        pool.insert (pool.end(), v.begin(), v.end());
    }
    std::sort (pool.begin(), pool.end());
    pool.erase (std::unique (pool.begin(), pool.end()), pool.end());
    // A one-note source (a melody, a bass line) gives an arp nothing to step through but
    // octaves. Put the current harmony in the octave above it, so the arp, melody or
    // counter plays the source note with its chord instead of climbing out of range.
    if (! pool.empty() && pool.size() < 3 && (target == ArpSection || target == MelodySection || target == CounterSection))
    {
        std::vector<int> harmony = (settings.section[ChordSection].enabled && ! chordPool.empty()) ? chordPool : effectiveHeld();
        if (harmony.empty()) harmony = defaultTriad (settings);
        const int base = pool.front();
        for (int h : harmony)
        {
            const int up = ((h - base) % 12 + 12) % 12;
            if (up != 0) pool.push_back (base + up);
        }
        std::sort (pool.begin(), pool.end());
        pool.erase (std::unique (pool.begin(), pool.end()), pool.end());
    }
    return pool;
}

int Engine::melodyNow (double at) const
{
    int best = -1;
    for (auto& v : voices)
        if (v.alive && v.source == MelodySection && v.onClock <= at + 1e-6 && v.offClock > at + 1e-6)
            best = std::max (best, v.note - 12 * settings.globalOctave);
    if (best < 0 && settings.thruSilent (MelodySection) && ! lastNotes[MelodySection].empty())
        best = lastNotes[MelodySection].back();
    return best;
}

void Engine::scheduleCC (int s, int cc, int value, double at)
{
    pendingCC.push_back ({ at, s, cc, std::clamp (value, 0, 127) });
}

std::vector<int> Engine::harmonyNotes (int s, int note, int keyPc) const
{
    const int sc = settings.scale;
    auto dia = [&] (int deg) { return shiftDiatonic (note, deg, keyPc, sc); };
    switch ((HarmonyType) std::clamp (settings.section[(size_t) s].harmonyType, 0, 9))
    {
        case HarmonyType::ThirdAbove:   return { dia (2) };
        case HarmonyType::ThirdBelow:   return { dia (-2) };
        case HarmonyType::SixthBelow:   return { dia (-5) };
        case HarmonyType::TriadAbove:   return { dia (2), dia (4) };
        case HarmonyType::OctaveUp:     return { note + 12 };
        case HarmonyType::OctaveDown:   return { note - 12 };
        case HarmonyType::FifthAbove:   return { dia (4) };
        case HarmonyType::Choir:        return { dia (2), dia (-5) };
        case HarmonyType::TenthBelow:   return { dia (-9) };
        case HarmonyType::ChordToneAbove:
        {
            auto pcs = currentChordPcs();
            if (pcs.empty()) return { dia (2) };
            for (int up = 1; up <= 12; ++up)
                if (std::find (pcs.begin(), pcs.end(), (note + up) % 12) != pcs.end()) return { note + up };
            return { note + 12 };
        }
    }
    return {};
}

/** v11 Rhythm: re-strikes a note on the track's rhythm (hits inside the note's span), each hit
    then shaped by the Behaviour. */
void Engine::play (int s, int note, int vel, double on, double off, bool chordMember, int route)
{
    const auto& ss = settings.section[(size_t) s];
    if (! ss.rhythm || s == RecordSection || s == DrumsSection)
    {
        playShaped (s, note, vel, on, off, chordMember, route);
        return;
    }
    const auto& rt = rhythmTypes()[(size_t) std::clamp (ss.rhythmType, 0, (int) rhythmTypes().size() - 1)];
    double hits[64]; bool acc[64]; int n = 0;
    const double base = std::floor ((on + 1e-6) / rt.period) * rt.period;
    for (double p0 = base; p0 < off - 1e-6 && n < 64; p0 += rt.period)
        for (auto& h : rt.hits)
        {
            const double t = p0 + h.pos;
            if (t >= on - 1e-6 && t < off - 0.02 && n < 64) { hits[n] = t; acc[n] = h.accent; ++n; }
        }
    if (n <= 1 && (n == 0 || std::abs (hits[0] - on) < 1e-6))
    {
        playShaped (s, note, vel, on, off, chordMember, route);
        return;
    }
    for (int i = 0; i < n; ++i)
    {
        const double next = i + 1 < n ? hits[i + 1] : off;
        const double len = std::max (0.03, (next - hits[i]) * (i + 1 < n ? 0.82 : 1.0));
        const int v = std::clamp ((int) std::lround (vel * (acc[i] ? 1.0 : 0.8)), 1, 127);
        playShaped (s, note, v, hits[i], hits[i] + len, chordMember, route);
    }
}

/** Behaviour: shapes timing, length, velocity, range and expression like a real instrument family. */
void Engine::playShaped (int s, int note, int vel, double on, double off, bool chordMember, int route)
{
    const Behavior beh = settings.section[(size_t) s].behavior;
    double len = off - on;
    if (beh == Behavior::Off || s == RecordSection)
    {
        schedule (note, vel, on, off, s, route);
        return;
    }
    const double qpb = settings.timeSig.quartersPerBar();
    const double msQ = currentBpm / 60000.0;                     // quarters per millisecond
    const uint32_t h = mix32 ((uint32_t) (s * 7919) ^ (uint32_t) (note * 131) ^ ((uint32_t) std::llround (on * 96.0) * 2654435761U));
    const float r1 = (float) (h & 0xFFFF) / 65535.0f, r2 = (float) ((h >> 16) & 0xFFFF) / 65535.0f;
    const bool melodic = ! chordMember && s != ChordSection && s != DrumsSection;
    const double gridOn = on;
    double v = vel;
    int lo = 0, hi = 127;
    auto fold = [&] { while (note > hi && note - 12 >= 0) note -= 12; while (note < lo) note += 12; };

    switch (beh)
    {
        case Behavior::Strings:
        {
            on += r1 * 12.0 * msQ;                                  // bows land a touch late
            v = v * 0.75 + 0.25 * 88.0;                             // smoother dynamics
            len = std::max (len, 0.08);
            if (melodic)
                for (auto& o : voices)                              // legato: overlap into the next note
                    if (o.alive && o.source == s && o.onClock < on && o.offClock >= on - 0.3 && o.offClock <= on + 0.02)
                        o.offClock = std::max (o.onClock + 0.01, on + 0.04);
            lo = 28; hi = 103;
            break;
        }
        case Behavior::Brass:
        {
            on += (r1 - 0.5f) * 10.0 * msQ;
            const bool phraseStart = gridOn - lastOff[(size_t) s] > 0.45;
            v = v * 0.85 + 18.0 + (phraseStart ? 14.0 : 0.0);       // tongued attack at the start of a phrase
            len = len < 0.5 ? len * 0.8 : len - 0.06;               // short notes tongued, long ones breathe
            lo = 34; hi = 84;
            break;
        }
        case Behavior::Woodwinds:
        {
            on += (r1 - 0.5f) * 8.0 * msQ;
            v = v * 0.8 + 16.0;
            if (melodic)
                for (auto& o : voices)                              // one player: a new note ends the last one
                    if (o.alive && o.source == s && o.onClock < on && o.offClock > on)
                        o.offClock = std::max (o.onClock + 0.01, on - 0.004);
            if (len > 2.0) len -= 0.15;                             // a breath on long notes
            lo = 34; hi = 96;
            break;
        }
        case Behavior::Percussion:
        {
            on += (r1 - 0.5f) * 6.0 * msQ;
            const double inBar = std::fmod (std::max (0.0, gridOn), qpb);
            const double beat = 4.0 / settings.timeSig.den;
            const double inBeat = std::fmod (inBar, beat);
            if (inBar < 0.02 || qpb - inBar < 0.02) v += 14;        // downbeat
            else if (inBeat < 0.02 || beat - inBeat < 0.02) v += 4; // beats
            else v -= 8;                                            // off-beats lighter
            v += (r2 - 0.5f) * 12.0;
            len = std::min (len, 0.25);                             // struck: no sustain
            if (melodic && v >= 112)                                // flam on the big hits
                schedule (note, (int) (v * 0.45), on - 0.035, on + 0.02, s, route);
            break;
        }
        case Behavior::Bass:
        {
            // one low voice: folded into the bass register, stacked notes keep the lowest,
            // a new note ends the last one, the downbeats lean in
            lo = 28; hi = 55;
            fold();
            for (auto& o : voices)
            {
                if (! o.alive || o.source != s) continue;
                if (! o.started && std::abs (o.onClock - on) < 1e-6)
                {
                    if (o.note - 12 * settings.globalOctave <= note) return;   // a lower note already plays here
                    o.alive = false;                   // this one is lower: it replaces it
                }
                else if (o.onClock < on && o.offClock > on)
                    o.offClock = std::max (o.onClock + 0.01, on - 0.004);
            }
            const double inBar = std::fmod (std::max (0.0, gridOn), qpb);
            const double beat = 4.0 / settings.timeSig.den;
            const double inBeat = std::fmod (inBar, beat);
            if (inBar < 0.02 || qpb - inBar < 0.02) v += 10;
            else if (! (inBeat < 0.02 || beat - inBeat < 0.02)) v -= 6;
            break;
        }
        default: break;
    }
    fold();
    vel = std::clamp ((int) std::lround (v), 1, 127);
    len = std::max (0.02, len);
    lastOff[(size_t) s] = std::max (lastOff[(size_t) s], gridOn + len);

    // expression (CC1 dynamics + CC11) for orchestral libraries and the built-in synth
    if (beh != Behavior::Percussion && std::abs (gridOn - lastCCOn[(size_t) s]) > 1e-6)
    {
        lastCCOn[(size_t) s] = gridOn;
        pendingCC.erase (std::remove_if (pendingCC.begin(), pendingCC.end(), [&] (const PendingCC& c)
                         { return c.section == s && c.clock > gridOn - 1e-9; }), pendingCC.end());
        const int dyn = std::clamp (vel, 24, 127);
        const double at = std::max (clock, on - 0.002);
        scheduleCC (s, 1, dyn, at);
        scheduleCC (s, 11, std::min (127, dyn + 12), at);
        if (len >= 1.0)
        {
            // long notes swell: strings and winds crescendo then relax, loud brass hits fall back and grow
            static const double tpos[3] = { 0.25, 0.55, 0.85 };
            const double shape[2][3] = { { 1.06, 1.14, 0.94 }, { 0.72, 0.9, 1.06 } };
            const int row = (beh == Behavior::Brass && vel >= 100) ? 1 : 0;
            for (int i = 0; i < 3; ++i) scheduleCC (s, 1, (int) std::lround (dyn * shape[row][i]), on + len * tpos[i]);
        }
    }
    schedule (note, vel, on, on + len, s, route);
}

void Engine::rebuildChordPool()
{
    chordPool.clear();
    for (auto [r, inv] : lastChordRows)
        for (int x : chordNotesForRow (r, inv))
            chordPool.push_back (x + 12 * settings.section[ChordSection].octave);
    std::sort (chordPool.begin(), chordPool.end());
    chordPool.erase (std::unique (chordPool.begin(), chordPool.end()), chordPool.end());
}

// ---------------------------------------------------------------------------
void Engine::updateActivity (int offset, std::vector<MidiEvent>& out)
{
    bool nowActive = ! effectiveHeld().empty();
    if (nowActive && ! active)
    {
        active = true;
        for (int s : { (int) ArpSection, (int) ChordSection, (int) MelodySection, (int) BassSection, (int) CounterSection, (int) DrumsSection })
        {
            if (settings.retrigger == Retrigger::Restart) resetSection (s, 0);
            else resetSection (s, pos[(size_t) s]);
        }
        primeChordPool();
    }
    else if (nowActive && ! lastChordRows.empty())
    {
        rebuildChordPool(); // held notes changed: transpose the current chord
    }
    else if (! nowActive && active)
    {
        active = false;
        pendingCC.clear();
        for (int s : { (int) ArpSection, (int) ChordSection, (int) MelodySection, (int) BassSection, (int) CounterSection, (int) DrumsSection })
        {
            killSource (s, offset, out);
            lastNotes[(size_t) s].clear();
            playStep[(size_t) s].store (-1);
        }
    }
}

void Engine::handleInput (const MidiEvent& e, std::vector<MidiEvent>& out)
{
    const bool generating = settings.section[ArpSection].enabled || settings.section[ChordSection].enabled
                         || settings.section[MelodySection].enabled || settings.section[BassSection].enabled
                         || settings.section[CounterSection].enabled || settings.section[DrumsSection].enabled;

    if (e.isNoteOn())
    {
        int n = e.data1;
        int mapped = settings.scaleLock ? snapToScale (n, settings.key, settings.scale) : n;
        inputMap[(size_t) n] = mapped;
        if (held.empty() && settings.latch) latched.clear();
        if (std::find (held.begin(), held.end(), mapped) == held.end())
        {
            held.push_back (mapped);
            std::sort (held.begin(), held.end());
        }
        if (settings.latch) { latched = held; }

        if (! generating)
        {
            Voice v; v.note = mapped; v.vel = e.data2; v.onClock = clock;
            v.offClock = std::numeric_limits<double>::max(); v.source = kPassThrough; v.alive = true;
            voices.push_back (v);
            emitOn (voices.back(), e.sampleOffset, out);
        }
        updateActivity (e.sampleOffset, out);
    }
    else if (e.isNoteOff())
    {
        int n = e.data1;
        int mapped = inputMap[(size_t) n] >= 0 ? inputMap[(size_t) n] : n;
        inputMap[(size_t) n] = -1;
        held.erase (std::remove (held.begin(), held.end(), mapped), held.end());
        for (auto& v : voices)
            if (v.alive && v.source == kPassThrough && v.note == mapped) emitOff (v, e.sampleOffset, out);
        updateActivity (e.sampleOffset, out);
    }
    else
    {
        out.push_back (e); // CCs, pitch bend, aftertouch… pass through untouched
    }
}

void Engine::advance (int segStart, int segLen, double bpm, std::vector<MidiEvent>& out)
{
    if (segLen <= 0) return;
    const double dtQ = segLen * bpm / (60.0 * sampleRate);
    const double E0 = clock;
    segE0 = E0;

    for (int s = 0; s < NumSections; ++s)
    {
        bool r = sectionRunning (s);
        if (r && ! running[(size_t) s] && s == RecordSection
            && settings.retrigger != Retrigger::Host) resetSection (s, 0);
        if (! r && running[(size_t) s]) { playStep[(size_t) s].store (-1); playingVariant[(size_t) s].store (-1); playingPart[(size_t) s].store (-1); }
        running[(size_t) s] = r;

        // muting (or another section's solo) silences the section straight away
        bool a = audible (settings, s);
        if (! a && wasAudible[(size_t) s])
        {
            for (auto& v : voices)
                if (v.alive && v.source == s)
                    emitOff (v, segStart, out);
        }
        wasAudible[(size_t) s] = a;

        // A new rate changes every step's time. Re-aim the next step at the current position,
        // otherwise a slower rate would wait (k * new step length) before playing again.
        const double sq = stepQuarters (s);
        if (lastStepQ[(size_t) s] > 0 && std::abs (sq - lastStepQ[(size_t) s]) > 1e-12)
            nextK[(size_t) s] = firstStepAtOrAfter (s, pos[(size_t) s]);
        lastStepQ[(size_t) s] = sq;
    }

    std::array<int, NumSections> order {};
    {
        int k = 0;
        for (int s : { (int) ChordSection, (int) MelodySection, (int) ArpSection, (int) BassSection, (int) CounterSection })
            if (settings.isThruSource (s)) order[(size_t) k++] = s;
        for (int s : { (int) ChordSection, (int) ArpSection, (int) MelodySection, (int) BassSection,
                       (int) CounterSection, (int) DrumsSection, (int) RecordSection })
            if (! settings.isThruSource (s)) order[(size_t) k++] = s;
    }

    auto toOffset = [&] (double rel)
    {
        int o = segStart + (int) std::floor (rel / dtQ * segLen);
        return std::clamp (o, segStart, segStart + segLen - 1);
    };

    int lastOff = 0;   // events go out in time order: a note scheduled a hair in the past (a flam)
                       // must not get an earlier offset than a note-off already sent this block
    for (int guard = 0; guard < 4096; ++guard)
    {
        // find the next event in this segment
        double best = dtQ; int kind = -1; Voice* bv = nullptr;
        for (auto& v : voices)
        {
            if (! v.alive) continue;
            if (v.started)
            {
                double t = std::max (0.0, v.offClock - E0);
                if (t < best || (t <= best && kind > 0)) { best = t; kind = 0; bv = &v; }
            }
        }
        for (auto& v : voices)
        {
            if (! v.alive || v.started) continue;
            double t = std::max (0.0, v.onClock - E0);
            if (t < best) { best = t; kind = 1; bv = &v; }
        }
        int ccIndex = -1;
        for (size_t i = 0; i < pendingCC.size(); ++i)
        {
            double t = std::max (0.0, pendingCC[i].clock - E0);
            if (t < best || (t <= best && kind == 1)) { best = t; kind = 2; bv = nullptr; ccIndex = (int) i; }
        }
        // section steps: Thru sources first so they can feed their targets at the same instant
        for (int s : order)
        {
            if (! running[(size_t) s]) continue;
            double t = std::max (0.0, stepTime (s, nextK[(size_t) s]) - pos[(size_t) s]);
            if (t < best || (kind == 1 && t <= best)) { best = t; kind = 10 + s; bv = nullptr; }
        }
        if (kind < 0) break;

        clock = E0 + best;
        int off = std::max (lastOff, toOffset (best));
        lastOff = off;
        if (kind == 0)      emitOff (*bv, off, out);
        else if (kind == 1) emitOn (*bv, off, out);
        else if (kind == 2)
        {
            auto c = pendingCC[(size_t) ccIndex];
            pendingCC.erase (pendingCC.begin() + ccIndex);
            if (audible (settings, c.section))
            {
                auto e = MidiEvent::cc (channelFor (c.section), c.cc, c.value, off);
                e.source = (int8_t) c.section;
                out.push_back (e);
            }
        }
        else
        {
            int s = kind - 10;
            fireStep (s, nextK[(size_t) s], clock);
            nextK[(size_t) s]++;
        }
    }

    for (int s = 0; s < NumSections; ++s)
        if (running[(size_t) s] || settings.retrigger == Retrigger::Host) pos[(size_t) s] += dtQ;
    clock = E0 + dtQ;

    if (recState == RecState::Recording)
    {
        double len = settings.section[RecordSection].bars * settings.timeSig.quartersPerBar();
        if (clock - recStart >= len) finishRecording (recStart + len);
    }

    voices.erase (std::remove_if (voices.begin(), voices.end(), [] (const Voice& v) { return ! v.alive; }), voices.end());
}

void Engine::process (const std::vector<MidiEvent>& in, int numSamples, const HostInfo& host,
                      std::vector<MidiEvent>& out)
{
    out.clear();

    if (panicRequest.exchange (false))
    {
        killAll (0, out);
        for (int ch = 1; ch <= 16; ++ch)
        {
            out.push_back (MidiEvent::cc (ch, 123, 0, 0));
            out.push_back (MidiEvent::cc (ch, 120, 0, 0));
        }
        held.clear(); latched.clear(); inputMap.fill (-1);
        voices.clear();
        updateActivity (0, out);
    }

    if (int r = recRequest.exchange (0))
    {
        if (r == 1)
        {
            if (! settings.overdub) patterns[RecordSection].clear();
            recState = RecState::Armed;
            for (auto& a : recOnClock) a.fill (-1);
        }
        else if (recState == RecState::Recording) finishRecording (clock);
        else recState = RecState::Idle;
    }

    refreshVariants();
    double bpm = (settings.syncToHost && host.valid) ? host.bpm : settings.bpm;
    if (bpm <= 1) bpm = 120;
    currentBpm = bpm;

    // Host-locked positions
    if (settings.retrigger == Retrigger::Host && host.valid && host.playing)
    {
        for (int s = 0; s < NumSections; ++s)
        {
            double len = totalSteps (s) * stepQuarters (s);
            double hp = std::fmod (host.ppq, len);
            if (hp < 0) hp += len;
            double cur = std::fmod (pos[(size_t) s], len);
            if (! hostWasPlaying || std::abs (hp - cur) > 1e-3)
                resetSection (s, host.ppq);
        }
    }
    hostWasPlaying = host.valid && host.playing;

    // latch / play changes can alter activity outside of note events
    if (! settings.latch) latched.clear();
    updateActivity (0, out);

    int cur = 0;
    for (auto& e : in)
    {
        int at = std::clamp (e.sampleOffset, 0, numSamples);
        advance (cur, at - cur, bpm, out);
        cur = at;
        MidiEvent ev = e; ev.sampleOffset = std::min (at, numSamples - 1);
        handleInput (ev, out);
    }
    advance (cur, numSamples - cur, bpm, out);

    // Keep the order events were made in at the same sample offset: a retrigger is
    // "on A, off A, on B", and moving every note-off first would turn it into "off, on, on",
    // which leaves the note hanging in most instruments.
    std::stable_sort (out.begin(), out.end(), [] (const MidiEvent& a, const MidiEvent& b)
    {
        return a.sampleOffset < b.sampleOffset;
    });

    // label context for the UI
    auto pool = settings.thruTo (ArpSection) ? thruPool (ArpSection) : effectiveHeld();
    if (pool.empty()) pool = effectiveHeld();
    if (pool.empty()) pool = defaultTriad (settings);
    int n = std::min ((int) pool.size(), 16);
    for (int i = 0; i < n; ++i) labelPool[(size_t) i].store (pool[(size_t) i]);
    labelPoolSize.store (n);
    auto h = effectiveHeld();
    int tonic, offs;
    chordTonic (h.empty() ? defaultTriad (settings)[0] : h.front(), settings, tonic, offs);
    labelTonic.store (tonic);
    labelDegreeOffset.store (offs);
    labelChordDegree.store (currentChordDegree());
    recStateAtomic.store ((int) recState);

    const double recLen = std::clamp (settings.section[RecordSection].bars, 1, kMaxBars) * settings.timeSig.quartersPerBar();
    recordLenQ.store (recLen);
    if (recState == RecState::Recording) recordPosQ.store (std::clamp (clock - recStart, 0.0, recLen));
    else if (running[RecordSection]) recordPosQ.store (std::fmod (std::max (0.0, pos[RecordSection]), recLen));
    else recordPosQ.store (-1.0);
}

std::vector<int> Engine::getLabelPool() const
{
    std::vector<int> p;
    int n = labelPoolSize.load();
    for (int i = 0; i < n; ++i) p.push_back (labelPool[(size_t) i].load());
    return p;
}

// ---------------------------------------------------------------------------
void Engine::recordNoteOn (int note, int vel, double c, int source)
{
    if (recState == RecState::Armed)
    {
        recState = RecState::Recording;
        recStart = c;
        for (auto& a : recOnClock) a.fill (-1);
    }
    if (recState != RecState::Recording) return;
    const double len = settings.section[RecordSection].bars * settings.timeSig.quartersPerBar();
    if (c - recStart >= len - 1e-9) { finishRecording (recStart + len); return; }
    const int slot = recSlot (source);
    if (recOnClock[(size_t) slot][(size_t) note] >= 0) recordNoteOff (note, c, source);   // retriggered
    recOnClock[(size_t) slot][(size_t) note] = c;
    recOnVel[(size_t) slot][(size_t) note] = vel;
}

void Engine::recordNoteOff (int note, double c, int source)
{
    if (recState != RecState::Recording) return;
    const int slot = recSlot (source);
    double on = recOnClock[(size_t) slot][(size_t) note];
    if (on < 0) return;
    recOnClock[(size_t) slot][(size_t) note] = -1;

    auto& rs = settings.section[RecordSection];
    const double sq = rateToQuarters (rs.rate);
    const double total = totalSteps (RecordSection);
    double start = (on - recStart) / sq;
    double end = (c - recStart) / sq;

    if (settings.quantize)
    {
        double g = rateToQuarters (settings.quantizeRate) / sq;   // grid in steps
        double s = settings.quantizeStrength;
        double qs = std::round (start / g) * g;
        double qe = std::round (end / g) * g;
        if (qe <= qs) qe = qs + g;
        start += (qs - start) * s;
        end += (qe - end) * s;
    }
    if (start >= total - 1e-6) return;   // quantized past the end of the clip
    if (start < 0) start = 0;

    int pitch = note;
    if (settings.scaleLock) pitch = snapToScale (pitch, settings.key, settings.scale);

    SeqNote n;
    n.start = start;
    n.length = std::max (0.05, std::min (end - start, total - start));
    n.row = pitch;
    n.velocity = recOnVel[(size_t) slot][(size_t) note] / 127.0f;
    n.source = source;
    patterns[RecordSection].notes.push_back (n);
    patterns[RecordSection].sortByTime();
}

void Engine::finishRecording (double c)
{
    for (int slot = 0; slot < kRecSlots; ++slot)
        for (int i = 0; i < 128; ++i)
            if (recOnClock[(size_t) slot][(size_t) i] >= 0) recordNoteOff (i, c, slot - 1);
    recState = RecState::Idle;
}
} // namespace cp
