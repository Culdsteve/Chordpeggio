#pragma once
#include "Pattern.h"
#include <random>

namespace cp
{
struct ArpPreset
{
    const char* name;
    Rate rate;
    const char* steps; // tokens: "3" row, "0+2" stacked rows, "." rest, "-" tie previous
};

const std::vector<ArpPreset>& arpPresets();
std::vector<std::string> arpPresetNames();

/** Builds a pattern from a preset, repeated to fill `bars`. */
Pattern makeArpPattern (const ArpPreset& p, TimeSig ts, int bars);

/** Random but musical arpeggio filling bars at the given rate. */
Pattern generateArp (std::mt19937& rng, TimeSig ts, Rate rate, int bars);

struct ChordProgression { const char* name; std::vector<int> degrees; };
struct ChordRhythm      { const char* name; std::vector<std::pair<double, double>> hits; }; // (offset, length) as fraction of a chord slot

const std::vector<ChordProgression>& chordProgressions();
const std::vector<ChordRhythm>& chordRhythms();

/** One chord per bar (two per bar if the progression has more chords than `maxBars`). */
Pattern makeChordPattern (const ChordProgression& prog, const ChordRhythm& rhythm,
                          TimeSig ts, Rate rate, int& barsOut, int maxBars = 8);

Pattern generateChords (std::mt19937& rng, TimeSig ts, Rate rate, int bars);
} // namespace cp
