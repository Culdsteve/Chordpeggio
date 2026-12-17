#include "HybridSynth.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <sstream>
#include <functional>

namespace cp
{
static constexpr double kTwoPi = 6.283185307179586;

// ---------------------------------------------------------------------------
// Parameter (de)serialisation
#define CP_SYNTH_FIELDS(X) \
    X(waveA) X(tableA) X(waveB) X(tableB) X(mixB) X(semiB) X(fineB) X(pulseWidth) X(sub) X(noise) \
    X(fm) X(unison) X(detune) X(filterMode) X(cutoff) X(resonance) X(filterEnv) X(keyTrack) X(drive) \
    X(aA) X(aD) X(aS) X(aR) X(fA) X(fD) X(fS) X(fR) X(lfoRate) X(lfoPitch) X(lfoFilter) \
    X(chorus) X(delay) X(delayTime) X(delayFeedback) X(reverb) X(gain)

std::string SynthParams::toString() const
{
    std::ostringstream os;
#define CP_W(f) os << #f << "=" << (double) f << ";";
    CP_SYNTH_FIELDS (CP_W)
#undef CP_W
    return os.str();
}

SynthParams SynthParams::fromString (const std::string& s)
{
    SynthParams p;
    std::stringstream ss (s);
    std::string item;
    while (std::getline (ss, item, ';'))
    {
        auto eq = item.find ('=');
        if (eq == std::string::npos) continue;
        auto key = item.substr (0, eq);
        double v = std::atof (item.c_str() + eq + 1);
#define CP_R(f) if (key == #f) p.f = (decltype (p.f)) v;
        CP_SYNTH_FIELDS (CP_R)
#undef CP_R
    }
    return p;
}

// ---------------------------------------------------------------------------
const std::vector<SynthPreset>& synthPresets()
{
    static const std::vector<SynthPreset> presets = []
    {
        std::vector<SynthPreset> v;
        auto add = [&] (const char* name, std::function<void (SynthParams&)> f)
        {
            SynthParams p; f (p); v.push_back ({ name, p });
        };
        using W = Wave;
        add ("Init Saw", [] (SynthParams& p) { p.mixB = 0; p.reverb = 0.05f; });
        add ("Glass Pluck", [] (SynthParams& p) {
            p.waveA = (int) W::Table; p.tableA = 0.25f; p.waveB = (int) W::Sine; p.semiB = 12; p.mixB = 0.35f;
            p.fm = 0.25f; p.cutoff = 0.45f; p.filterEnv = 0.45f; p.resonance = 0.25f;
            p.aA = 0.002f; p.aD = 0.45f; p.aS = 0.0f; p.aR = 0.35f; p.fD = 0.3f; p.fS = 0.0f;
            p.delay = 0.25f; p.reverb = 0.3f; });
        add ("Supersaw Pad", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.mixB = 0.5f; p.fineB = 0.1f; p.unison = 4; p.detune = 0.22f;
            p.cutoff = 0.55f; p.filterEnv = 0.15f; p.aA = 0.6f; p.aD = 1.0f; p.aS = 0.85f; p.aR = 1.2f;
            p.fA = 0.8f; p.fD = 1.5f; p.chorus = 0.4f; p.reverb = 0.45f; p.gain = 0.5f; });
        add ("Trance Pluck", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.mixB = 0.5f; p.unison = 3; p.detune = 0.18f;
            p.cutoff = 0.35f; p.filterEnv = 0.55f; p.resonance = 0.3f;
            p.aA = 0.001f; p.aD = 0.3f; p.aS = 0.1f; p.aR = 0.25f; p.fA = 0.001f; p.fD = 0.22f; p.fS = 0.0f;
            p.delay = 0.3f; p.reverb = 0.25f; p.gain = 0.55f; });
        add ("Acid Bass", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.mixB = 0; p.sub = 0.3f; p.cutoff = 0.25f; p.resonance = 0.8f; p.filterEnv = 0.6f;
            p.drive = 0.5f; p.aA = 0.001f; p.aD = 0.2f; p.aS = 0.6f; p.aR = 0.08f; p.fD = 0.18f; p.fS = 0.0f; p.reverb = 0.0f; });
        add ("Sub Bass", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Triangle; p.mixB = 0.3f; p.semiB = 0; p.fineB = 0; p.sub = 0.5f;
            p.cutoff = 0.4f; p.filterEnv = 0; p.aA = 0.005f; p.aD = 0.3f; p.aS = 0.9f; p.aR = 0.1f; p.reverb = 0; });
        add ("Warm Keys", [] (SynthParams& p) {
            p.waveA = (int) W::Triangle; p.waveB = (int) W::Sine; p.semiB = 12; p.mixB = 0.3f; p.fm = 0.1f;
            p.cutoff = 0.5f; p.filterEnv = 0.2f; p.aA = 0.003f; p.aD = 1.2f; p.aS = 0.3f; p.aR = 0.5f;
            p.chorus = 0.3f; p.reverb = 0.25f; });
        add ("FM E-Piano", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Sine; p.semiB = 0; p.fineB = 0; p.mixB = 0.0f; p.fm = 0.45f;
            p.cutoff = 0.8f; p.filterEnv = 0.0f; p.aA = 0.002f; p.aD = 1.5f; p.aS = 0.25f; p.aR = 0.6f;
            p.chorus = 0.35f; p.reverb = 0.25f; });
        add ("Crystal Bell", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Sine; p.semiB = 19; p.fineB = 0.0f; p.mixB = 0.15f; p.fm = 0.6f;
            p.cutoff = 0.9f; p.filterEnv = 0; p.aA = 0.001f; p.aD = 2.0f; p.aS = 0.0f; p.aR = 1.5f;
            p.delay = 0.3f; p.reverb = 0.5f; p.gain = 0.6f; });
        add ("Square Lead", [] (SynthParams& p) {
            p.waveA = (int) W::Square; p.waveB = (int) W::Square; p.fineB = 0.12f; p.mixB = 0.5f; p.pulseWidth = 0.4f;
            p.cutoff = 0.6f; p.filterEnv = 0.25f; p.lfoPitch = 0.15f; p.lfoRate = 5.5f;
            p.aA = 0.01f; p.aD = 0.3f; p.aS = 0.8f; p.aR = 0.2f; p.delay = 0.25f; p.reverb = 0.2f; p.gain = 0.5f; });
        add ("Chip Arp", [] (SynthParams& p) {
            p.waveA = (int) W::Square; p.pulseWidth = 0.25f; p.mixB = 0; p.cutoff = 1.0f; p.filterEnv = 0;
            p.aA = 0.001f; p.aD = 0.15f; p.aS = 0.5f; p.aR = 0.05f; p.reverb = 0.05f; p.gain = 0.45f; });
        add ("Soft Strings", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.fineB = 0.15f; p.mixB = 0.5f; p.unison = 3; p.detune = 0.12f;
            p.cutoff = 0.45f; p.filterEnv = 0.1f; p.aA = 0.4f; p.aD = 0.8f; p.aS = 0.9f; p.aR = 0.9f;
            p.lfoPitch = 0.05f; p.lfoRate = 5; p.chorus = 0.5f; p.reverb = 0.4f; p.gain = 0.5f; });
        add ("Brass Stab", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.fineB = 0.08f; p.mixB = 0.5f; p.unison = 2;
            p.cutoff = 0.35f; p.filterEnv = 0.45f; p.resonance = 0.15f; p.fA = 0.05f; p.fD = 0.35f; p.fS = 0.4f;
            p.aA = 0.02f; p.aD = 0.3f; p.aS = 0.7f; p.aR = 0.2f; p.reverb = 0.2f; });
        add ("Hollow Pad", [] (SynthParams& p) {
            p.waveA = (int) W::Table; p.tableA = 0.4f; p.waveB = (int) W::Triangle; p.semiB = 7; p.mixB = 0.4f;
            p.filterMode = (int) FilterMode::BandPass; p.cutoff = 0.55f; p.resonance = 0.4f; p.lfoFilter = 0.3f; p.lfoRate = 0.3f;
            p.aA = 0.8f; p.aD = 1.0f; p.aS = 0.8f; p.aR = 1.5f; p.chorus = 0.5f; p.reverb = 0.6f; p.gain = 0.8f; });
        add ("Marimba", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Sine; p.semiB = 24; p.fineB = 0; p.mixB = 0.1f; p.fm = 0.3f;
            p.cutoff = 0.7f; p.filterEnv = 0; p.aA = 0.001f; p.aD = 0.4f; p.aS = 0.0f; p.aR = 0.3f; p.reverb = 0.2f; });
        add ("Organ", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Sine; p.semiB = 12; p.fineB = 0; p.mixB = 0.4f; p.sub = 0.35f;
            p.cutoff = 0.85f; p.filterEnv = 0; p.aA = 0.005f; p.aD = 0.1f; p.aS = 1.0f; p.aR = 0.08f;
            p.chorus = 0.45f; p.reverb = 0.2f; });
        add ("Wobble Bass", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Square; p.semiB = -12; p.mixB = 0.4f; p.cutoff = 0.3f; p.resonance = 0.55f;
            p.lfoFilter = 0.8f; p.lfoRate = 3.0f; p.drive = 0.5f; p.aA = 0.005f; p.aS = 0.9f; p.aR = 0.1f; p.reverb = 0; });
        add ("Dream Keys", [] (SynthParams& p) {
            p.waveA = (int) W::Table; p.tableA = 0.15f; p.waveB = (int) W::Sine; p.semiB = 12; p.mixB = 0.3f; p.fm = 0.15f;
            p.cutoff = 0.55f; p.filterEnv = 0.2f; p.aA = 0.01f; p.aD = 1.0f; p.aS = 0.4f; p.aR = 1.0f;
            p.chorus = 0.5f; p.delay = 0.35f; p.reverb = 0.55f; p.gain = 0.65f; });
        add ("Sync-ish Lead", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.semiB = 7; p.mixB = 0.35f; p.fm = 0.35f; p.drive = 0.4f;
            p.cutoff = 0.6f; p.filterEnv = 0.3f; p.aA = 0.005f; p.aS = 0.8f; p.lfoPitch = 0.1f; p.delay = 0.3f; p.reverb = 0.2f; p.gain = 0.5f; });
        add ("Harp", [] (SynthParams& p) {
            p.waveA = (int) W::Triangle; p.waveB = (int) W::Saw; p.mixB = 0.15f; p.semiB = 12;
            p.cutoff = 0.5f; p.filterEnv = 0.35f; p.fD = 0.25f; p.fS = 0;
            p.aA = 0.001f; p.aD = 1.4f; p.aS = 0.0f; p.aR = 0.8f; p.reverb = 0.45f; });
        add ("Noise Sweep", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.mixB = 0; p.noise = 0.6f; p.cutoff = 0.2f; p.resonance = 0.6f; p.filterEnv = 0.6f;
            p.fA = 1.5f; p.fD = 1.0f; p.aA = 0.4f; p.aS = 0.8f; p.aR = 1.0f; p.reverb = 0.5f; p.gain = 0.5f; });
        add ("Reese Bass", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.fineB = 0.25f; p.mixB = 0.5f; p.unison = 2; p.detune = 0.15f;
            p.cutoff = 0.3f; p.filterEnv = 0.1f; p.drive = 0.4f; p.aA = 0.01f; p.aS = 0.9f; p.aR = 0.15f; p.chorus = 0.2f; p.reverb = 0; });
        add ("Flute-ish", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Triangle; p.mixB = 0.3f; p.fineB = 0; p.noise = 0.08f;
            p.cutoff = 0.55f; p.filterEnv = 0.1f; p.lfoPitch = 0.08f; p.lfoRate = 5;
            p.aA = 0.08f; p.aD = 0.3f; p.aS = 0.8f; p.aR = 0.25f; p.reverb = 0.35f; });
        add ("Plucked Saw", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.mixB = 0; p.cutoff = 0.3f; p.filterEnv = 0.5f; p.fD = 0.15f; p.fS = 0;
            p.aA = 0.001f; p.aD = 0.25f; p.aS = 0.0f; p.aR = 0.2f; p.delay = 0.2f; p.reverb = 0.2f; });
        add ("Wavetable Morph", [] (SynthParams& p) {
            p.waveA = (int) W::Table; p.tableA = 0.55f; p.waveB = (int) W::Table; p.tableB = 0.85f; p.semiB = 12; p.mixB = 0.3f;
            p.unison = 2; p.detune = 0.1f; p.cutoff = 0.6f; p.lfoFilter = 0.2f; p.lfoRate = 0.5f;
            p.aA = 0.05f; p.aD = 0.6f; p.aS = 0.6f; p.aR = 0.5f; p.chorus = 0.3f; p.reverb = 0.35f; p.gain = 0.55f; });
        add ("Celesta", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Sine; p.semiB = 12; p.fineB = 0; p.mixB = 0.2f; p.fm = 0.2f;
            p.cutoff = 0.9f; p.filterEnv = 0; p.aA = 0.001f; p.aD = 0.9f; p.aS = 0.0f; p.aR = 0.7f; p.reverb = 0.4f; p.delay = 0.15f; });
        add ("Lo-Fi Keys", [] (SynthParams& p) {
            p.waveA = (int) W::Triangle; p.waveB = (int) W::Square; p.mixB = 0.15f; p.noise = 0.04f; p.drive = 0.35f;
            p.cutoff = 0.4f; p.filterEnv = 0.15f; p.lfoPitch = 0.07f; p.lfoRate = 0.8f;
            p.aA = 0.005f; p.aD = 0.8f; p.aS = 0.35f; p.aR = 0.4f; p.chorus = 0.3f; p.reverb = 0.3f; });
        add ("Big Chords", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Square; p.mixB = 0.35f; p.unison = 3; p.detune = 0.18f;
            p.cutoff = 0.5f; p.filterEnv = 0.25f; p.fD = 0.5f; p.fS = 0.3f;
            p.aA = 0.01f; p.aD = 0.6f; p.aS = 0.7f; p.aR = 0.4f; p.chorus = 0.3f; p.reverb = 0.35f; p.gain = 0.45f; });
        add ("Ambient Drone", [] (SynthParams& p) {
            p.waveA = (int) W::Table; p.tableA = 0.3f; p.waveB = (int) W::Saw; p.semiB = -12; p.mixB = 0.3f; p.unison = 4; p.detune = 0.3f;
            p.cutoff = 0.35f; p.lfoFilter = 0.35f; p.lfoRate = 0.15f; p.aA = 2.0f; p.aD = 2.0f; p.aS = 0.9f; p.aR = 3.0f;
            p.chorus = 0.6f; p.delay = 0.3f; p.reverb = 0.8f; p.gain = 0.5f; });
        add ("Kalimba", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Triangle; p.semiB = 31; p.fineB = 0; p.mixB = 0.08f; p.fm = 0.15f;
            p.cutoff = 0.75f; p.filterEnv = 0; p.aA = 0.001f; p.aD = 0.6f; p.aS = 0; p.aR = 0.4f; p.reverb = 0.3f; });
        add ("Hoover-ish", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Square; p.semiB = -12; p.mixB = 0.45f; p.pulseWidth = 0.3f; p.unison = 4; p.detune = 0.35f;
            p.cutoff = 0.55f; p.lfoPitch = 0.2f; p.lfoRate = 2; p.drive = 0.3f; p.aA = 0.05f; p.aS = 0.8f; p.chorus = 0.4f; p.reverb = 0.3f; p.gain = 0.4f; });
        add ("Clean Sine", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.mixB = 0; p.cutoff = 1.0f; p.filterEnv = 0; p.aA = 0.005f; p.aS = 0.8f; p.reverb = 0.1f; });
        return v;
    }();
    return presets;
}

