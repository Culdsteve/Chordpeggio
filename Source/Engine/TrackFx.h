#pragma once
// v10: an FX rack on every instrument track (section): EQ -> Unison -> Chorus -> Delay -> Reverb.
// Works on any sound (built-in synth, SoundFont or the section's own VST). JUCE-free.
#include "Mixer.h"
#include <array>
#include <string>
#include <vector>

namespace cp
{
struct FxSettings
{
    bool on = true;
    // EQ
    float lowCutHz = 20.0f;     // 20 (off) .. 1000
    float highCutHz = 20000.0f; // 1 k .. 20 k (off)
    float lowDb = 0.0f;         // shelf at 200 Hz, -15 .. +15
    float midDb = 0.0f;         // bell, -15 .. +15
    float midHz = 1000.0f;      // 200 .. 8000
    float highDb = 0.0f;        // shelf at 5 kHz, -15 .. +15
    // Unison: detuned copies spread across the stereo field
    int unisonVoices = 1;       // 1 (off) .. 4
    float unisonCents = 12.0f;  // 0 .. 50
    float unisonMix = 0.6f;     // 0 .. 1
    // Chorus
    float chorusMix = 0.0f;     // 0 .. 1
    float chorusRate = 0.6f;    // Hz, 0.05 .. 5
    float chorusDepth = 0.5f;   // 0 .. 1
    // Delay (tempo synced)
    float delayMix = 0.0f;      // 0 .. 1
    int delayDiv = 3;           // index into delayDivisionNames()
    float delayFeedback = 0.35f;// 0 .. 0.9
    // Reverb
    float reverbMix = 0.0f;     // 0 .. 1
    float reverbSize = 0.6f;    // 0 .. 1 (room .. cathedral)
    float reverbTone = 0.5f;    // 0 dark .. 1 bright

    bool eqActive() const;
    bool active() const;        // anything to do at all
    std::string toString() const;
    static FxSettings fromString (const std::string&);
    bool operator== (const FxSettings& o) const { return toString() == o.toString(); }
};

const std::vector<std::string>& delayDivisionNames();   // "1/16", "1/8 T", "1/8", "1/8 .", "1/4", "1/4 .", "1/2"
double delayDivisionQuarters (int index);

/** Named starting points for the FX section. */
struct FxPreset { const char* name; FxSettings fx; };
const std::vector<FxPreset>& fxPresets();
const FxSettings* findFxPreset (const std::string& name);

class TrackFx
{
public:
    void prepare (double sampleRate, int maxBlock);
    void reset();
    /** Processes a stereo block in place. */
    void process (const FxSettings& s, float* left, float* right, int n, double bpm);

private:
    void updateEq (const FxSettings& s);
    double sr = 44100;
    // EQ
    Biquad hp, lp, low, mid, high;
    FxSettings eqLast;
    bool eqDirty = true;
    // unison (pitch-shifted doublers)
    std::vector<float> uniL, uniR;
    int uniPos = 0;
    std::array<double, 3> uniPhase {};
    // chorus
    std::vector<float> choL, choR;
    int choPos = 0;
    double choPhase = 0;
    // delay
    std::vector<float> dlyL, dlyR;
    int dlyPos = 0;
    float dlyLp = 0, dlyLpR = 0;
    double dlySmooth = -1;
    // reverb (stereo Freeverb style)
    struct Comb { std::vector<float> buf; int pos = 0; float store = 0; };
    struct AllPass { std::vector<float> buf; int pos = 0; };
    std::array<Comb, 8> combL, combR;
    std::array<AllPass, 4> apL, apR;
    std::vector<float> preL, preR;
    int prePos = 0;
    bool wasActive = false;
    uint32_t denormSeed = 777;
};
} // namespace cp
