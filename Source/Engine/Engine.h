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
// Melody and Bass came in v4, Drums in v6, Counter (counter melody, in place of v6's Pads) in v7.
// On screen: Melody | Arp, Chord | Bass, Counter | Drums, with Record and the Mixer as tabs below.
enum Section { ArpSection = 0, ChordSection = 1, RecordSection = 2, MelodySection = 3, BassSection = 4,
               CounterSection = 5, DrumsSection = 6, NumSections = 7 };
/** Thru target: the Thru source section stays silent and the target section(s) take their notes
    from what the source would have played. */
enum class Thru { Off, Arp, Melody, Bass, Counter, Chord, All };
/** Thru source choices (in menu order) and Follow target choices. */
constexpr int kThruAll = -2, kFollowAll = -1;
std::vector<std::string> thruSourceNames();          // Chord, Melody, Arp, Bass, Counter, All
int thruSourceSection (int choice);                  // menu index -> section (or kThruAll)
std::vector<std::string> followTargetNames();        // All, Melody, Arp, Chord, Bass, Counter, Drums
int followTargetSection (int choice);                // menu index -> section (or kFollowAll)
/** Sections that can play through each other (everything but Drums and Record). */
inline bool thruPitched (int s) { return s == 0 || s == 1 || s == 3 || s == 4 || s == 5; }
/** How the Chord section voices each chord: full chords, a held pad, or one note of it. */
enum class ChordStyle { Chords, Pad, Root, Third, Fifth, TopNote, Power };
std::vector<std::string> chordStyleNames();
/** How Counter rows (scale degrees) become pitches. AgainstMelody moves notes that clash with
    the melody (unison, 2nds, 7ths) to the nearest 3rd / 6th and favours contrary motion. */
enum class CounterMode { Scale, ChordSnap, ChordTones, AgainstMelody };
std::vector<std::string> counterModeNames();
/** What the new Follow does: followers play on the leader's rhythm, take its harmony, or both. */
enum class FollowMode { Rhythm, Harmony, Both };
/** Makes a section's MIDI behave like a real instrument family. */
enum class Behavior { Off, Strings, Brass, Woodwinds, Percussion, Bass };
std::vector<std::string> thruNames();
std::vector<std::string> followModeNames();
std::vector<std::string> behaviorNames();
/** v11 Rhythm button: the track re-strikes every note it holds on a rhythm. Hits are placed in
    quarter notes inside a repeating period that starts on the bar line. */
struct RhythmHit { double pos; bool accent; };
struct RhythmType { const char* name; double period; std::vector<RhythmHit> hits; };
const std::vector<RhythmType>& rhythmTypes();
std::vector<std::string> rhythmTypeNames();
/** v11 Harmony button: the track adds harmony voices in the key to every note it plays. */
enum class HarmonyType { ThirdAbove, ThirdBelow, SixthBelow, TriadAbove, OctaveUp, OctaveDown, FifthAbove, ChordToneAbove,
                         Choir, TenthBelow };