// ---------------------------------------------------------------------------
float HybridSynth::Env::next (float a, float d, float s, float r, float sampleRate)
{
    auto coef = [&] (float t) { return 1.0f - std::exp (-4.6f / (std::max (t, 0.0005f) * sampleRate)); };
    switch (stage)
    {
        case Attack:
            level += 1.0f / (std::max (a, 0.0005f) * sampleRate);
            if (level >= 1.0f) { level = 1.0f; stage = Decay; }
            break;
        case Decay:
            level += (s - level) * coef (d);
            if (std::abs (level - s) < 1e-4f) { level = s; stage = Sustain; }
            break;
        case Sustain: level = s; break;
        case Release:
            level += (0.0f - level) * coef (r);
            if (level < 1e-4f) { level = 0; stage = Off; }
            break;
        default: level = 0; break;
    }
    return level;
}

HybridSynth::HybridSynth() { prepare (44100, 512); }

void HybridSynth::prepare (double sampleRate, int maxBlock)
{
    sr = sampleRate;
    tmpL.assign ((size_t) std::max (maxBlock, 16), 0.f);
    tmpR.assign ((size_t) std::max (maxBlock, 16), 0.f);
    chorusBuf.assign ((size_t) (sr * 0.05) + 4, 0.f);
    delayL.assign ((size_t) (sr * 2.0) + 4, 0.f);
    delayR.assign ((size_t) (sr * 2.0) + 4, 0.f);
    static const int combSizes[8] = { 1116, 1188, 1277, 1356, 1139, 1211, 1300, 1379 };
    static const int apSizes[4] = { 556, 441, 579, 464 };
    double scale = sr / 44100.0;
    for (int i = 0; i < 8; ++i) { combs[(size_t) i].buf.assign ((size_t) (combSizes[i] * scale) + 1, 0.f); combs[(size_t) i].pos = 0; combs[(size_t) i].store = 0; }
    for (int i = 0; i < 4; ++i) { allpasses[(size_t) i].buf.assign ((size_t) (apSizes[i] * scale) + 1, 0.f); allpasses[(size_t) i].pos = 0; }
    reset();
}

