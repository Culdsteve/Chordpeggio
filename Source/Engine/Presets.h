#pragma once
// Fantasy / orchestral / medieval preset libraries and the pattern tools used by the
// Generate, Invert and Variation buttons.
#include "Pattern.h"
#include "Theory.h"
#include <random>
#include <string>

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

/** Drums (rows = kit pieces) use the same step format. v7: also holds the old "Battle Drums" and
    "Percussion" arp and bass presets, converted to kit pieces. */
const std::vector<ArpPreset>& drumPresets();

/** v7: the old drum-style arp / bass presets taken out of those lists (drumPresets converts them). */
struct MovedDrumLine { std::string category, name; Rate rate; std::string steps; bool fromBass; };
std::vector<MovedDrumLine>& movedDrumLines();
template <typename T> void movedToDrums (std::vector<T>& v, bool fromBass)
{
    std::vector<T> keep;
    for (auto& x : v)
    {
        std::string c = x.category;
        if (c == "Battle Drums" || c == "Percussion") movedDrumLines().push_back ({ c, x.name, x.rate, x.steps, fromBass });
        else keep.push_back (x);
    }
    v = keep;
}
/** Bars a step preset spans at its rate (1..kMaxBars). */
int presetBars (const ArpPreset& p, TimeSig ts);

/** Builds a pattern from a preset, repeated to fill `bars`. */
Pattern makeArpPattern (const ArpPreset& p, TimeSig ts, int bars);

/** A random drum groove (rows = kit pieces). */
/** v8: generated phrases don't always fill the loop from the first step of bar 1 to the end of the
    last bar. Each kind sometimes enters late (a beat or two in, or in bar 2) and sometimes stops
    early (a beat or two before the end, or with the last bar left empty). Never leaves fewer than
    two notes; chords and drums keep their downbeat. */
enum class PhraseKind { Line, Bass, Arp, Chords, Drums };
void shapePhrase (Pattern& p, std::mt19937& rng, TimeSig ts, Rate rate, int bars, PhraseKind kind);

Pattern generateDrums (std::mt19937& rng, TimeSig ts, Rate rate, int bars);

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
// Melody and Bass libraries. Steps are scale degrees: Melody degrees count from the tonic
// (0 = tonic, 4 = fifth, 7 = octave, negatives go below), Bass degrees count from the root of
// the chord that is playing (0 = root, 4 = fifth, 7 = octave, -3 = fifth below).
// Tokens: a number, "a+b" for two notes at once, "_" extends the previous note, "." rest.
struct LinePreset
{
    const char* category;
    const char* name;
    Rate rate;
    const char* steps;
};

const std::vector<LinePreset>& melodyPresets();
const std::vector<LinePreset>& bassPresets();
/** v7 Counter melodies: scale degrees from the tonic like Melody, played an octave lower. */
const std::vector<LinePreset>& counterPresets();

/** Number of bars a line preset spans at its rate (1..8). */
int linePresetBars (const LinePreset& p, TimeSig ts);
/** Builds a Melody (rowOffset = kMelodyRowOffset) or Bass (kBassRowOffset) pattern, repeating the
    steps to fill `bars`. */
Pattern makeLinePattern (const LinePreset& p, TimeSig ts, int bars, int rowOffset, int numRows);

/** Random but singable melody: stepwise motion, leaps that resolve, phrase ending on a chord tone. */
Pattern generateMelody (std::mt19937& rng, TimeSig ts, Rate rate, int bars);
/** Random bass line: roots on the downbeats with fifths, octaves and passing notes. */
Pattern generateBass (std::mt19937& rng, TimeSig ts, Rate rate, int bars);
/** Random counter melody: longer notes, contrary motion, moves where a tune would hold. */
Pattern generateCounter (std::mt19937& rng, TimeSig ts, Rate rate, int bars);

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
