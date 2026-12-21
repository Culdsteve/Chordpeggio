#pragma once
// Built-in "hybrid" orchestral polysynth: virtual-analog + morphing wavetable + FM +
// Karplus-Strong plucked strings + (v12) granular clouds and modal (struck-object) synthesis,
// with filter, envelopes, delayed vibrato, a vowel formant filter (choirs) and an FX chain
// (chorus, delay, hall reverb).
#include "Engine.h"
#include <array>
#include <string>
#include <vector>
#include <memory>

namespace cp
{
enum class Wave { Sine, Saw, Square, Triangle, Table, Noise, Pluck, Grain, Modal, NumWaves };
/** v12: modal materials: the ring of a struck object (its partials and how they fade). */
enum class ModalMaterial { WoodBar, Bell, Glass, Gong, Timpani, Tine, String, NumMaterials };
enum class FilterMode { LowPass, BandPass, HighPass, NumModes };

struct SynthParams
{
    // oscillators
    int waveA = (int) Wave::Saw;     float tableA = 0.0f; // morph position for Table wave
    int waveB = (int) Wave::Square;  float tableB = 0.5f;
    float mixB = 0.5f;               // 0 = only A, 1 = only B
    float semiB = 0.0f, fineB = 0.07f;
    float pulseWidth = 0.5f;
    float sub = 0.0f, noise = 0.0f;
    float fm = 0.0f;                 // B -> A phase modulation depth
    int unison = 1;  float detune = 0.15f; // unison voices per note (1..4), detune in semitones
    // filter
    int filterMode = (int) FilterMode::LowPass;
    float cutoff = 0.65f;            // 0..1 (20 Hz .. 20 kHz, log)
    float resonance = 0.2f;          // 0..1
    float filterEnv = 0.3f;          // -1..1
    float keyTrack = 0.3f;           // 0..1
    float drive = 0.1f;              // 0..1
    // envelopes (seconds / level)
    float aA = 0.005f, aD = 0.3f, aS = 0.7f, aR = 0.3f;
    float fA = 0.005f, fD = 0.4f, fS = 0.3f, fR = 0.3f;
    // lfo
    float lfoRate = 4.0f;            // Hz
    float lfoPitch = 0.0f;           // semitones
    float lfoFilter = 0.0f;          // 0..1
    float vibDelay = 0.0f;           // seconds until vibrato reaches full depth (bowed/blown instruments)
    // pitch envelope (magic effects: risers, zaps, swoops). The note starts `pitchEnv`
    // semitones away and glides to its pitch over `pitchTime` seconds.
    float pitchEnv = 0.0f;           // -48..48 semitones
    float pitchTime = 0.5f;          // seconds
    // plucked string (Wave::Pluck)
    float pluckDecay = 0.5f;         // 0..1 -> 0.3 .. 8 s ring time
    float pluckTone = 0.6f;          // 0..1 brightness of the string
    // vowel formant filter (choir / voice colours)
    float formant = 0.0f;            // 0..1 wet amount
    float vowel = 0.0f;              // 0..1 morphs A -> O -> U
    // v12: granular (Wave::Grain): a cloud of short overlapping grains of the Table A wave
    float grainSize = 0.4f;          // 0..1 -> 15 .. 400 ms per grain
    float grainDensity = 0.5f;       // 0..1 -> 4 .. 90 grains per second
    float grainSpray = 0.3f;         // 0..1 random pitch (up to 60 cents) and timing scatter
    float grainShimmer = 0.0f;       // 0..1 share of grains an octave or a 12th up (or an octave down)
    // v12: modal (Wave::Modal): resonant modes of a struck object, hit by a mallet
    int modalMaterial = (int) ModalMaterial::Bell;
    float modalDecay = 0.5f;         // 0..1 -> 0.15 .. 14 s ring of the lowest mode
    float modalDamp = 0.4f;          // 0..1 how much faster the high modes die away
    float modalHardness = 0.5f;      // 0..1 soft felt mallet .. hard metal beater
    float modalSpread = 0.0f;        // 0..1 stretches the partials (more clangorous)
    // fx
    float chorus = 0.0f, delay = 0.0f, delayTime = 0.375f, delayFeedback = 0.35f, reverb = 0.15f;
    float roomSize = 0.5f;           // 0..1 reverb size (chamber .. cathedral)
    float gain = 0.7f;