void HybridSynth::reset()
{
    for (auto& v : voices) v = Voice();
    std::fill (chorusBuf.begin(), chorusBuf.end(), 0.f);
    std::fill (delayL.begin(), delayL.end(), 0.f);
    std::fill (delayR.begin(), delayR.end(), 0.f);
    for (auto& c : combs) std::fill (c.buf.begin(), c.buf.end(), 0.f);
    for (auto& a : allpasses) std::fill (a.buf.begin(), a.buf.end(), 0.f);
}

void HybridSynth::allNotesOff()
{
    for (auto& v : voices) { v.held = false; if (v.amp.stage != Env::Off) { v.amp.stage = Env::Release; v.filt.stage = Env::Release; } }
}

void HybridSynth::noteOn (int note, int vel)
{
    Voice* target = nullptr;
    for (auto& v : voices) if (v.amp.stage == Env::Off) { target = &v; break; }
    if (! target)
    {
        // steal the oldest released voice, else the oldest voice
        long long best = -1;
        for (auto& v : voices) if (! v.held && (best < 0 || v.age < best)) { best = v.age; target = &v; }
        if (! target) { for (auto& v : voices) if (! target || v.age < target->age) target = &v; }
    }
    auto& v = *target;
    bool wasSilent = v.amp.stage == Env::Off;
    v.note = note; v.velocity = vel / 127.0f; v.held = true; v.age = ++ageCounter;
    v.amp.stage = Env::Attack; v.filt.stage = Env::Attack;
    if (wasSilent)
    {
        v.amp.level = 0; v.filt.level = 0; v.ic1 = v.ic2 = 0;
        for (size_t i = 0; i < 4; ++i) { v.phaseA[i] = (double) ((ageCounter * 7 + i * 13) % 100) / 100.0; v.phaseB[i] = v.phaseA[i] * 0.5; }
    }
}

