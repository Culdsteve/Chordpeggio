#pragma once
// Chordpeggio sequencing engine. JUCE-free so it can run in the plugin, in tests
// and in the offline demo renderer.
#include "Pattern.h"
#include "Theory.h"
#include <array>
#include <atomic>
#include <random>
#include <vector>
#include <cstdint>

namespace cp
{
struct MidiEvent
{
    int sampleOffset = 0;
    uint8_t status = 0, data1 = 0, data2 = 0;

    bool isNoteOn() const  { return (status & 0xF0) == 0x90 && data2 > 0; }
    bool isNoteOff() const { return (status & 0xF0) == 0x80 || ((status & 0xF0) == 0x90 && data2 == 0); }
    int channel() const    { return (status & 0x0F) + 1; }
    static MidiEvent noteOn (int ch, int note, int vel, int off)  { return { off, (uint8_t) (0x90 | ((ch - 1) & 15)), (uint8_t) note, (uint8_t) vel }; }
    static MidiEvent noteOff (int ch, int note, int off)          { return { off, (uint8_t) (0x80 | ((ch - 1) & 15)), (uint8_t) note, 0 }; }
    static MidiEvent cc (int ch, int num, int val, int off)       { return { off, (uint8_t) (0xB0 | ((ch - 1) & 15)), (uint8_t) num, (uint8_t) val }; }
};

enum Section { ArpSection = 0, ChordSection = 1, RecordSection = 2, NumSections = 3 };
enum class Retrigger { Restart, Continue, Host };
enum class ArpMode { ChordTones, ScaleSteps };

struct SectionSettings
{
    bool enabled = true;
    int bars = 1;          // 1..8
    Rate rate = Rate::Sixteenth;
    int octave = 0;        // -3..+3
    float velocity = 1.0f; // 0..1.5 multiplier
    float gate = 0.8f;     // 0.05..2 (fraction of note length)
    float density = 1.0f;  // 0..1 probability a note plays
};

struct EngineSettings
{
    int key = 0;            // 0 = C
    int scale = 0;          // index into scales()
    bool scaleLock = false;
    TimeSig timeSig;
    double bpm = 120.0;
    bool syncToHost = true;

    bool follow = true;
    bool latch = false;
    bool play = false;      // preview: holds the key's root triad
    Retrigger retrigger = Retrigger::Restart;
    int outChannel = 1;

    std::array<SectionSettings, NumSections> section;

    ArpMode arpMode = ArpMode::ChordTones;
    ChordType chordType = ChordType::Triad;
    int inversion = 0;
    Voicing voicing = Voicing::Close;

    bool quantize = true;
    Rate quantizeRate = Rate::Sixteenth;
    float quantizeStrength = 1.0f;
    bool overdub = false;
    bool recordPlayback = false;

    EngineSettings()
    {
        section[ArpSection].rate = Rate::Sixteenth;
        section[ChordSection].rate = Rate::Eighth;
        section[ChordSection].bars = 4;
        section[ChordSection].gate = 0.95f;
        section[RecordSection].bars = 4;
        section[RecordSection].gate = 1.0f;
    }
};

struct HostInfo
{
    bool valid = false;
    bool playing = false;
    double ppq = 0;
    double bpm = 120;
    TimeSig timeSig;
};

class Engine
{
public:
    Engine();

    void prepare (double sampleRate);
    void reset();

    /** Main entry: consumes input MIDI and writes the output MIDI for one block. */
    void process (const std::vector<MidiEvent>& in, int numSamples, const HostInfo& host,
                  std::vector<MidiEvent>& out);

    EngineSettings settings;
    std::array<Pattern, NumSections> patterns;

    // --- Record section control (call from any thread; applied on next block) ---
    enum class RecState { Idle, Armed, Recording };
    void requestRecord()       { recRequest.store (1); }
    void requestStopRecord()   { recRequest.store (2); }
    RecState getRecState() const { return (RecState) recStateAtomic.load(); }
    void requestPanic()        { panicRequest.store (true); }

    /** Step currently playing in each section, or -1. */
    int getPlayStep (int section) const { return playStep[(size_t) section].load(); }

    /** Notes the Arp's rows are built on, and the chord tonic/degree offset, for labelling. */
    std::vector<int> getLabelPool() const;
    int getLabelTonic() const { return labelTonic.load(); }
    int getLabelDegreeOffset() const { return labelDegreeOffset.load(); }

    // --- helpers shared with UI / export ---
    int totalSteps (int section) const;
    double stepQuarters (int section) const { return rateToQuarters (settings.section[(size_t) section].rate); }

    /** Pitch for an arp row given a pool (row wraps upward through octaves). */
    static int arpRowToNote (const std::vector<int>& pool, int row, ArpMode mode, int key, int scale);
    /** Tonic note and degree offset used to build chords from the lowest held note. */
    static void chordTonic (int lowest, const EngineSettings& s, int& tonic, int& degreeOffset);
    static std::vector<int> defaultTriad (const EngineSettings& s);

    double getSampleRate() const { return sampleRate; }

private:
    struct Voice
    {
        int note = 0, vel = 0;
        double onClock = 0, offClock = 0;
        bool started = false;
        int source = 0; // 0 arp, 1 chord, 2 record playback, 3 pass-through
        bool alive = false;
    };

    void advance (int segStart, int segLen, double bpm, std::vector<MidiEvent>& out);
    void handleInput (const MidiEvent& e, std::vector<MidiEvent>& out);
    void fireStep (int section, long long k, double clockAt);
    void schedule (int note, int vel, double on, double off, int source);
    void emitOn (Voice& v, int offset, std::vector<MidiEvent>& out);
    void emitOff (Voice& v, int offset, std::vector<MidiEvent>& out);
    void killSource (int source, int offset, std::vector<MidiEvent>& out);
    void killAll (int offset, std::vector<MidiEvent>& out);
    void updateActivity (int offset, std::vector<MidiEvent>& out);
    void primeChordPool();
    void rebuildChordPool();
    std::vector<int> chordNotesForRow (int row, int inversion = -1) const;
    std::vector<int> effectiveHeld() const;
    double stepTime (int section, long long k) const;
    long long firstStepAtOrAfter (int section, double pos) const;
    void resetSection (int section, double pos);
    bool sectionRunning (int section) const;

    void recordNoteOn (int note, int vel, double clock);
    void recordNoteOff (int note, double clock);
    void finishRecording (double clock);

    double sampleRate = 44100.0;
    double clock = 0;                  // free-running engine time in quarter notes
    double currentBpm = 120;
    std::array<double, NumSections> pos {};
    std::array<long long, NumSections> nextK {};
    std::array<bool, NumSections> running {};
    std::array<int, 128> inputMap {};
    std::vector<int> held, latched;
    bool active = false;
    bool hostWasPlaying = false;
    std::vector<int> chordPool;
    std::vector<std::pair<int, int>> lastChordRows; // (row, inversion)
    std::vector<Voice> voices;
    std::mt19937 rng { 1234 };

    RecState recState = RecState::Idle;
    double recStart = 0;
    std::array<double, 128> recOnClock {};
    std::array<int, 128> recOnVel {};
    std::atomic<int> recRequest { 0 }, recStateAtomic { 0 };
    std::atomic<bool> panicRequest { false };
    std::array<std::atomic<int>, NumSections> playStep;
    std::array<std::atomic<int>, 16> labelPool;
    std::atomic<int> labelPoolSize { 0 }, labelTonic { 60 }, labelDegreeOffset { 0 };
};
} // namespace cp
