#pragma once
#include <cstdint>
// Mixer: per-section volume / pan and a master bus that tames the mix
// (rumble high-pass, mud cut, low and high shelves, de-hiss low-pass, compressor, limiter).
// JUCE-free so the plugin, the offline renderer and the tests share it.
#include "Engine.h"
#include <array>
#include <atomic>
#include <cmath>
#include <string>
#include <vector>

namespace cp
{
struct MixerSettings
{
    std::array<float, NumSections> volumeDb {};     // -60 .. +6 (−60 = off)
    std::array<float, NumSections> pan {};          // -1 .. +1

    bool masterOn = true;
    float rumbleHz = 35.0f;        // high-pass (20 = off .. 200)
    float lowDb = 0.0f;            // low shelf at 120 Hz, -12 .. +12
    float mudDb = -2.0f;           // bell at 300 Hz, -12 .. +6 (negative cuts boxiness)
    float presenceDb = 0.0f;       // bell at 3 kHz, -12 .. +12
    float airDb = 0.0f;            // high shelf at 9 kHz, -12 .. +12
    float hissHz = 16000.0f;       // low-pass (2 k .. 20 k = off)
    float compThreshDb = -18.0f;   // -48 .. 0
    float compRatio = 2.5f;        // 1 .. 20
    float compAttackMs = 15.0f;
    float compReleaseMs = 180.0f;
    float compMakeupDb = 2.0f;     // 0 .. 18
    bool limiterOn = true;
    float limiterCeilingDb = -1.0f; // -12 .. 0
    float outputDb = 0.0f;         // -24 .. +12
    float width = 1.0f;            // stereo width 0 .. 2
    // v11: Enhancer, a one-knob multiband "make it sound better" stage (before the compressor)
    bool enhOn = true;
    int enhPreset = 0;             // enhancerPresets()
    float enhAmount = 0.4f;        // 0 .. 1
};

/** One Enhancer preset: three bands (split at 220 Hz and 3.2 kHz), each compressed, driven,
    gained and widened. Amount scales every setting from neutral to these values. */
struct EnhancerBand { float threshDb, ratio, gainDb, drive, width; };
struct EnhancerPreset { const char* name; const char* description; EnhancerBand low, mid, high; float airDb; };
const std::vector<EnhancerPreset>& enhancerPresets();
std::vector<std::string> enhancerPresetNames();

inline float dbToGain (float db) { return db <= -59.9f ? 0.0f : std::pow (10.0f, db / 20.0f); }

/** RBJ biquad, transposed direct form II, stereo. */
struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    double zL1 = 0, zL2 = 0, zR1 = 0, zR2 = 0;
    enum Type { HighPass, LowPass, Peak, LowShelf, HighShelf };
    void set (Type t, double sr, double hz, double q, double db);
    void bypass() { b0 = 1; b1 = b2 = a1 = a2 = 0; }
    void reset() { zL1 = zL2 = zR1 = zR2 = 0; }
    inline void process (float& l, float& r)
    {
        double y = b0 * l + zL1; zL1 = b1 * l - a1 * y + zL2; zL2 = b2 * l - a2 * y; l = (float) y;
        y = b0 * r + zR1; zR1 = b1 * r - a1 * y + zR2; zR2 = b2 * r - a2 * y; r = (float) y;
    }
};

/** Peak / gain-reduction readings for the UI (written by the audio thread). */
struct MixerMeters
{
    std::array<std::atomic<float>, NumSections> section {};
    std::atomic<float> masterL { 0 }, masterR { 0 }, gainReductionDb { 0 };
};

/** The Enhancer's DSP: Linkwitz-Riley 3-band split, per-band compressor, saturation and width. */
class Enhancer
{
public:
    void prepare (double sampleRate);
    void reset();
    void process (const MixerSettings& s, float& l, float& r);
    void update (const MixerSettings& s);
private:
    double sr = 44100;
    Biquad lp1a, lp1b, hp1a, hp1b, lp2a, lp2b, hp2a, hp2b, apLa, apLb, apHa, apHb, air;
    struct Band { float thr = 0, ratio = 1, gain = 1, drive = 0, width = 1, env = 0; };
    std::array<Band, 3> band;
    float att = 0, rel = 0;
    int lastPreset = -1; float lastAmount = -1; bool ready = false;
};

class MasterBus
{
public:
    void prepare (double sampleRate);
    void reset();
    /** Processes a stereo block in place. */
    void process (const MixerSettings& s, float* left, float* right, int n, MixerMeters* meters = nullptr);

private:
    void update (const MixerSettings& s);
    double sr = 44100;
    Biquad hp1, hp2, low, mud, presence, air, lp1, lp2;
    float envDb = 0;           // compressor detector (dB above threshold, smoothed)
    float limGain = 1;         // limiter gain
    std::array<float, 64> lookL {}, lookR {};   // limiter look-ahead (≈1.3 ms)
    int lookPos = 0;
    MixerSettings last;
    bool dirty = true;
    float outGainSmoothed = 1;
    uint32_t denormSeed = 12345;
    Enhancer enhancer;
};

/** Gain for a section strip, pan law -3 dB. */
void sectionGains (const MixerSettings& s, int section, float& gl, float& gr);

/** Adds noise far below hearing (about -300 dB) so the filters and reverbs never decay into
    denormal numbers. The plug-in also flushes them in the CPU; the web version (WebAssembly)
    can't, and denormals there make the DSP many times slower. */
inline void antiDenormal (float* l, float* r, int n, uint32_t& seed)
{
    for (int i = 0; i < n; ++i)
    {
        seed = seed * 1664525u + 1013904223u;
        const float d = (float) (int32_t) seed * 4.6566e-25f;
        l[i] += d; r[i] -= d;
    }
}
} // namespace cp
