#include "Presets.h"
#include <sstream>
#include <algorithm>
#include <cmath>

namespace cp
{
const std::vector<ArpPreset>& arpPresets()
{
    using R = Rate;
    static const std::vector<ArpPreset> p = {
        { "Up",               R::Sixteenth, "0 1 2 3 4 5 6 7 0 1 2 3 4 5 6 7" },
        { "Down",             R::Sixteenth, "7 6 5 4 3 2 1 0 7 6 5 4 3 2 1 0" },
        { "Up-Down",          R::Sixteenth, "0 1 2 3 4 5 6 7 8 7 6 5 4 3 2 1" },
        { "Down-Up",          R::Sixteenth, "8 7 6 5 4 3 2 1 0 1 2 3 4 5 6 7" },
        { "Up-Down Incl",     R::Sixteenth, "0 1 2 3 4 5 5 4 3 2 1 0 0 1 2 3" },
        { "Converge",         R::Sixteenth, "0 7 1 6 2 5 3 4 0 7 1 6 2 5 3 4" },
        { "Diverge",          R::Sixteenth, "3 4 2 5 1 6 0 7 3 4 2 5 1 6 0 7" },
        { "Cascade",          R::Sixteenth, "0 1 2 1 2 3 2 3 4 3 4 5 4 5 6 5" },
        { "Fantasy",          R::Sixteenth, "0 2 4 7 5 3 1 4 2 5 7 9 7 5 3 2" },
        { "Pinky Up",         R::Sixteenth, "0 5 1 5 2 5 3 5 4 5 3 5 2 5 1 5" },
        { "Thumb Up",         R::Sixteenth, "0 1 0 2 0 3 0 4 0 5 0 4 0 3 0 2" },
        { "Alberti",          R::Sixteenth, "0 2 1 2 0 2 1 2 0 2 1 2 0 2 1 2" },
        { "Broken Chord",     R::Sixteenth, "0 2 1 3 2 4 3 5 4 6 5 7 6 8 7 9" },
        { "Waterfall",        R::Sixteenth, "9 8 7 6 8 7 6 5 7 6 5 4 6 5 4 3" },
        { "Spiral",           R::Sixteenth, "0 3 1 4 2 5 3 6 4 7 5 8 6 9 7 10" },
        { "Harp",             R::SixteenthT, "0 1 2 3 4 5 6 7 8 9 10 11 11 10 9 8 7 6 5 4 3 2 1 0" },
        { "Trance Gate",      R::Sixteenth, "0+1+2 0+1+2 . 0+1+2 0+1+2 . 0+1+2 . 0+1+2 0+1+2 . 0+1+2 0+1+2 . 0+1+2 ." },
        { "Gallop",           R::Sixteenth, "0 - 1 2 3 - 1 2 4 - 2 3 5 - 3 4" },
        { "Ripple",           R::Sixteenth, "0 1 0 2 1 3 2 4 3 5 4 6 5 7 6 8" },
        { "Mountain",         R::Sixteenth, "0 1 2 3 4 5 6 7 7 6 5 4 3 2 1 0" },
        { "Octave Bounce",    R::Sixteenth, "0 3 0 3 1 4 1 4 2 5 2 5 1 4 1 4" },
        { "Pedal Tone",       R::Sixteenth, "0 4 0 5 0 6 0 5 0 4 0 3 0 4 0 2" },
        { "Rolling 8ths",     R::Eighth,    "0 1 2 1 0 1 2 1" },
        { "Trill",            R::Sixteenth, "0 1 0 1 0 1 0 1 2 3 2 3 2 3 2 3" },
        { "Skip",             R::Sixteenth, "0 2 4 6 1 3 5 7 0 2 4 6 1 3 5 7" },
        { "Stairs",           R::Sixteenth, "0 0 1 1 2 2 3 3 4 4 5 5 6 6 7 7" },
        { "Echo",             R::Sixteenth, "0 . . 0 2 . . 2 4 . . 4 3 . . 3" },
        { "Syncopated",       R::Sixteenth, "0 . . 1 . . 2 . . 3 . . 2 . 1 ." },
        { "Chord Stabs",      R::Sixteenth, "0+1+2 . . 0+1+2 . . 0+1+2 . . . 0+1+2 . 0+1+2 . . ." },
        { "Strum",            R::ThirtySecond, "0 1 2 3 4 5 - - - - - - . . . . 0 1 2 3 4 5 - - - - . . 2 3 4 5" },
        { "Chord Pulse",      R::Eighth,    "0+1+2 . 0+1+2 . 0+1+2 . 0+1+2 0+1+2" },
        { "Pendulum",         R::Sixteenth, "0 4 1 5 2 6 3 7 3 6 2 5 1 4 0 3" },
        { "Zigzag",           R::Sixteenth, "0 2 1 3 2 4 3 5 4 6 5 4 3 2 1 0" },
        { "Triplet Roll",     R::SixteenthT, "0 1 2 0 1 2 1 2 3 1 2 3 2 3 4 2 3 4 3 4 5 3 4 5" },
        { "Arcade",           R::ThirtySecond, "0 1 2 3 4 5 0 1 2 3 4 5 0 1 2 3 4 5 0 1 2 3 4 5 6 5 4 3 2 1 0 1" },
        { "Dreamy",           R::Eighth,    "0 2 4 5 4 2 1 3 0 2 4 6 5 4 2 1" },
        { "Bassline",         R::Sixteenth, "0 . 0 3 . 0 . 3 0 . 0 3 . 1 2 ." },
        { "Offbeat",          R::Sixteenth, ". 0 . 1 . 2 . 1 . 0 . 1 . 2 . 3" },
        { "Clockwork",        R::Sixteenth, "0 2 1 2 0 2 1 2 3 2 1 2 3 2 1 2" },
        { "Sparkle",          R::Sixteenth, "6 . 5 . 7 . 4 . 8 . 3 . 7 . 5 ." },
        { "Climb",            R::Sixteenth, "0 1 2 - 1 2 3 - 2 3 4 - 3 4 5 -" },
        { "Bounce",           R::Sixteenth, "0 . 2 . 1 . 3 . 0 . 4 . 1 . 5 ." },
        { "Ladder",           R::Sixteenth, "0 3 1 4 2 5 3 6 4 7 3 6 2 5 1 4" },
        { "Quarter Walk",     R::Quarter,   "0 1 2 3" },
        { "Slow Arp",         R::Eighth,    "0 1 2 3 4 3 2 1" },
    };
    return p;
}

std::vector<std::string> arpPresetNames()
{
    std::vector<std::string> n;
    for (auto& p : arpPresets()) n.push_back (p.name);
    return n;
}

Pattern makeArpPattern (const ArpPreset& p, TimeSig ts, int bars)
{
    std::vector<std::string> tokens;
    { std::istringstream is (p.steps); std::string t; while (is >> t) tokens.push_back (t); }

    const int total = stepsPerBar (ts, p.rate) * std::max (1, bars);
    Pattern pat;
    std::vector<size_t> lastAdded;
    for (int s = 0; s < total; ++s)
    {
        auto& tok = tokens[(size_t) s % tokens.size()];
        if (tok == ".") { lastAdded.clear(); continue; }
        if (tok == "-")
        {
            for (auto i : lastAdded) pat.notes[i].length += 1;
            continue;
        }
        lastAdded.clear();
        std::istringstream rs (tok); std::string r;
        while (std::getline (rs, r, '+'))
        {
            SeqNote n; n.start = s; n.length = 1; n.row = std::stoi (r);
            n.velocity = (s % 4 == 0) ? 0.9f : 0.75f;
            lastAdded.push_back (pat.notes.size());
            pat.notes.push_back (n);
        }
    }
    pat.sortByTime();
    return pat;
}

Pattern generateArp (std::mt19937& rng, TimeSig ts, Rate rate, int bars)
{
    std::uniform_real_distribution<float> u (0.f, 1.f);
    const int perBar = stepsPerBar (ts, rate);
    const int phrase = perBar;              // generate one bar, vary repeats
    Pattern base;
    int row = (int) (u (rng) * 3);
    int lastStart = -1;
    for (int s = 0; s < phrase; ++s)
    {
        float r = u (rng);
        bool strong = (s % 4 == 0);
        if (! strong && r < 0.14f) continue;                           // rest
        if (! strong && r < 0.24f && lastStart >= 0)                   // tie
        {
            for (auto& n : base.notes) if ((int) n.start == lastStart) n.length += 1;
            continue;
        }
        static const int moves[] = { -2, -1, -1, 1, 1, 1, 2, 2, 3, -3 };
        row += moves[(size_t) (u (rng) * 10) % 10];
        if (row < 0) row = -row;
        if (row > 9) row = 18 - row;
        SeqNote n; n.start = s; n.row = row; n.length = 1;
        n.velocity = strong ? 0.95f : 0.6f + 0.25f * u (rng);
        base.notes.push_back (n);
        if (u (rng) < 0.08f)
        {
            SeqNote d = n; d.row = row + 2; base.notes.push_back (d);
        }
        lastStart = s;
    }

    Pattern out;
    for (int b = 0; b < std::max (1, bars); ++b)
    {
        int shift = (b % 2 == 1 && u (rng) < 0.5f) ? 1 : 0;   // variation on odd bars
        for (auto n : base.notes)
        {
            n.start += b * perBar;
            n.row = std::max (0, n.row + shift);
            out.notes.push_back (n);
        }
    }
    out.sortByTime();
    return out;
}

const std::vector<ChordProgression>& chordProgressions()
{
    static const std::vector<ChordProgression> p = {
        { "Pop I-V-vi-IV",      { 0, 4, 5, 3 } },
        { "Sad vi-IV-I-V",      { 5, 3, 0, 4 } },
        { "50s I-vi-IV-V",      { 0, 5, 3, 4 } },
        { "Jazz ii-V-I",        { 1, 4, 0, 0 } },
        { "Royal Road IV-V-iii-vi", { 3, 4, 2, 5 } },
        { "Pachelbel",          { 0, 4, 5, 2, 3, 0, 3, 4 } },
        { "Andalusian i-VII-VI-V", { 0, 6, 5, 4 } },
        { "Epic i-VI-III-VII",  { 0, 5, 2, 6 } },
        { "Circle vi-ii-V-I",   { 5, 1, 4, 0 } },
        { "Blues 8-Bar",        { 0, 3, 0, 0, 3, 3, 0, 4 } },
        { "Vamp I-IV",          { 0, 3, 0, 3 } },
        { "Rising I-ii-iii-IV", { 0, 1, 2, 3 } },
        { "Falling vi-V-IV-iii",{ 5, 4, 3, 2 } },
        { "Lament i-iv-v-i",    { 0, 3, 4, 0 } },
        { "Dark i-VI-iv-v",     { 0, 5, 3, 4 } },
        { "Anthem IV-I-V-vi",   { 3, 0, 4, 5 } },
        { "Dreamy I-iii-vi-IV", { 0, 2, 5, 3 } },
        { "Single Chord",       { 0 } },
    };
    return p;
}

const std::vector<ChordRhythm>& chordRhythms()
{
    static const std::vector<ChordRhythm> r = {
        { "Whole",      { { 0.0, 1.0 } } },
        { "Half",       { { 0.0, 0.5 }, { 0.5, 0.5 } } },
        { "Quarters",   { { 0.0, 0.2 }, { 0.25, 0.2 }, { 0.5, 0.2 }, { 0.75, 0.2 } } },
        { "Stabs",      { { 0.0, 0.125 }, { 0.375, 0.125 }, { 0.75, 0.125 } } },
        { "Offbeat",    { { 0.125, 0.125 }, { 0.375, 0.125 }, { 0.625, 0.125 }, { 0.875, 0.125 } } },
        { "Charleston", { { 0.0, 0.25 }, { 0.375, 0.25 } } },
        { "Push",       { { 0.0, 0.5 }, { 0.875, 0.125 } } },
        { "Pulse 8ths", { { 0, .0625 }, { .125, .0625 }, { .25, .0625 }, { .375, .0625 }, { .5, .0625 }, { .625, .0625 }, { .75, .0625 }, { .875, .0625 } } },
    };
    return r;
}

Pattern makeChordPattern (const ChordProgression& prog, const ChordRhythm& rhythm,
                          TimeSig ts, Rate rate, int& barsOut, int maxBars)
{
    const int perBar = stepsPerBar (ts, rate);
    const int count = (int) prog.degrees.size();
    const double barsPerChord = count > maxBars ? 0.5 : 1.0;
    barsOut = std::max (1, std::min (maxBars, (int) std::ceil (count * barsPerChord)));
    const double slot = perBar * barsPerChord;

    Pattern p;
    for (int i = 0; i < count; ++i)
    {
        for (auto [off, len] : rhythm.hits)
        {
            SeqNote n;
            n.start = std::floor (i * slot + off * slot + 1e-6);
            n.length = std::max (1.0, std::round (len * slot));
            n.row = prog.degrees[(size_t) i];
            n.velocity = off == 0.0 ? 0.9f : 0.75f;
            if (n.start < barsOut * perBar) p.notes.push_back (n);
        }
    }
    p.sortByTime();
    return p;
}

Pattern generateChords (std::mt19937& rng, TimeSig ts, Rate rate, int bars)
{
    // Simple functional-harmony walk: tonic -> predominant -> dominant -> tonic
    static const std::vector<std::vector<int>> next = {
        /*I*/ { 3, 4, 5, 1, 2 }, /*ii*/ { 4, 6, 3 }, /*iii*/ { 5, 3, 1 }, /*IV*/ { 4, 0, 1, 5 },
        /*V*/ { 0, 5, 3 }, /*vi*/ { 3, 1, 4, 2 }, /*vii*/ { 0, 2 } };
    std::uniform_int_distribution<int> any (0, 1000);
    ChordProgression prog { "Generated", {} };
    int d = any (rng) % 3 == 0 ? 5 : 0;
    for (int i = 0; i < std::clamp (bars, 1, 8); ++i)
    {
        prog.degrees.push_back (d);
        auto& opts = next[(size_t) d];
        d = opts[(size_t) any (rng) % opts.size()];
    }
    auto& rh = chordRhythms()[(size_t) any (rng) % chordRhythms().size()];
    int b = 0;
    return makeChordPattern (prog, rh, ts, rate, b, 8);
}
} // namespace cp