std::vector<std::string> harmonyTypeNames();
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
constexpr int kArpRows = 12, kChordRows = 14;
constexpr int kCounterRowOffset = 4, kCounterRows = 20;   // degrees -4 .. +15, an octave under the melody
constexpr int kVariations = 3;
constexpr int kMaxPatterns = 6;  // v12: patterns 1..6 per section (e.g. intro, verse, chorus, verse, chorus, ending)    // Var: variations played after each pattern's first pass
constexpr int kDrumRows = 12;     // kit pieces (General MIDI drum notes)
/** General MIDI note of a Drums row, and the rows' names. */
int drumRowNote (int row);
const std::vector<std::string>& drumRowNames();
/** Rows a section's grid has (Record = 128 MIDI pitches). */
int sectionRows (int section);
/** Moves a pitch by `degrees` scale steps inside the key (snapping it to the scale first). */
int shiftDiatonic (int note, int degrees, int key, int scale);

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
    bool varLoop = false;  // Var for pattern 1: after its first pass it plays variations (A, A1, A2, A3, A1 ...)
    std::array<bool, kMaxPatterns - 1> varMore {};   // v9: Var for patterns 2.. (each pattern has its own switch)
    int patterns = 1;      // 1..kMaxPatterns patterns
    // v9: the order the patterns play in, e.g. 1 2 1 3 (stored 0-based); empty = 1, 2, ... patterns
    std::array<int8_t, 16> order {};
    int orderLen = 0;
    // v12: which song patterns this section plays in (bit k = song pattern k + 1); off = silent there
    // (like a mute that switches itself on and off as the song moves on)
    unsigned playMask = (1u << kMaxPatterns) - 1;
    bool playsIn (int part) const { return ((playMask >> (unsigned) std::clamp (part, 0, kMaxPatterns - 1)) & 1u) != 0; }

    bool varOn (int p) const { return p <= 0 ? varLoop : varMore[(size_t) std::min (p - 1, kMaxPatterns - 2)]; }
    bool anyVar() const { bool a = varLoop; for (bool b : varMore) a = a || b; return a; }
    /** How many patterns exist: the Patterns setting, raised to the highest one the order uses. */
    int patternCount() const
    {
        int c = std::clamp (patterns, 1, kMaxPatterns);
        for (int i = 0; i < orderLen; ++i) c = std::max (c, (int) order[(size_t) i] + 1);
        return std::min (c, kMaxPatterns);
    }
    /** Loops in one pass of the order. */
    int orderLength() const { return orderLen > 0 ? orderLen : patternCount(); }
    int orderAt (int i) const { return orderLen > 0 ? std::clamp ((int) order[(size_t) (i % orderLen)], 0, kMaxPatterns - 1) : i % patternCount(); }
    Behavior behavior = Behavior::Off;
    bool rhythm = false;   // v11: re-strike notes on rhythmTypes()[rhythmType]
    int rhythmType = 0;
    bool harmony = false;  // v11: add harmony voices (HarmonyType)
    int harmonyType = 0;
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

    Thru thru = Thru::Arp;          // Thru target (the plug-in's own default is Off)
    int thruSource = ChordSection;  // section that plays through the target, or kThruAll
    int followSource = -1;          // -1 = Follow off, else the section the followers follow
    int followTarget = kFollowAll;  // the section that follows, or kFollowAll (every other section)
    FollowMode followMode = FollowMode::Rhythm;
    int globalOctave = 0;           // -3..+3: moves everything but the drums, for play and export
    // v12: song patterns. With songSync every section moves to its next pattern together, once per
    // song pattern (as long as the longest section's loop); shorter loops repeat inside it.
    bool songSync = false;
    int songParts = 0;              // song length in patterns (1..kMaxPatterns); 0 = the longest order
    /** Quarters in one song pattern: the longest loop of the enabled sections (Record aside). */
    double songPartQuarters() const;
    /** Song patterns in one pass of the song. */
    int songLength() const;

    /** Target section of Thru, -1 when Off, kThruAll for All. */
    int thruTargetSection() const
    {
        switch (thru)
        {
            case Thru::Arp: return ArpSection;   case Thru::Melody: return MelodySection;
            case Thru::Bass: return BassSection; case Thru::Counter: return CounterSection;
            case Thru::Chord: return ChordSection; case Thru::All: return kThruAll;
            default: return -1;
        }
    }
    /** True when `s` is (one of) the Thru source(s) and is on. */
    bool isThruSource (int s) const
    {
        const int t = thruTargetSection();
        if (t == -1 || ! thruPitched (s) || ! section[(size_t) s].enabled) return false;
        if (thruSource == kThruAll) return t >= 0 && s != t;
        return s == thruSource && s != t;
    }
    /** True when section `s` takes its notes from the Thru source(s). */
    bool thruTo (int s) const
    {
        const int t = thruTargetSection();
        if (t == -1 || ! thruPitched (s) || isThruSource (s)) return false;
        if (t >= 0 && t != s) return false;
        if (t == kThruAll && thruSource == kThruAll) return false;
        for (int src : { 0, 1, 3, 4, 5 }) if (src != s && isThruSource (src)) return true;
        return false;
    }
    /** A Thru source is silent while at least one enabled target plays its notes. */
    bool thruSilent (int s) const
    {
        if (! isThruSource (s)) return false;
        for (int t : { 0, 1, 3, 4, 5 }) if (t != s && section[(size_t) t].enabled && thruTo (t)) return true;
        return false;
    }
    bool chordsSilent() const { return thruSilent (ChordSection); }
    /** True when Follow makes section `s` follow the leader. */
    bool follows (int s) const
    {
        if (followSource < 0 || followSource >= NumSections || followSource == RecordSection) return false;
        if (s == followSource || s == RecordSection) return false;
        return followTarget == kFollowAll || followTarget == s;
    }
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
    ChordStyle chordStyle = ChordStyle::Chords;
    CounterMode counterMode = CounterMode::AgainstMelody;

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
        section[CounterSection].rate = Rate::Eighth;
        section[CounterSection].bars = 4;
        section[CounterSection].gate = 0.95f;
        section[DrumsSection].rate = Rate::Sixteenth;
        section[DrumsSection].bars = 1;
        section[DrumsSection].gate = 0.5f;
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
    /** v9: patterns 2.. the user has drawn or edited (else they are made from pattern 1). */
    std::array<std::array<Pattern, kMaxPatterns - 1>, NumSections> userPatterns;
    std::array<std::array<bool, kMaxPatterns - 1>, NumSections> userOwned {};
    std::array<const Pattern*, kMaxPatterns - 1> userPatternsOf (int s) const
    {
        std::array<const Pattern*, kMaxPatterns - 1> u {};
        for (int k = 0; k < kMaxPatterns - 1; ++k) if (userOwned[(size_t) s][(size_t) k]) u[(size_t) k] = &userPatterns[(size_t) s][(size_t) k];
        return u;
    }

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
    /** Pitch of a Counter row. `melodyNote` is the melody note sounding now (-1 = none). */
    static int counterRowToNote (int row, const EngineSettings& s, int tonic, int degreeOffset,
                                 const std::vector<int>& chordPcs, bool strongBeat, int melodyNote);
    /** Picks the notes of one chord for a Chord Style (Chords and Pad keep them all). */
    static std::vector<int> styleChord (const std::vector<int>& voiced, const std::vector<int>& closed, ChordStyle style);
    /** Absolute degree of the chord currently playing (for Bass labels). */
    int getLabelChordDegree() const { return labelChordDegree.load(); }
    int channelFor (int source) const;
    /** True when the section is not muted and not silenced by another section's Solo. */
    static bool audible (const EngineSettings& s, int section);
    /** Every note of `pattern` with the section's knobs applied (rests, density drops and fills,
        accents, lengths), for drawing. Matches what fireStep plays. */
    static std::vector<PreviewNote> previewSection (const EngineSettings& s, const Pattern& pattern, int section);

    double getSampleRate() const { return sampleRate; }

    // --- Var Loop and Patterns ---
    struct SectionVariants
    {
        std::array<Pattern, kMaxPatterns> pattern;     // [0] = the drawn pattern
        std::array<std::array<Pattern, kVariations>, kMaxPatterns> variation;   // the Var variations of each pattern
        int count = 1;
        bool varLoop = false;               // any pattern has Var on
        std::array<bool, kMaxPatterns> var {};         // which patterns have Var on
        uint64_t signature = 0;
    };
    /** Rebuilds the patterns 2..4 and variations of any section whose pattern or settings changed. */
    void refreshVariants();
    /** Builds the patterns and variations of one section (pure: used by the grid too). */
    static void buildVariants (const EngineSettings& s, const Pattern& base, int section, SectionVariants& out,
                               const std::array<const Pattern*, kMaxPatterns - 1>& userPatterns = {});
    /** Which pattern / variation (0 = original, 1..kVariations) loop number `cycle` plays. */
    static void variantFor (const SectionSettings& ss, long long cycle, int& patternIndex, int& variation);
    /** v12: where step k of section s falls: its step in the loop, the loop count (for Range),
        the pattern and variation, and whether the section is switched off in this song pattern. */
    struct StepPlace { int idx = 0; long long cycle = 0; int pattern = 0; int variation = 0; int part = 0; bool silent = false; };
    static StepPlace placeStep (const EngineSettings& s, int section, long long k);
    const SectionVariants& getVariants (int section) const { return variants[(size_t) section]; }
    /** The pattern (index 0..3) or variation (1..kVariations) of a section's variants. */
    static const Pattern& variantPattern (const SectionVariants& v, const Pattern& base, int patternIndex, int variation);
    /** Pattern index (0..3) * 4 + variation (0 = original), or -1. */
    int getPlayingVariant (int section) const { return playingVariant[(size_t) section].load(); }
    /** v12: song pattern (0-based) the section is playing, or -1. */
    int getPlayingPart (int section) const { return playingPart[(size_t) section].load(); }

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
    const Pattern& patternFor (int section, long long cycle);
    const Pattern& patternAt (int section, const StepPlace& place);
    void soundNote (int s, const SeqNote& n, double on, double len, int vel, long long cycle, bool sound = true);
    void playFollowers (double on, double len);
    void play (int s, int note, int vel, double on, double off, bool chordMember, int route = -1);
    void playShaped (int s, int note, int vel, double on, double off, bool chordMember, int route);
    std::vector<int> harmonyNotes (int s, int note, int keyPc) const;
    void scheduleCC (int s, int cc, int value, double at);
    int followerHarmonyShift (int s) const;
    bool isRhythmFollower (int s) const;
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
    std::array<std::vector<int>, NumSections> lastNotes;   // each section's latest notes (Thru sources)
    std::array<double, NumSections> lastNotesOn {};
    std::vector<int> thruPool (int target) const;
    int melodyNow (double at) const;   // the melody note sounding at `at` (-1 = none)
    std::vector<std::pair<int, int>> lastChordRows; // (row, inversion)
    std::vector<Voice> voices;
    std::mt19937 rng { 1234 };
    struct PendingCC { double clock; int section; int cc; int value; };
    std::vector<PendingCC> pendingCC;
    std::array<double, NumSections> lastCCOn {}, lastOff {};
    std::array<SectionVariants, NumSections> variants;
    std::array<std::atomic<int>, NumSections> playingVariant;
    std::array<std::atomic<int>, NumSections> playingPart;
    double segE0 = 0;              // engine clock at the start of the segment being advanced
    int followDegree = 0;          // Harmony follow: scale degree of the leader's latest note
    double lastLeaderOn = -1;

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