    std::string toString() const;
    static SynthParams fromString (const std::string&);
};

struct SynthPreset { const char* name; SynthParams params; const char* category = ""; };
/** Factory sounds. `normalized` applies the loudness trims (only the measuring tool turns it off). */
const std::vector<SynthPreset>& synthPresets (bool normalized = true);
const SynthParams* findSynthPreset (const std::string& name);
/** v13: the modal-synth version of a bell, pluck, mallet or bright percussion sound ("Concert Harp" ->
    "Modal Concert Harp"), or nullptr if the sound has none (or already is one). */
const char* modalVersionOf (const std::string& name);

class HybridSynth
{
public:
    HybridSynth();
    void prepare (double sampleRate, int maxBlock);
    void reset();
    void allNotesOff();

    /** Renders `numSamples` into L/R (overwrites), applying the given MIDI events. */
    void render (const std::vector<MidiEvent>& events, float* left, float* right, int numSamples);

    SynthParams params;
    /** Instrument behaviour of the section playing this synth (0 Off, 1 Strings, 2 Brass,
        3 Woodwinds, 4 Percussion): shapes attacks, vibrato, breath and brightness. */
    int behavior = 0;

private:
    struct Env
    {
        enum Stage { Off, Attack, Decay, Sustain, Release } stage = Off;
        float level = 0;
        float next (float a, float d, float s, float r, float sr);
    };
    struct Voice
    {
        int note = -1; float velocity = 0; bool held = false;
        std::array<double, 4> phaseA {}, phaseB {};
        double phaseSub = 0;
        Env amp, filt;
        float ic1 = 0, ic2 = 0;      // SVF state
        long long age = 0;
        float glideNote = 0;
        long long t = 0;             // samples since note-on (vibrato delay)
        std::vector<float> ks;       // Karplus-Strong string
        int ksW = 0; float ksLp = 0; double ksD = 100;
        float attackScale = 1, releaseScale = 1, scoop = 0, scoopTime = 0.05f, bright = 0;
        // v12 granular
        struct Grain { double phase = 0, inc = 0; int age = 0, len = 0; float gl = 0, gr = 0; bool on = false; };
        std::array<Grain, 24> grains {};
        double grainWait = 0;
        // v12 modal
        static constexpr int kModes = 12;
        std::array<float, kModes> mY1 {}, mY2 {}, mB1 {}, mB2 {}, mG {};
        int modes = 0, exciteLeft = 0, exciteLen = 1;
        float exciteLp = 0;
    };

    void noteOn (int note, int vel);
    void noteOff (int note);
    float osc (int wave, double phase, double inc, float table, float pw);
    void renderVoice (Voice& v, float* l, float* r, int n);
    float rnd();   // -1..1
    void startModal (Voice& v, double baseNote);
    void grainCloud (Voice& v, double baseNote, float& l, float& r);
    float modalSample (Voice& v);

    double sr = 44100;
    std::array<Voice, 24> voices;
    long long ageCounter = 0;
    double lfoPhase = 0;
    float dynTarget = -1, dynCur = 0.78f;       // CC1 (dynamics); -1 = never received
    float exprTarget = 1, exprCur = 1;          // CC11 (expression)
    unsigned int noiseSeed = 22222;

    // fx state
    std::vector<float> chorusBuf, delayL, delayR;
    int chorusPos = 0, delayPos = 0;
    double chorusPhase = 0;
    struct Comb { std::vector<float> buf; int pos = 0; float store = 0; };
    struct AllPass { std::vector<float> buf; int pos = 0; };
    std::array<Comb, 8> combs; std::array<AllPass, 4> allpasses;
    std::vector<float> tmpL, tmpR;
    struct Svf { float ic1 = 0, ic2 = 0; };
    std::array<Svf, 6> formantState;
};
} // namespace cp

namespace cp
{
/** A drum kit for the Drums section: each kit piece (row) is played by a built-in sound at its
    own pitch. Pieces that share a sound share one synth. */
struct DrumKitDef
{
    const char* name;
    struct Piece { const char* sound; int note; float gain; };
    std::array<Piece, kDrumRows> pieces;   // indexed by Drums row
};
const std::vector<DrumKitDef>& drumKits();
int findDrumKit (const std::string& name);   // -1 if none

class DrumKitSynth
{
public:
    void prepare (double sampleRate, int maxBlock);
    void setKit (int index);
    int getKit() const { return kit; }
    void allNotesOff();
    /** Same contract as HybridSynth::render: incoming notes are General MIDI drum notes. */
    void render (const std::vector<MidiEvent>& events, float* left, float* right, int numSamples);
    int behavior = 0;

private:
    int kit = -1;
    double sr = 44100; int block = 512;
    std::vector<std::unique_ptr<HybridSynth>> synths;
    std::array<int, kDrumRows> synthOfRow {};
    std::vector<std::vector<MidiEvent>> evs;
    std::vector<float> tl, tr;
};
} // namespace cp
