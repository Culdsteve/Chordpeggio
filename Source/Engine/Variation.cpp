// Var Loop variations and the Patterns 2..4 of a section (see Engine::buildVariants).
#include "Engine.h"
#include "Presets.h"
#include <algorithm>
#include <random>

namespace cp
{
namespace
{
/** Rows that make one "octave" of a section's grid (used to fold shifted notes back in range). */
int octaveRows (int s)
{
    switch (s)
    {
        case MelodySection: case BassSection: case ChordSection: return 7;
        case ArpSection: case PadsSection: return 3;
        default: return 12;
    }
}

Pattern shiftRows (const Pattern& p, int s, int shift)
{
    const int maxRow = sectionRows (s) - 1, oct = octaveRows (s);
    Pattern out = p;
    for (auto& n : out.notes)
    {
        int r = n.row + shift;
        while (r > maxRow) r -= oct;
        while (r < 0) r += oct;
        n.row = std::clamp (r, 0, maxRow);
    }
    return out;
}

bool occupied (const Pattern& p, double step, int row)
{
    for (auto& n : p.notes) if (n.row == row && std::abs (n.start - step) < 1e-9) return true;
    return false;
}

void addHit (Pattern& p, double step, int row, float vel)
{
    if (occupied (p, step, row)) return;
    SeqNote n; n.start = step; n.length = 1; n.row = row; n.velocity = vel;
    p.notes.push_back (n);
}

/** Drums Var Loop: a fill in the last half bar (toms rolling down into the next loop) and a
    crash on the first beat of the variation. */
Pattern drumFill (const Pattern& p, int perBar, int bars, std::mt19937& rng)
{
    Pattern out;
    const int total = perBar * bars;
    const int fillLen = std::max (2, perBar / 2);
    const int from = total - fillLen;
    for (auto& n : p.notes)
        if (n.start < from || n.row == 0) out.notes.push_back (n);   // kicks stay under the fill
    static const int toms[] = { 2, 6, 6, 5, 5, 4, 4, 0 };
    const int stride = perBar >= 12 ? 1 : 1;
    std::uniform_int_distribution<int> skip (0, 5);
    for (int i = 0, k = 0; from + i < total; i += stride, ++k)
    {
        if (fillLen > 4 && skip (rng) == 0 && i > 0 && i < fillLen - 1) continue;   // a little air in the roll
        int row = toms[std::min (7, k * 8 / std::max (1, fillLen))];
        addHit (out, from + i, row, 0.6f + 0.35f * (float) i / (float) fillLen);
    }
    addHit (out, 0, 10, 0.95f);   // crash
    out.sortByTime();
    return out;
}

/** Drums Patterns 2..4: related grooves (a kick/hat variation, a busier one, a half-time one). */
Pattern drumGroove (const Pattern& p, int k, int perBar, int bars, std::mt19937& rng)
{
    Pattern out = p;
    const int total = perBar * bars;
    const int eighth = std::max (1, perBar / 8), beat = std::max (1, perBar / 4);
    std::uniform_int_distribution<int> pick (0, std::max (0, total / eighth - 1));
    if (k == 1)
    {
        for (int i = 0; i < bars * 2; ++i) addHit (out, pick (rng) * eighth, 0, 0.7f);   // extra kicks
        for (auto& n : out.notes)                                                         // open hat on the "and" of 4
            if (n.row == 7 && std::fmod (n.start + eighth, (double) perBar) < 1e-9) n.row = 8;
    }
    else if (k == 2)
    {
        for (int st = 0; st < total; st += eighth) addHit (out, st, 7, 0.5f);           // driving hats
        for (int b = 0; b < bars; ++b)
            for (int q = 1; q < 4; q += 2) addHit (out, b * perBar + q * beat, 9, 0.6f); // tambourine on 2 and 4
    }
    else
    {
        // half time: snares only on beat 3, toms on the last beat
        out.notes.erase (std::remove_if (out.notes.begin(), out.notes.end(), [&] (const SeqNote& n)
        {
            return (n.row == 2 || n.row == 3) && std::abs (std::fmod (n.start, (double) perBar) - 2.0 * beat) > 1e-9;
        }), out.notes.end());
        for (int b = 0; b < bars; ++b)
        {
            addHit (out, b * perBar + 2 * beat, 2, 0.9f);
            addHit (out, b * perBar + 3 * beat, 5, 0.7f);
            addHit (out, b * perBar + 3 * beat + eighth, 4, 0.75f);
        }
    }
    out.trimTo (total);
    out.sortByTime();
    return out;
}

Pattern snapRecordToScale (Pattern p, const EngineSettings& st)
{
    for (auto& n : p.notes) n.row = std::clamp (snapToScale (n.row, st.key, st.scale), 0, 127);
    return p;
}

Pattern sequencePattern (const Pattern& base, int s, const EngineSettings& st, int k, int perBar, int bars)
{
    std::mt19937 rng ((uint32_t) (st.section[(size_t) s].seed * 7919 + s * 104729 + k * 31337));
    static const int melodyShift[] = { 3, -2, 4 };   // up a 4th, down a 3rd, up a 5th
    static const int bassShift[]   = { 4, 2, -3 };   // the 5th, the 3rd, the 5th below
    static const int toneShift[]   = { 1, 2, -1 };   // start on the next chord tone
    static const int chordShift[]  = { 5, 3, 4 };    // the progression on vi, IV, V
    const int i = std::clamp (k - 1, 0, 2);
    Pattern p;
    switch (s)
    {
        case MelodySection: p = shiftRows (base, s, melodyShift[i]); break;
        case BassSection:   p = shiftRows (base, s, bassShift[i]); break;
        case ChordSection:  return shiftRows (base, s, chordShift[i]);
        case DrumsSection:  return drumGroove (base, k, perBar, bars, rng);
        case RecordSection:
        {
            p = base;
            for (auto& n : p.notes) n.row = std::clamp (shiftDiatonic (n.row, melodyShift[i], st.key, st.scale), 0, 127);
            return p;
        }
        default:            p = shiftRows (base, s, toneShift[i]); break;
    }
    // pattern 3 also gets a new rhythm in its first bar, so the sequence keeps moving
    if (k == 2 && ! p.empty()) p = varyArp (p, rng, perBar, bars, bars > 1 ? 0 : -1, sectionRows (s) - 1);
    return p;
}

Pattern loopVariation (const Pattern& p, int s, const EngineSettings& st, int k, int perBar, int bars)
{
    std::mt19937 rng ((uint32_t) (st.section[(size_t) s].seed * 2654435 + s * 7717 + k * 977 + 5));
    if (p.empty()) return p;
    const int lastBar = bars > 1 ? bars - 1 : -1;   // the ending changes; a one-bar loop changes throughout
    switch (s)
    {
        case DrumsSection:  return drumFill (p, perBar, bars, rng);
        case ChordSection:  return varyChords (p, rng, perBar, bars, lastBar, kChordRows - 1, st.scale);
        case RecordSection: return snapRecordToScale (varyArp (p, rng, perBar, bars, lastBar, 127), st);
        default:            return varyArp (p, rng, perBar, bars, lastBar, sectionRows (s) - 1);
    }
}
} // namespace

void Engine::buildVariants (const EngineSettings& st, const Pattern& base, int s, SectionVariants& out)
{
    const auto& ss = st.section[(size_t) s];
    const int perBar = stepsPerBar (st.timeSig, ss.rate);
    const int bars = std::clamp (ss.bars, 1, kMaxBars);
    Pattern b = base;
    b.trimTo (perBar * bars);
    out.count = std::clamp (ss.patterns, 1, 4);
    out.varLoop = ss.varLoop;
    out.pattern[0] = b;
    for (int k = 1; k < 4; ++k)
        out.pattern[(size_t) k] = k < out.count ? sequencePattern (b, s, st, k, perBar, bars) : Pattern();
    for (int k = 0; k < 4; ++k)
        out.variation[(size_t) k] = (ss.varLoop && k < out.count) ? loopVariation (out.pattern[(size_t) k], s, st, k, perBar, bars) : Pattern();
}
} // namespace cp

