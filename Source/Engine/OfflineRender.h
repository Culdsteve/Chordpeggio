#pragma once
// Offline rendering helpers: run the engine for N bars and collect MIDI and audio.
// Used by the plugin's MIDI/MP3 export and by the command-line demo renderer.
#include "Engine.h"
#include "HybridSynth.h"
#include <string>
#include <vector>

namespace cp
{
struct TimedNote { double startQ, lengthQ; int note, velocity; };

/** Renders the engine for `quarters` with `heldNotes` held the whole time
    (or the record clip playing if `recordOnly`). Returns the notes produced. */
std::vector<TimedNote> renderNotes (const EngineSettings& settings,
                                    const std::array<Pattern, NumSections>& patterns,
                                    const std::vector<int>& heldNotes, double quarters,
                                    bool recordOnly = false);

/** Renders audio with the hybrid synth. Output is interleaved-free stereo. */
void renderAudio (const EngineSettings& settings, const std::array<Pattern, NumSections>& patterns,
                  const SynthParams& synth, const std::vector<int>& heldNotes, double quarters,
                  double sampleRate, double tailSeconds, std::vector<float>& left, std::vector<float>& right,
                  bool recordOnly = false);

/** Standard MIDI file (format 0, 480 PPQ). */
std::vector<uint8_t> writeMidiFile (const std::vector<TimedNote>& notes, double bpm, TimeSig ts, int channel = 1);

/** 16-bit stereo WAV bytes. */
std::vector<uint8_t> writeWav (const std::vector<float>& l, const std::vector<float>& r, int sampleRate);

/** Converts concrete pitches into a Record-section pattern (rows = MIDI pitch). */
Pattern notesToRecordPattern (const std::vector<TimedNote>& notes, double stepQuarters);
} // namespace cp
