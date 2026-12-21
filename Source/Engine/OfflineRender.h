#pragma once
// Offline rendering helpers: run the engine for N bars and collect MIDI and audio.
// Used by the plugin's MIDI/MP3 export and by the command-line demo renderer.
#include "Engine.h"
#include "HybridSynth.h"
#include "Mixer.h"
#include "SoundFont.h"
#include "TrackFx.h"
#include <memory>
#include <string>
#include <vector>

namespace cp
{
struct TimedNote { double startQ, lengthQ; int note, velocity; int source = -1; int channel = 1; };

/** v9: the patterns 2..4 the user drew or edited, per section (unowned ones are made from pattern 1). */
struct UserPatternSet
{
    std::array<std::array<Pattern, kMaxPatterns - 1>, NumSections> patterns;
    std::array<std::array<bool, kMaxPatterns - 1>, NumSections> owned {};
};

/** v10: what plays each section (built-in synth or SoundFont) and its FX, for offline renders. */
struct TrackSetup
{
    std::array<int, NumSections> source {};       // 0 built-in synth, 1 SoundFont
    std::array<int, NumSections> sfProgram {};    // GM program (Drums: GS kit), -1 = keep the synth
    std::array<FxSettings, NumSections> fx {};
    std::shared_ptr<const SoundFontBank> bank;
    TrackSetup() { sfProgram.fill (-1); }
    bool usesSoundFont (int s) const { return bank != nullptr && source[(size_t) s] == 1 && sfProgram[(size_t) s] >= 0; }
};

/** Live per-section SoundFont players and FX racks (renderSections). */
struct TrackRack
{
    std::array<std::unique_ptr<SoundFontPlayer>, NumSections> sf;   // null = built-in synth
    std::array<TrackFx, NumSections> fx;
    std::array<FxSettings, NumSections> fxSettings {};
    double bpm = 120;
    void prepare (const TrackSetup& setup, double sampleRate, int block);
};

/** Renders the engine for `quarters` with `heldNotes` held the whole time
    (or the record clip playing if `recordOnly`). Returns the notes produced. */
std::vector<TimedNote> renderNotes (const EngineSettings& settings,
                                    const std::array<Pattern, NumSections>& patterns,
                                    const std::vector<int>& heldNotes, double quarters,
                                    bool recordOnly = false, const UserPatternSet* user = nullptr);

/** Renders audio with the hybrid synth. Output is interleaved-free stereo. */
void renderAudio (const EngineSettings& settings, const std::array<Pattern, NumSections>& patterns,
                  const SynthParams& synth, const std::vector<int>& heldNotes, double quarters,
                  double sampleRate, double tailSeconds, std::vector<float>& left, std::vector<float>& right,
                  bool recordOnly = false);

/** Same, but every section plays its own synth sound (index = Section). */
void renderAudioMulti (const EngineSettings& settings, const std::array<Pattern, NumSections>& patterns,
                       const std::array<SynthParams, NumSections>& synths, const std::vector<int>& heldNotes,
                       double quarters, double sampleRate, double tailSeconds,
                       std::vector<float>& left, std::vector<float>& right, bool recordOnly = false,
                       const MixerSettings* mixer = nullptr, int drumKit = 0,
                       const UserPatternSet* user = nullptr, const TrackSetup* tracks = nullptr);

/** Renders per-section synths for a block of tagged events (helper shared with the plugin). */
void renderSections (std::array<HybridSynth, NumSections>& synths, const std::vector<MidiEvent>& events,
                     float* left, float* right, int numSamples, std::vector<MidiEvent>& scratch,
                     std::vector<float>& tmpL, std::vector<float>& tmpR, int passThroughSection = ArpSection,
                     const MixerSettings* mixer = nullptr, MixerMeters* meters = nullptr,
                     DrumKitSynth* drums = nullptr, TrackRack* rack = nullptr);

/** One track of a multi-track MIDI file. Notes keep their own channels. */
struct MidiTrack { std::string name; std::vector<TimedNote> notes; };
/** Standard MIDI file, format 1: a tempo track plus one named track per entry. */
std::vector<uint8_t> writeMidiTracks (const std::vector<MidiTrack>& tracks, double bpm, TimeSig ts,
                                      const std::string& songName = "Chordpeggio");

/** Standard MIDI file (format 0, 480 PPQ). */
std::vector<uint8_t> writeMidiFile (const std::vector<TimedNote>& notes, double bpm, TimeSig ts, int channel = 1,
                                    bool useNoteChannels = false);

/** 16-bit stereo WAV bytes. */
std::vector<uint8_t> writeWav (const std::vector<float>& l, const std::vector<float>& r, int sampleRate);

/** Converts concrete pitches into a Record-section pattern (rows = MIDI pitch). */
Pattern notesToRecordPattern (const std::vector<TimedNote>& notes, double stepQuarters);
} // namespace cp