void HybridSynth::noteOff (int note)
{
    for (auto& v : voices)
        if (v.held && v.note == note) { v.held = false; v.amp.stage = Env::Release; v.filt.stage = Env::Release; }
}

static inline float polyBlep (double t, double dt)
{
    if (t < dt) { t /= dt; return (float) (t + t - t * t - 1.0); }
    if (t > 1.0 - dt) { t = (t - 1.0) / dt; return (float) (t * t + t + t + 1.0); }
    return 0.f;
}

float HybridSynth::osc (int wave, double ph, double inc, float table, float pw)
{
    ph -= std::floor (ph);
    switch ((Wave) wave)
    {
        case Wave::Sine: return (float) std::sin (kTwoPi * ph);
        case Wave::Saw:  return (float) (2.0 * ph - 1.0) - polyBlep (ph, inc);
        case Wave::Square:
        {
            float v = ph < pw ? 1.f : -1.f;
            v += polyBlep (ph, inc);
            double p2 = ph - pw; if (p2 < 0) p2 += 1.0;
            v -= polyBlep (p2, inc);
            return v;
        }
        case Wave::Triangle: return (float) (ph < 0.5 ? 4.0 * ph - 1.0 : 3.0 - 4.0 * ph);
        case Wave::Table:
        {
            // morph: sine -> triangle -> saw -> square
            float pos = std::clamp (table, 0.f, 1.f) * 3.f;
            int seg = std::min (2, (int) pos);
            float frac = pos - seg;
            static const Wave order[4] = { Wave::Sine, Wave::Triangle, Wave::Saw, Wave::Square };
            float a = osc ((int) order[seg], ph, inc, 0, 0.5f);
            float b = osc ((int) order[seg + 1], ph, inc, 0, 0.5f);
            return a + (b - a) * frac;
        }
        case Wave::Noise:
        {
            noiseSeed = noiseSeed * 196314165u + 907633515u;
            return (float) ((int) (noiseSeed >> 9) - (1 << 22)) / (float) (1 << 22);
        }
        default: return 0.f;
    }
}

