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
    int8_t source = -1;   // section that produced the event (-1 = none / pass-through CC)

    bool isNoteOn() const  { return (status & 0xF0) == 0x90 && data2 > 0; }
    bool isNoteOff() const { return (status & 0xF0) == 0x80 || ((status & 0xF0) == 0x90 && data2 == 0); }
    int channel() const    { return (status & 0x0F) + 1; }
    static MidiEvent noteOn (int ch, int note, int vel, int off)  { return { off, (uint8_t) (0x90 | ((ch - 1) & 15)), (uint8_t) note, (uint8_t) vel }; }
    static MidiEvent noteOff (int ch, int note, int off)          { return { off, (uint8_t) (0x80 | ((ch - 1) & 15)), (uint8_t) note, 0 }; }
    static MidiEvent cc (int ch, int num, int val, int off)       { return { off, (uint8_t) (0xB0 | ((ch - 1) & 15)), (uint8_t) num, (uint8_t) val }; }
};

// Section indices keep the original Arp/Chord/Record numbers so older presets still load;
// Melody and Bass were added later. On screen the order is Melody | Arp, Chord | Bass, Record.
enum Section { ArpSection = 0, ChordSection = 1, RecordSection = 2, MelodySection = 3, BassSection = 4, NumSections = 5 };
enum class Retrigger { Restart, Continue, Host };
enum class ArpMode { ChordTones, ScaleSteps };
/** How Melody rows (scale degrees) become pitches. */
enum class MelodyMode { Scale, ChordSnap, ChordTones, Pentatonic };
/** What the Bass rows are relative to. */
enum class BassMode { FollowChord, HeldNote, PedalTonic };
/** Extra note the Bass adds to every note. */
enum class BassDouble { Off, OctaveUp, Fifth, OctaveDown };

/** Note Length knob choices (index 0 = keep the drawn lengths, last = random per note). */
enum class NoteLength { AsDrawn, ThirtySecond, Sixteenth, Eighth, Quarter, Half, Bar, Random, NumLengths };
std::vector<std::string> noteLengthNames();

// Row layout of the Melody and Bass grids: rows are scale degrees, offset so the
// tonic / chord root is not the bottom row.
constexpr int kMelodyRowOffset = 4, kMelodyRows = 20;   // degrees -4 .. +15 from the tonic
constexpr int kBassRowOffset = 7, kBassRows = 18;       // degrees -7 .. +10 from the chord root

struct SectionSettings
{
    bool enabled = true;
    int bars = 1;          // 1..8
    Rate rate = Rate::Sixteenth;
    int octave = 0;        // -3..+3
    float velocity = 1.0f; // 0..1.5 multiplier
    float gate = 0.8f;     // 0.05..2 (fraction of note length)
    float density = 1.0f;  // 0..2: below 1 drops notes at random, above 1 adds fill notes on empty steps
    NoteLength noteLength = NoteLength::AsDrawn;
    float rests = 0.0f;    // 0..1 fraction of notes turned into rests (fixed choice, changes with seed)
    float accents = 0.0f;  // 0..1 fraction of notes that are accented (fixed choice, changes with seed)
    int range = 0;         // -3..+3 octave range: each loop pass climbs (or falls) an octave, then wraps
    int channel = 0;       // MIDI channel for this section, 0 = the main Out channel
    int seed = 1;          // picks which notes rest / accent / get random lengths
    bool mute = false;     // section keeps its place in time but sends no notes
    bool solo = false;     // when any section is soloed, only soloed sections sound
};

/** How one pattern note will actually play once the section's knobs are applied
    (used to draw the knobs' effect in the grids). Times are in steps. */
struct PreviewNote
{
    enum State { Plays, Rest, Dropped, Fill };
    double start = 0, length = 1;   // effective length after Note Length / Gate
    int row = 0;
    float velocity = 0.8f;          // after the Velocity knob and accents (0..1)
    bool accent = false;
    State state = Plays;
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

