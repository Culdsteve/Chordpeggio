#pragma once
// v10: SoundFont (.sf2) player. A bank is loaded once and shared; every section gets its own
// player (a light copy of the bank with its own voices). Uses TinySoundFont (MIT licence).
// The factory bank is GeneralUser GS by S. Christian Collins (free for any use, commercial too).
#include "Engine.h"
#include <map>
#include <memory>
#include <string>
#include <vector>

struct tsf;

namespace cp
{
class SoundFontBank
{
public:
    ~SoundFontBank();
    /** Loads a .sf2 file. Returns null and `error` when it can't. */
    static std::shared_ptr<SoundFontBank> load (const std::string& path, std::string& error);
    /** Same, from a .sf2 already in memory (`path` only names it; the web version uses this). */
    static std::shared_ptr<SoundFontBank> loadFromMemory (const void* data, size_t size, const std::string& path, std::string& error);

    std::string path, name;
    struct Preset { int bank, program; std::string name; };
    std::vector<Preset> presets;          // sorted by bank, then program
    bool has (int bank, int program) const;
    /** Preset name, or the General MIDI name when the bank doesn't have it. */
    std::string presetName (int bank, int program) const;

    tsf* makeCopy() const;               // thread safe
    static void closeCopy (tsf*);        // thread safe

private:
    tsf* font = nullptr;
};

/** File name of the bank shipped with Chordpeggio. */
constexpr const char* kFactorySoundFont = "GeneralUser-GS.sf2";

/** General MIDI instrument names (0..127) and drum kit names (by GS kit number, "" if none). */
const char* gmProgramName (int program);
const char* gmDrumKitName (int kit);
/** The GS drum kits offered for the Drums section (program numbers). */
const std::vector<int>& gmDrumKits();

/** The General MIDI instrument that matches a built-in sound, or -1 when the sound is a
    synth / fantasy / FX sound with no real-instrument counterpart. */
int gmProgramForSound (const std::string& soundName);
/** The GS drum kit that matches a built-in drum kit. */
int gmKitForDrumKit (const std::string& kitName);
/** Every built-in sound with a SoundFont counterpart (tests check the names exist). */
const std::map<std::string, int>& gmSoundTable();
/** The FX preset (TrackFx.h) that suits a SoundFont instrument on a section; -1 program = "Dry (no FX)". */
const char* fxPresetForProgram (int program, int section);
/** v11: the family FX preset for a built-in synth sound's category ("Dry (no FX)" for pads and effects). */
const char* fxPresetForSynthCategory (const std::string& category, int section);
/** v11: the FX preset Auto gives a track: the SoundFont program's family when it plays from the
    SoundFont (program >= 0), else the built-in sound's family. */
const char* autoFxPreset (int program, const std::string& soundName, int section);

class SoundFontPlayer
{
public:
    SoundFontPlayer() = default;
    ~SoundFontPlayer();
    SoundFontPlayer (const SoundFontPlayer&) = delete;
    SoundFontPlayer& operator= (const SoundFontPlayer&) = delete;

    /** Not real-time: copies the bank and allocates the voices. */
    bool init (std::shared_ptr<const SoundFontBank> bank, double sampleRate);
    void setSampleRate (double sampleRate);
    bool ready() const { return f != nullptr; }

    /** Real-time safe. `drums` plays a GS drum kit (program = kit number). */
    void setProgram (int program, bool drums);
    int getProgram() const { return program; }
    bool isDrums() const { return drums; }
    void allNotesOff();

    /** Same contract as HybridSynth::render (overwrites L/R). */
    void render (const std::vector<MidiEvent>& events, float* left, float* right, int numSamples);

    /** Overall level (dB) so the bank sits next to the built-in sounds. */
    static constexpr float kGainDb = -8.0f;

private:
    void handle (const MidiEvent& e);
    tsf* f = nullptr;
    std::shared_ptr<const SoundFontBank> bank;
    int program = -1;
    bool drums = false;
    float dyn = -1, expr = 1, trim = 1;
    void applyVolume();
    std::vector<float> buf;
};
} // namespace cp
