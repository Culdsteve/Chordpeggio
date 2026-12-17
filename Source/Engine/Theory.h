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
/** Note name spelled for the key/scale, e.g. 70 in D minor -> "Bb4" (sharps outside the scale). */
std::string noteNameInKey (int midiNote, int key, int scaleIndex);
const std::array<const char*, 12>& keyNames();

/** Snap a MIDI note to the nearest note of the scale (ties resolve downward). */
int snapToScale (int note, int keyRoot, int scaleIndex);

/** MIDI note for scale degree `degree` (can be negative or > size) above `tonic`. */
int degreeToNote (int tonic, int scaleIndex, int degree);

enum class ChordType { Triad, Seventh, Ninth, Sus2, Sus4, Add9, Power, EpicFifths, Quartal, Octaves, NumTypes };
enum class Voicing { Close, Open, Wide, Orchestral, NumVoicings };

std::vector<std::string> chordTypeNames();
std::vector<std::string> voicingNames();

/** Builds the diatonic chord on `degree` of the scale rooted at `tonic`. */
std::vector<int> buildChord (int tonic, int scaleIndex, int degree, ChordType type,
                             int inversion, Voicing voicing);

/** Name of the diatonic chord, e.g. "Am7". With an inversion/voicing, adds the bass ("Am/C"). */
std::string chordName (int tonic, int scaleIndex, int degree, ChordType type);
std::string chordNameWithBass (int tonic, int scaleIndex, int degree, ChordType type, int inversion, Voicing voicing);

/** Roman numeral for a degree (0 -> "I"). Case follows the triad quality. */
std::string romanNumeral (int scaleIndex, int degree);
} // namespace cp
