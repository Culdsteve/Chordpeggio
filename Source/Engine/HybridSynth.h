#pragma once
// Built-in "hybrid" orchestral polysynth: virtual-analog + morphing wavetable + FM +
// Karplus-Strong plucked strings, with filter, envelopes, delayed vibrato, a vowel formant
// filter (choirs) and an FX chain (chorus, delay, hall reverb).
#include "Engine.h"
#include <array>
#include <string>
#include <vector>

namespace cp
{
enum class Wave { Sine, Saw, Square, Triangle, Table, Noise, Pluck, NumWaves };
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
    };

    void noteOn (int note, int vel);
    void noteOff (int note);
    float osc (int wave, double phase, double inc, float table, float pw);
    void renderVoice (Voice& v, float* l, float* r, int n);

    double sr = 44100;
    std::array<Voice, 24> voices;
    long long ageCounter = 0;
    double lfoPhase = 0;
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
