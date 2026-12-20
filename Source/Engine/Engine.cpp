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
        int maxRow = s == MelodySection ? kMelodyRows - 1 : s == BassSection ? kBassRows - 1 : 11;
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
    for (auto& p : labelPool) p.store (0);
    voices.reserve (512);
    inputMap.fill (-1);
    for (auto& a : recOnClock) a.fill (-1);
    wasAudible.fill (true);
}

void Engine::prepare (double sr) { sampleRate = sr > 0 ? sr : 44100.0; reset(); }

void Engine::reset()
{
    voices.clear();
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

void Engine::fireStep (int s, long long k, double clockAt)
{
    auto& ss = settings.section[(size_t) s];
    const int total = totalSteps (s);
    const int idx = (int) (k % total);
    const long long cycle = k / total;
    playStep[(size_t) s].store (idx);
    const double sq = stepQuarters (s);
    const double qpb = settings.timeSig.quartersPerBar();

    const bool followMode = settings.follow && settings.section[ArpSection].enabled && s == ChordSection;

    // Range: each loop pass moves up (or down) an octave, then wraps back
    int rangeShift = 0;
    if (ss.range != 0)
    {
        int span = std::abs (ss.range) + 1;
        rangeShift = 12 * (int) (cycle % span) * (ss.range > 0 ? 1 : -1);
    }
    const int transpose = 12 * ss.octave + rangeShift;

    auto lengthFor = [&] (const SeqNote& n) { return effectiveLengthQ (ss, s, n, total, sq, qpb); };
    const bool canSound = audible (settings, s);

    // chord context for Melody / Bass
    int tonic = 60, degOff = 0;
    if (s == MelodySection || s == BassSection)
    {
        auto h = effectiveHeld();
        int lowest = h.empty() ? defaultTriad (settings)[0] : h.front();
        chordTonic (lowest, settings, tonic, degOff);
        if (s == BassSection && settings.bassMode == BassMode::PedalTonic)
        {
            tonic = 48 + settings.key; degOff = 0;
        }
    }
    std::vector<int> chordPcs;
    if (s == MelodySection) chordPcs = currentChordPcs();
    const int chordDeg = (s == BassSection && settings.bassMode == BassMode::FollowChord) ? currentChordDegree() : degOff;

    auto soundNote = [&] (const SeqNote& n, double on, double len, int vel)
    {
        if (s == ArpSection)
        {
            std::vector<int> pool = (settings.follow && settings.section[ChordSection].enabled && ! chordPool.empty())
                                        ? chordPool : effectiveHeld();
            std::sort (pool.begin(), pool.end());
            int note = arpRowToNote (pool, n.row, settings.arpMode, settings.key, settings.scale);
            if (note >= 0) schedule (note + transpose, vel, on, on + len, ArpSection);
        }
        else if (s == MelodySection)
        {
            double beatQ = 4.0 / settings.timeSig.den;
            double posQ = n.start * sq;
            bool strong = std::abs (posQ / beatQ - std::round (posQ / beatQ)) < 1e-6;
            int note = melodyRowToNote (n.row, settings, tonic, degOff, chordPcs, strong);
            schedule (note + transpose, vel, on, on + len, MelodySection);
        }
        else if (s == BassSection)
        {
            int note = bassRowToNote (n.row, settings, tonic, chordDeg) + transpose;
            schedule (note, vel, on, on + len, BassSection);
            int extra = -1;
            switch (settings.bassDouble)
            {
                case BassDouble::OctaveUp:   extra = note + 12; break;
                case BassDouble::OctaveDown: extra = note - 12; break;
                case BassDouble::Fifth:      extra = bassRowToNote (n.row + 4, settings, tonic, chordDeg) + transpose; break;
                default: break;
            }
            if (extra >= 0) schedule (extra, (int) (vel * 0.85f), on, on + len, BassSection);
        }
        else if (s == ChordSection)
        {
            auto notes = chordNotesForRow (n.row, n.inversion);
            for (int x : notes) schedule (x + transpose, vel, on, on + len, ChordSection);
        }
        else
        {
            // a recorded note plays on the channel / instrument of the section that made it
            schedule (n.row + transpose, vel, on, on + len, RecordSection, n.source >= 0 ? n.source : RecordSection);
        }
    };

    std::vector<std::pair<int, int>> newRows;
    for (auto& n : patterns[(size_t) s].notes)
    {
        if (n.start < idx - 1e-9 || n.start >= idx + 1 - 1e-9 || n.start >= total) continue;

        double on = clockAt + (n.start - idx) * sq;
        double len = lengthFor (n);
        int vel = (int) std::lround (effectiveVelocity (ss, s, n) * 127.0f);

        if (s == ChordSection)
        {
            newRows.push_back ({ n.row, n.inversion });
            if (followMode) continue;   // chord feeds the arp pool instead of sounding
        }
        if (! canSound) continue;       // muted: keep time (and the chord for Follow), play nothing
        if (isRest (ss, s, n) || isDropped (ss, s, n)) continue;
        if (s == RecordSection) vel = (int) std::lround (std::min (1.0f, n.velocity * ss.velocity) * 127.0f);
        soundNote (n, on, len, vel);
    }

    if (s == ChordSection && ! newRows.empty())
    {
        lastChordRows = newRows;
        rebuildChordPool();
    }

    // Density above 100%: add fill notes on empty steps (the same ones the grid shows)
    SeqNote f;
    if (canSound && ! (s == ChordSection && followMode) && fillFor (ss, s, patterns[(size_t) s], idx, total, f))
    {
        double len = std::max (0.02, sq * ss.gate);
        int vel = (int) std::lround (std::min (1.0f, f.velocity * ss.velocity) * 127.0f);
        if (s == ChordSection)
        {
            // repeat the whole previous chord
            double prevStart = -1;
            for (auto& n : patterns[(size_t) s].notes) if (n.start < total && n.start < idx) prevStart = n.start;
            if (prevStart < 0) for (auto& n : patterns[(size_t) s].notes) if (n.start < total) prevStart = n.start;
            for (auto& n : patterns[(size_t) s].notes)
                if (n.start == prevStart) { SeqNote x = n; x.start = idx; soundNote (x, clockAt, len, vel); }
        }
        else soundNote (f, clockAt, len, vel);
    }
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
        for (int s : { (int) ArpSection, (int) ChordSection, (int) MelodySection, (int) BassSection })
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
        for (int s : { (int) ArpSection, (int) ChordSection, (int) MelodySection, (int) BassSection })
        {
            killSource (s, offset, out);
            playStep[(size_t) s].store (-1);
        }
    }
}

