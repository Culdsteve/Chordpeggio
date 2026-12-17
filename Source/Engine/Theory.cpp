#include "Theory.h"
#include <algorithm>
#include <cmath>

namespace cp
{
const std::vector<ScaleDef>& scales()
{
    static const std::vector<ScaleDef> s = {
        { "Major",            { 0, 2, 4, 5, 7, 9, 11 } },
        { "Natural Minor",    { 0, 2, 3, 5, 7, 8, 10 } },
        { "Harmonic Minor",   { 0, 2, 3, 5, 7, 8, 11 } },
        { "Melodic Minor",    { 0, 2, 3, 5, 7, 9, 11 } },
        { "Dorian",           { 0, 2, 3, 5, 7, 9, 10 } },
        { "Phrygian",         { 0, 1, 3, 5, 7, 8, 10 } },
        { "Lydian",           { 0, 2, 4, 6, 7, 9, 11 } },
        { "Mixolydian",       { 0, 2, 4, 5, 7, 9, 10 } },
        { "Locrian",          { 0, 1, 3, 5, 6, 8, 10 } },
        { "Major Pentatonic", { 0, 2, 4, 7, 9 } },
        { "Minor Pentatonic", { 0, 3, 5, 7, 10 } },
        { "Blues",            { 0, 3, 5, 6, 7, 10 } },
        { "Hungarian Minor",  { 0, 2, 3, 6, 7, 8, 11 } },
        { "Phrygian Dominant",{ 0, 1, 4, 5, 7, 8, 10 } },
        { "Whole Tone",       { 0, 2, 4, 6, 8, 10 } },
        { "Japanese (In)",    { 0, 1, 5, 7, 8 } },
        { "Chromatic",        { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 } },
    };
    return s;
}

std::vector<std::string> scaleNames()
{
    std::vector<std::string> n;
    for (auto& s : scales()) n.push_back (s.name);
    return n;
}

const std::array<const char*, 12>& keyNames()
{
    static const std::array<const char*, 12> k { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    return k;
}

std::string pitchClassName (int pc) { return keyNames()[(size_t) (((pc % 12) + 12) % 12)]; }

std::string noteName (int midiNote, bool withOctave)
{
    auto s = pitchClassName (midiNote);
    if (withOctave)
        s += std::to_string ((int) std::floor (midiNote / 12.0) - 1);
    return s;
}

static const ScaleDef& getScale (int index)
{
    auto& s = scales();
    return s[(size_t) std::clamp (index, 0, (int) s.size() - 1)];
}

int snapToScale (int note, int keyRoot, int scaleIndex)
{
    auto& sc = getScale (scaleIndex).intervals;
    for (int dist = 0; dist < 12; ++dist)
    {
        for (int sign : { -1, 1 })
        {
            int cand = note + sign * dist;
            int pc = ((cand - keyRoot) % 12 + 12) % 12;
            if (std::find (sc.begin(), sc.end(), pc) != sc.end())
                return std::clamp (cand, 0, 127);
        }
    }
    return note;
}

int degreeToNote (int tonic, int scaleIndex, int degree)
{
    auto& sc = getScale (scaleIndex).intervals;
    int n = (int) sc.size();
    int oct = (int) std::floor ((double) degree / n);
    int idx = degree - oct * n;
    return tonic + oct * 12 + sc[(size_t) idx];
}

std::vector<std::string> chordTypeNames()
{
    return { "Triad", "7th", "9th", "6th", "Sus2", "Sus4", "Add9", "Power", "11th" };
}

std::vector<std::string> voicingNames() { return { "Close", "Open", "Wide" }; }

std::vector<int> buildChord (int tonic, int scaleIndex, int degree, ChordType type,
                             int inversion, Voicing voicing)
{
    auto d = [&] (int k) { return degreeToNote (tonic, scaleIndex, degree + k); };
    int root = d (0);
    std::vector<int> notes;
    switch (type)
    {
        case ChordType::Triad:    notes = { d (0), d (2), d (4) }; break;
        case ChordType::Seventh:  notes = { d (0), d (2), d (4), d (6) }; break;
        case ChordType::Ninth:    notes = { d (0), d (2), d (4), d (6), d (8) }; break;
        case ChordType::Sixth:    notes = { d (0), d (2), d (4), d (5) }; break;
        case ChordType::Sus2:     notes = { d (0), d (1), d (4) }; break;
        case ChordType::Sus4:     notes = { d (0), d (3), d (4) }; break;
        case ChordType::Add9:     notes = { d (0), d (2), d (4), d (8) }; break;
        case ChordType::Power:    notes = { root, root + 7, root + 12 }; break;
        case ChordType::Eleventh: notes = { d (0), d (2), d (4), d (6), d (10) }; break;
        default:                  notes = { d (0), d (2), d (4) }; break;
    }
    // remove duplicates (small scales like pentatonics can collide)
    std::sort (notes.begin(), notes.end());
    notes.erase (std::unique (notes.begin(), notes.end()), notes.end());

    for (int i = 0; i < inversion && ! notes.empty(); ++i)
    {
        int lowest = notes.front();
        notes.erase (notes.begin());
        notes.push_back (lowest + 12);
    }

    if (voicing == Voicing::Open && notes.size() >= 3)
        notes[1] -= 12;                                 // drop-2 style: second voice down an octave
    else if (voicing == Voicing::Wide && notes.size() >= 3)
        for (size_t i = 1; i < notes.size(); i += 2) notes[i] += 12;

    std::sort (notes.begin(), notes.end());
    for (auto& n : notes) n = std::clamp (n, 0, 127);
    return notes;
}

static std::string qualitySuffix (const std::vector<int>& iv)
{
    auto has = [&] (int s) { return std::find (iv.begin(), iv.end(), s) != iv.end(); };
    bool m3 = has (3), M3 = has (4), p5 = has (7), d5 = has (6), a5 = has (8);
    bool m7 = has (10), M7 = has (11), d7 = has (9);
    std::string triad;
    if (M3 && a5 && ! p5) triad = "aug";
    else if (m3 && d5 && ! p5) triad = "dim";
    else if (m3) triad = "m";
    else if (M3) triad = "";
    else if (has (2)) triad = "sus2";
    else if (has (5)) triad = "sus4";
    else triad = "5";

    if (iv.size() <= 3) return triad;
    if (triad == "dim" && d7) return "dim7";
    if (triad == "dim" && m7) return "m7b5";
    if (triad == "m" && M7) return "mMaj7";
    if (triad == "m" && m7) return "m7";
    if (triad == "" && M7) return "maj7";
    if (triad == "" && m7) return "7";
    return triad;
}

std::string chordName (int tonic, int scaleIndex, int degree, ChordType type)
{
    auto d = [&] (int k) { return degreeToNote (tonic, scaleIndex, degree + k); };
    int root = d (0);
    std::vector<int> iv;
    auto rel = [&] (int n) { iv.push_back (((n - root) % 12 + 12) % 12); };

    switch (type)
    {
        case ChordType::Power: return pitchClassName (root) + "5";
        case ChordType::Sus2:  return pitchClassName (root) + "sus2";
        case ChordType::Sus4:  return pitchClassName (root) + "sus4";
        default: break;
    }
    rel (d (0)); rel (d (2)); rel (d (4));
    std::string base;
    if (type == ChordType::Seventh || type == ChordType::Ninth || type == ChordType::Eleventh)
        rel (d (6));
    base = pitchClassName (root) + qualitySuffix (iv);
    if (type == ChordType::Ninth)    base += "(9)";
    if (type == ChordType::Eleventh) base += "(11)";
    if (type == ChordType::Add9)     base += "add9";
    if (type == ChordType::Sixth)    base += "6";
    return base;
}

std::string romanNumeral (int scaleIndex, int degree)
{
    static const char* up[] = { "I", "II", "III", "IV", "V", "VI", "VII", "VIII", "IX", "X", "XI", "XII" };
    auto& sc = getScale (scaleIndex).intervals;
    int n = (int) sc.size();
    int idx = ((degree % n) + n) % n;
    std::string r = up[idx];
    int root = degreeToNote (0, scaleIndex, degree);
    int third = degreeToNote (0, scaleIndex, degree + 2) - root;
    if (((third % 12) + 12) % 12 == 3)
        for (auto& c : r) c = (char) std::tolower (c);
    if (degree >= n) r += "'";
    return r;
}
} // namespace cp
