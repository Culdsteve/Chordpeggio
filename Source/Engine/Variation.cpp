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
        case CounterSection: return 7;
        case ArpSection: return 3;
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
    if (k == 1 || k == 4)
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
    // patterns 2-4: up a 4th, down a 3rd, up a 5th; v12 patterns 5-6: up a 2nd, then home (an ending)
    static const int melodyShift[] = { 3, -2, 4, 1, 0 };
    static const int bassShift[]   = { 4, 2, -3, 3, 0 };   // the 5th, the 3rd, the 5th below, the 4th, home
    static const int toneShift[]   = { 1, 2, -1, -2, 0 };  // start on another chord tone
    static const int counterShift[] = { -2, 2, 3, -1, 0 }; // a 3rd under, a 3rd over, a 4th over, a 2nd under, home
    static const int chordShift[]  = { 5, 3, 4, 1, 0 };    // the progression on vi, IV, V, ii, I
    const int i = std::clamp (k - 1, 0, kMaxPatterns - 2);
    Pattern p;
    switch (s)
    {
        case MelodySection: p = shiftRows (base, s, melodyShift[i]); break;
        case BassSection:   p = shiftRows (base, s, bassShift[i]); break;
        case CounterSection: p = shiftRows (base, s, counterShift[i]); break;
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
    if ((k == 2 || k == 4) && ! p.empty()) p = varyArp (p, rng, perBar, bars, bars > 1 ? 0 : -1, sectionRows (s) - 1);
    return p;
}

/** Drums variation 2: ghost snares and pushed kicks, open hat into the next loop. */
Pattern drumGhosts (const Pattern& p, int perBar, int bars, std::mt19937& rng)
{
    Pattern out = p;
    const int total = perBar * bars;
    std::uniform_int_distribution<int> pick (0, std::max (0, total - 1));
    for (int i = 0; i < bars * 3; ++i)
    {
        int st = pick (rng);
        if (st % 2 == 1) addHit (out, st, 2, 0.32f);   // ghost notes on the off-steps
    }
    for (int i = 0; i < bars; ++i) addHit (out, pick (rng), 0, 0.72f);
    for (auto& n : out.notes) if (n.row == 7 && n.start >= total - 1 - 1e-9) n.row = 8;
    addHit (out, total - 1, 8, 0.6f);
    out.sortByTime();
    return out;
}

Pattern loopVariation (const Pattern& p, int s, const EngineSettings& st, int k, int vi, int perBar, int bars)
{
    std::mt19937 rng ((uint32_t) (st.section[(size_t) s].seed * 2654435 + s * 7717 + k * 977 + vi * 131071 + 5));
    if (p.empty()) return p;
    // variation 1 changes the ending, variation 2 the middle, variation 3 the ending again (bigger)
    int selBar = bars > 1 ? bars - 1 : -1;
    if (vi == 1 && bars > 2) selBar = bars / 2 - 1;
    if (vi == 1 && bars == 2) selBar = 0;
    switch (s)
    {
        case DrumsSection:  return vi == 1 ? drumGhosts (p, perBar, bars, rng) : drumFill (p, perBar, bars, rng);
        case ChordSection:  return varyChords (p, rng, perBar, bars, selBar, kChordRows - 1, st.scale);
        case RecordSection: return snapRecordToScale (varyArp (p, rng, perBar, bars, selBar, 127), st);
        default:
        {
            Pattern v = varyArp (p, rng, perBar, bars, selBar, sectionRows (s) - 1);
            if (vi == 2) v = varyArp (v, rng, perBar, bars, selBar, sectionRows (s) - 1);
            return v;
        }
    }
}
} // namespace