void HybridSynth::renderVoice (Voice& v, float* L, float* R, int n)
{
    const auto& p = params;
    const int U = std::clamp (p.unison, 1, 4);
    const float uNorm = 1.0f / std::sqrt ((float) U);
    const float k = 2.0f - 1.96f * std::clamp (p.resonance, 0.f, 1.f);

    for (int i = 0; i < n; ++i)
    {
        double lfo = std::sin (kTwoPi * (lfoPhase + i * p.lfoRate / sr));
        float ampEnv = v.amp.next (p.aA, p.aD, p.aS, p.aR, (float) sr);
        float fEnv = v.filt.next (p.fA, p.fD, p.fS, p.fR, (float) sr);
        if (v.amp.stage == Env::Off) { v.note = -1; return; }

        double baseNote = v.note + p.lfoPitch * lfo;
        float sumL = 0, sumR = 0;
        for (int u = 0; u < U; ++u)
        {
            double spread = U > 1 ? (u / (double) (U - 1) - 0.5) * 2.0 * p.detune : 0.0;
            double fA = 440.0 * std::pow (2.0, (baseNote + spread - 69.0) / 12.0);
            double fB = fA * std::pow (2.0, (p.semiB + p.fineB) / 12.0);
            double incA = fA / sr, incB = fB / sr;
            float b = osc (p.waveB, v.phaseB[(size_t) u], incB, p.tableB, p.pulseWidth);
            float a = osc (p.waveA, v.phaseA[(size_t) u] + p.fm * 0.5 * b, incA, p.tableA, p.pulseWidth);
            v.phaseA[(size_t) u] += incA; if (v.phaseA[(size_t) u] >= 1.0) v.phaseA[(size_t) u] -= 1.0;
            v.phaseB[(size_t) u] += incB; if (v.phaseB[(size_t) u] >= 1.0) v.phaseB[(size_t) u] -= 1.0;
            float s = (1.f - p.mixB) * a + p.mixB * b;
            float pan = U > 1 ? (float) (u / (double) (U - 1)) : 0.5f;
            sumL += s * (1.f - pan * 0.7f);
            sumR += s * (0.3f + pan * 0.7f);
        }
        sumL *= uNorm; sumR *= uNorm;

        double fSub = 440.0 * std::pow (2.0, (baseNote - 12.0 - 69.0) / 12.0);
        float sub = (v.phaseSub < 0.5 ? 1.f : -1.f) * p.sub;
        v.phaseSub += fSub / sr; if (v.phaseSub >= 1.0) v.phaseSub -= 1.0;
        float nz = p.noise > 0 ? osc ((int) Wave::Noise, 0, 0, 0, 0) * p.noise : 0.f;

        float mono = 0.5f * (sumL + sumR) + sub + nz;
        float side = 0.5f * (sumL - sumR);

        // filter (TPT state-variable)
        float c = p.cutoff + p.filterEnv * fEnv + p.keyTrack * (v.note - 60) / 120.f + p.lfoFilter * 0.3f * (float) lfo;
        double hz = std::clamp (20.0 * std::pow (1000.0, (double) std::clamp (c, 0.f, 1.f)), 20.0, std::min (18000.0, sr * 0.45));
        float g = (float) std::tan (3.14159265 * hz / sr);
        float a1 = 1.f / (1.f + g * (g + k)), a2 = g * a1, a3 = g * a2;
        float x = std::tanh (mono * (1.f + p.drive * 4.f)) / (1.f + p.drive);
        float v3 = x - v.ic2;
        float v1 = a1 * v.ic1 + a2 * v3;
        float v2 = v.ic2 + a2 * v.ic1 + a3 * v3;
        v.ic1 = 2 * v1 - v.ic1; v.ic2 = 2 * v2 - v.ic2;
        float y = p.filterMode == (int) FilterMode::LowPass ? v2
                : p.filterMode == (int) FilterMode::BandPass ? v1 * k
                : x - k * v1 - v2;

        // keep a touch of stereo width from the unison (filtered roughly by scaling)
        float amp = ampEnv * (0.25f + 0.75f * v.velocity) * 0.5f;
        float wide = side * std::min (1.f, (float) hz / 4000.f);
        L[i] += (y + wide) * amp;
        R[i] += (y - wide) * amp;
    }
}