void Engine::handleInput (const MidiEvent& e, std::vector<MidiEvent>& out)
{
    const bool generating = settings.section[ArpSection].enabled || settings.section[ChordSection].enabled
                         || settings.section[MelodySection].enabled || settings.section[BassSection].enabled;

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

    for (int s = 0; s < NumSections; ++s)
    {
        bool r = sectionRunning (s);
        if (r && ! running[(size_t) s] && s == RecordSection
            && settings.retrigger != Retrigger::Host) resetSection (s, 0);
        if (! r && running[(size_t) s]) playStep[(size_t) s].store (-1);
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

    auto toOffset = [&] (double rel)
    {
        int o = segStart + (int) std::floor (rel / dtQ * segLen);
        return std::clamp (o, segStart, segStart + segLen - 1);
    };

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
        // section steps: chord first so Follow can feed the arp at the same instant
        for (int s : { (int) ChordSection, (int) ArpSection, (int) MelodySection, (int) BassSection, (int) RecordSection })
        {
            if (! running[(size_t) s]) continue;
            double t = std::max (0.0, stepTime (s, nextK[(size_t) s]) - pos[(size_t) s]);
            if (t < best || (kind == 1 && t <= best)) { best = t; kind = 10 + s; bv = nullptr; }
        }
        if (kind < 0) break;

        clock = E0 + best;
        int off = toOffset (best);
        if (kind == 0)      emitOff (*bv, off, out);
        else if (kind == 1) emitOn (*bv, off, out);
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
    auto pool = (settings.follow && settings.section[ChordSection].enabled && ! chordPool.empty())
                    ? chordPool : effectiveHeld();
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