void Engine::buildVariants (const EngineSettings& st, const Pattern& base, int s, SectionVariants& out,
                            const std::array<const Pattern*, kMaxPatterns - 1>& user)
{
    const auto& ss = st.section[(size_t) s];
    const int perBar = stepsPerBar (st.timeSig, ss.rate);
    const int bars = std::clamp (ss.bars, 1, kMaxBars);
    Pattern b = base;
    b.trimTo (perBar * bars);
    out.count = ss.patternCount();
    for (int k = 0; k < kMaxPatterns; ++k) out.var[(size_t) k] = ss.varOn (k);
    out.varLoop = ss.anyVar();
    out.pattern[0] = b;
    for (int k = 1; k < kMaxPatterns; ++k)
    {
        if (k >= out.count) { out.pattern[(size_t) k] = Pattern(); continue; }
        if (user[(size_t) k - 1] != nullptr) { out.pattern[(size_t) k] = *user[(size_t) k - 1]; out.pattern[(size_t) k].trimTo (perBar * bars); }
        else out.pattern[(size_t) k] = sequencePattern (b, s, st, k, perBar, bars);   // made from pattern 1
    }
    for (int k = 0; k < kMaxPatterns; ++k)
        for (int vi = 0; vi < kVariations; ++vi)
            out.variation[(size_t) k][(size_t) vi] = (out.var[(size_t) k] && k < out.count)
                ? loopVariation (out.pattern[(size_t) k], s, st, k, vi, perBar, bars) : Pattern();
}
} // namespace cp

namespace cp
{
void shapePhrase (Pattern& p, std::mt19937& rng, TimeSig ts, Rate rate, int bars, PhraseKind kind)
{
    std::uniform_real_distribution<float> u (0.0f, 1.0f);
    const int perBar = stepsPerBar (ts, rate);
    bars = std::clamp (bars, 1, kMaxBars);
    const double total = (double) perBar * bars;
    const int beat = std::max (1, perBar / std::max (1, ts.num));
    const int maxBeats = std::max (1, std::min (2, ts.num - 1));
    auto someBeats = [&] { return beat * (1 + (int) (u (rng) * (float) maxBeats * 0.999f)); };

    // odds per kind: { late start, enter in bar 2, early end, empty last bar }
    float late = 0, bar2 = 0, early = 0, lastEmpty = 0;
    switch (kind)
    {
        case PhraseKind::Line:   late = 0.30f; bar2 = 0.15f; early = 0.35f; lastEmpty = 0.20f; break;
        case PhraseKind::Bass:   late = 0.25f; bar2 = 0.0f;  early = 0.35f; lastEmpty = 0.0f;  break;
        case PhraseKind::Arp:    late = 0.25f; bar2 = 0.10f; early = 0.30f; lastEmpty = 0.12f; break;
        case PhraseKind::Chords: late = 0.0f;  bar2 = 0.0f;  early = 0.35f; lastEmpty = 0.0f;  break;
        case PhraseKind::Drums:  late = 0.0f;  bar2 = 0.0f;  early = 0.30f; lastEmpty = 0.0f;  break;
    }

    double from = 0, to = total;
    float r = u (rng);
    if (r < bar2 && bars >= 2)              from = perBar + (u (rng) < 0.4f ? beat : 0);   // enters in bar 2
    else if (r < bar2 + late)               from = std::min (someBeats(), perBar / 2 > 0 ? perBar - beat : beat);
    r = u (rng);
    if (r < lastEmpty && bars >= 3)         to = total - perBar;                           // last bar rests
    else if (r < lastEmpty + early)         to = total - someBeats();                      // stops a beat or two early
    if (kind == PhraseKind::Chords && to < total) to = std::max (total - perBar * 0.5, to); // the last chord is cut short
    if (to - from < beat * 2) return;

    Pattern out;
    for (auto n : p.notes)
    {
        if (n.start < from - 1e-9 || n.start >= to - 1e-9)
        {
            // drums keep the crash / kick on the very first step, whatever else happens
            if (kind == PhraseKind::Drums && n.start < 1e-9) out.notes.push_back (n);
            if (kind == PhraseKind::Drums && n.start >= to - 1e-9 && n.row == 10) out.notes.push_back (n);   // a last crash rings out
            continue;
        }
        n.length = std::min (n.length, to - n.start);
        out.notes.push_back (n);
    }
    if (out.notes.size() < 2) return;
    out.sortByTime();
    // an early stop ends on a held note rather than a clipped blip (melody, counter, bass)
    if (to < total && (kind == PhraseKind::Line || kind == PhraseKind::Bass))
    {
        auto& last = out.notes.back();
        last.length = std::max (last.length, std::min ((double) beat, to - last.start));
    }
    p = out;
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
    { Pattern shaped = p; shapePhrase (shaped, rng, ts, rate, bars, PhraseKind::Drums); return shaped; }
}
} // namespace cp