    MelodyMode melodyMode = MelodyMode::ChordSnap;
    BassMode bassMode = BassMode::FollowChord;
    BassDouble bassDouble = BassDouble::Off;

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
        section[MelodySection].rate = Rate::Eighth;
        section[MelodySection].bars = 4;
        section[MelodySection].gate = 0.9f;
        section[BassSection].rate = Rate::Eighth;
        section[BassSection].bars = 4;
        section[BassSection].gate = 0.9f;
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

    /** Record timer: playhead and clip length in quarter notes (playhead -1 = stopped). */
    double getRecordPositionQ() const { return recordPosQ.load(); }
    double getRecordLengthQ() const { return recordLenQ.load(); }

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
    /** Pitch of a Melody row. `chordPcs` are the current chord's pitch classes (may be empty). */
    static int melodyRowToNote (int row, const EngineSettings& s, int tonic, int degreeOffset,
                                const std::vector<int>& chordPcs, bool strongBeat);
    /** Pitch of a Bass row: scale steps above/below the root of `rootDegree`. */
    static int bassRowToNote (int row, const EngineSettings& s, int tonic, int rootDegree);
    /** Absolute degree of the chord currently playing (for Bass labels). */
    int getLabelChordDegree() const { return labelChordDegree.load(); }
    int channelFor (int source) const;
    /** True when the section is not muted and not silenced by another section's Solo. */
    static bool audible (const EngineSettings& s, int section);
    /** Every note of `pattern` with the section's knobs applied (rests, density drops and fills,
        accents, lengths), for drawing. Matches what fireStep plays. */
    static std::vector<PreviewNote> previewSection (const EngineSettings& s, const Pattern& pattern, int section);

    double getSampleRate() const { return sampleRate; }

private:
    struct Voice
    {
        int note = 0, vel = 0;
        double onClock = 0, offClock = 0;
        bool started = false;
        int source = 0; // a Section, or kPassThrough (who owns the note)
        int route = 0;  // section whose channel / instrument plays it (recorded notes keep their section)
        int channel = 1; // channel the note-on went out on (the note-off must use the same one)
        bool alive = false;
    };

    void advance (int segStart, int segLen, double bpm, std::vector<MidiEvent>& out);
    void handleInput (const MidiEvent& e, std::vector<MidiEvent>& out);
    void fireStep (int section, long long k, double clockAt);
    void schedule (int note, int vel, double on, double off, int source, int route = -1);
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

    void recordNoteOn (int note, int vel, double clock, int source);
    void recordNoteOff (int note, double clock, int source);
    void finishRecording (double clock);

    double sampleRate = 44100.0;
    double clock = 0;                  // free-running engine time in quarter notes
    double currentBpm = 120;
    std::array<double, NumSections> pos {};
    std::array<long long, NumSections> nextK {};
    std::array<bool, NumSections> running {};
    std::array<double, NumSections> lastStepQ {};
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
    static constexpr int kRecSlots = NumSections + 1;   // one per section + keyboard
    std::array<std::array<double, 128>, kRecSlots> recOnClock {};
    std::array<std::array<int, 128>, kRecSlots> recOnVel {};
    std::array<bool, NumSections> wasAudible {};
    std::atomic<int> recRequest { 0 }, recStateAtomic { 0 };
    std::atomic<bool> panicRequest { false };
    std::atomic<double> recordPosQ { -1.0 }, recordLenQ { 16.0 };
    std::array<std::atomic<int>, NumSections> playStep;
    std::array<std::atomic<int>, 16> labelPool;
    std::atomic<int> labelPoolSize { 0 }, labelTonic { 60 }, labelDegreeOffset { 0 }, labelChordDegree { 0 };
    int currentChordDegree() const;   // absolute degree of the current chord's root (0 when none)
    std::vector<int> currentChordPcs() const;
};
} // namespace cp