namespace cp
{
Pattern generatePads (std::mt19937& rng, TimeSig ts, Rate rate, int bars)
{
    // held chord voicings: one or two chords a bar, sometimes a swell gap at the end
    Pattern p;
    const int pb = stepsPerBar (ts, rate);
    static const std::vector<std::vector<int>> voicings = { { 0, 1, 2 }, { 0, 2, 4 }, { 1, 2, 3 }, { 0, 2, 4, 6 }, { 3, 4, 5 }, { 0, 2 } };
    std::uniform_int_distribution<int> pick (0, (int) voicings.size() - 1), coin (0, 3);
    const bool split = pb >= 4 && coin (rng) == 0;
    for (int b = 0; b < bars; ++b)
    {
        const auto& v = voicings[(size_t) pick (rng)];
        const int parts = split ? 2 : 1;
        for (int k = 0; k < parts; ++k)
        {
            int start = b * pb + k * pb / parts, len = pb / parts;
            if (coin (rng) == 0 && len > 2) len -= 1;
            for (int r : v) { SeqNote n; n.start = start; n.length = std::max (1, len); n.row = r; n.velocity = 0.75f; p.notes.push_back (n); }
        }
    }
    return p;
}

static SeqNote drumHit (int st, int row, float vel) { SeqNote n; n.start = st; n.length = 1; n.row = row; n.velocity = vel; return n; }

Pattern generateDrums (std::mt19937& rng, TimeSig ts, Rate rate, int bars)
{
    // a groove: kick on 1 (+ random pushes), snare/clap on the backbeats, hats on the grid, a fill at the end
    Pattern p;
    const int pb = stepsPerBar (ts, rate);
    const int perBeat = std::max (1, pb / std::max (1, ts.num));
    std::uniform_real_distribution<float> u (0.0f, 1.0f);
    const int hatRow = u (rng) < 0.5f ? 7 : 11;
    const int backRow = u (rng) < 0.7f ? 2 : 3;
    const float kickChance = 0.15f + 0.25f * u (rng);
    const int hatEvery = perBeat >= 4 && u (rng) < 0.5f ? 2 : 1;
    for (int b = 0; b < bars; ++b)
        for (int s = 0; s < pb; ++s)
        {
            const int st = b * pb + s;
            const int beat = s / perBeat;
            const bool onBeat = s % perBeat == 0;
            if (s == 0 || (onBeat && beat == ts.num / 2 && ts.num % 2 == 0 && u (rng) < 0.6f) || (! onBeat && u (rng) < kickChance * 0.5f))
                p.notes.push_back (drumHit (st, 0, s == 0 ? 1.0f : 0.8f));
            if (onBeat && beat % 2 == 1) p.notes.push_back (drumHit (st, backRow, 0.9f));
            if (s % hatEvery == 0) p.notes.push_back (drumHit (st, hatRow, onBeat ? 0.7f : 0.5f));
            if (b == bars - 1 && s >= pb - perBeat && u (rng) < 0.6f) p.notes.push_back (drumHit (st, 4 + (int) (u (rng) * 3), 0.85f));
        }
    if (u (rng) < 0.5f) p.notes.push_back (drumHit (0, 10, 0.9f));
    return p;
}
} // namespace cp
