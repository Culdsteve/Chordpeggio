#pragma once
// Music theory helpers: scales, note names, chord construction and naming.
#include <string>
#include <vector>
#include <array>

namespace cp
{
struct ScaleDef
{
    const char* name;
    std::vector<int> intervals; // semitones from root, ascending, within an octave
};

const std::vector<ScaleDef>& scales();
std::vector<std::string> scaleNames();

std::string noteName (int midiNote, bool withOctave = true); // 60 -> "C4"
std::string pitchClassName (int pc);                          // 0 -> "C"
const std::array<const char*, 12>& keyNames();

/** Snap a MIDI note to the nearest note of the scale (ties resolve downward). */
int snapToScale (int note, int keyRoot, int scaleIndex);

/** MIDI note for scale degree `degree` (can be negative or > size) above `tonic`. */
int degreeToNote (int tonic, int scaleIndex, int degree);

enum class ChordType { Triad, Seventh, Ninth, Sixth, Sus2, Sus4, Add9, Power, Eleventh, NumTypes };
enum class Voicing { Close, Open, Wide, NumVoicings };

std::vector<std::string> chordTypeNames();
std::vector<std::string> voicingNames();

/** Builds the diatonic chord on `degree` of the scale rooted at `tonic`. */
std::vector<int> buildChord (int tonic, int scaleIndex, int degree, ChordType type,
                             int inversion, Voicing voicing);

/** Name of the diatonic chord, e.g. "Am7". */
std::string chordName (int tonic, int scaleIndex, int degree, ChordType type);

/** Roman numeral for a degree (0 -> "I"). Case follows the triad quality. */
std::string romanNumeral (int scaleIndex, int degree);
} // namespace cp