void HybridSynth::render (const std::vector<MidiEvent>& events, float* left, float* right, int numSamples)
{
    std::fill (left, left + numSamples, 0.f);
    std::fill (right, right + numSamples, 0.f);
    if ((int) tmpL.size() < numSamples) { tmpL.resize ((size_t) numSamples); tmpR.resize ((size_t) numSamples); }

    int pos = 0;
    size_t ei = 0;
    while (pos < numSamples)
    {
        while (ei < events.size() && events[ei].sampleOffset <= pos)
        {
            auto& e = events[ei++];
            if (e.isNoteOn()) noteOn (e.data1, e.data2);
            else if (e.isNoteOff()) noteOff (e.data1);
            else if ((e.status & 0xF0) == 0xB0 && (e.data1 == 123 || e.data1 == 120)) allNotesOff();
        }
        int end = numSamples;
        if (ei < events.size()) end = std::min (numSamples, std::max (pos + 1, events[ei].sampleOffset));
        int n = end - pos;
        for (auto& v : voices)
            if (v.amp.stage != Env::Off) renderVoice (v, left + pos, right + pos, n);
        lfoPhase += n * params.lfoRate / sr;
        lfoPhase -= std::floor (lfoPhase);
        pos = end;
    }

    // ---- FX ----
    const auto& p = params;
    const int cN = (int) chorusBuf.size();
    const int dN = (int) delayL.size();
    int dSamps = std::clamp ((int) (p.delayTime * sr), 1, dN - 2);
    for (int i = 0; i < numSamples; ++i)
    {
        float l = left[i], r = right[i];

        if (p.chorus > 0.001f)
        {
            chorusBuf[(size_t) chorusPos] = 0.5f * (l + r);
            chorusPhase += 0.35 / sr; if (chorusPhase >= 1) chorusPhase -= 1;
            auto tap = [&] (double ph)
            {
                double d = (0.012 + 0.006 * std::sin (kTwoPi * ph)) * sr;
                double rp = chorusPos - d; while (rp < 0) rp += cN;
                int i0 = (int) rp; float fr = (float) (rp - i0);
                return chorusBuf[(size_t) i0] * (1 - fr) + chorusBuf[(size_t) ((i0 + 1) % cN)] * fr;
            };
            l += tap (chorusPhase) * p.chorus * 0.7f;
            r += tap (chorusPhase + 0.5) * p.chorus * 0.7f;
            chorusPos = (chorusPos + 1) % cN;
        }

        if (p.delay > 0.001f)
        {
            int rp = (delayPos - dSamps + dN) % dN;
            float dl = delayL[(size_t) rp], dr = delayR[(size_t) rp];
            delayL[(size_t) delayPos] = 0.5f * (l + r) * 0.7f + dr * p.delayFeedback; // ping-pong
            delayR[(size_t) delayPos] = dl * p.delayFeedback;
            l += dl * p.delay; r += dr * p.delay;
            delayPos = (delayPos + 1) % dN;
        }

        if (p.reverb > 0.001f)
        {
            float in = (l + r) * 0.015f;
            float outL = 0, outR = 0;
            for (int c = 0; c < 8; ++c)
            {
                auto& cb = combs[(size_t) c];
                float o = cb.buf[(size_t) cb.pos];
                cb.store = o * 0.8f + cb.store * 0.2f;       // damping
                cb.buf[(size_t) cb.pos] = in + cb.store * 0.84f;
                cb.pos = (cb.pos + 1) % (int) cb.buf.size();
                (c < 4 ? outL : outR) += o;
            }
            for (int a = 0; a < 4; ++a)
            {
                auto& ap = allpasses[(size_t) a];
                float& o = a < 2 ? outL : outR;
                float b = ap.buf[(size_t) ap.pos];
                ap.buf[(size_t) ap.pos] = o + b * 0.5f;
                o = b - o;
                ap.pos = (ap.pos + 1) % (int) ap.buf.size();
            }
            l += outL * p.reverb; r += outR * p.reverb;
        }

        left[i] = std::tanh (l * p.gain * 1.4f);
        right[i] = std::tanh (r * p.gain * 1.4f);
    }
}
} // namespace cp
