#pragma once
// Fantasy / orchestral / medieval preset libraries and the pattern tools used by the
// Generate, Invert and Variation buttons.
#include "Pattern.h"
#include "Theory.h"
#include <random>

namespace cp
{
struct ArpPreset
{
    const char* category;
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

struct ChordRhythm { const char* name; std::vector<std::pair<double, double>> hits; }; // (offset, length) as fraction of a chord slot

struct ChordProgression
{
    const char* category;
    const char* name;
    int scale;              // suggested scale (index into scales())
    int rhythm;             // default rhythm (index into chordRhythms())
    std::vector<int> degrees;
};

const std::vector<ChordProgression>& chordProgressions();
const std::vector<ChordRhythm>& chordRhythms();

/** One chord per bar (two per bar if the progression has more chords than `maxBars`). */
Pattern makeChordPattern (const ChordProgression& prog, const ChordRhythm& rhythm,
                          TimeSig ts, Rate rate, int& barsOut, int maxBars = 8);

Pattern generateChords (std::mt19937& rng, TimeSig ts, Rate rate, int bars);

// ---------------------------------------------------------------------------
// Bar-aware pattern tools. `selBar` = -1 works on the whole pattern, otherwise only
// notes starting in that bar are changed and every other bar is left untouched.
struct StepRange { double from, to; };
StepRange barRange (int selBar, int perBar, int bars);

/** Replaces the notes of `base` that start inside `r` with the notes of `src` that start inside `r`. */
Pattern mergeRange (const Pattern& base, const Pattern& src, StepRange r);

/** Arp "Invert": the first bar becomes the motif; other bars (or the selected bar) get random
    chord-tone inversions of it (the motif starting on the 3rd, 5th, or an octave shape). */
Pattern invertArp (const Pattern& p, std::mt19937& rng, int perBar, int bars, int selBar, int maxRow);

/** Chord "Invert": keeps the first chord and picks a random smooth-voice-leading inversion
    for every following chord (or the chords of the selected bar). */
Pattern invertChords (const Pattern& p, std::mt19937& rng, int tonic, int degreeOffset, int scale,
                      ChordType type, Voicing voicing, int globalInversion,
                      int perBar, int bars, int selBar);

/** "Vary": a related but different sequence (neighbour tones, passing notes, splits, ties,
    chord substitutions by third relation, passing chords). Always changes something. */
Pattern varyArp (const Pattern& p, std::mt19937& rng, int perBar, int bars, int selBar, int maxRow);
Pattern varyChords (const Pattern& p, std::mt19937& rng, int perBar, int bars, int selBar, int maxRow, int scale = 0);
} // namespace cp
