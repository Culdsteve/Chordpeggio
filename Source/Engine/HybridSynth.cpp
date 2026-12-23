#include "HybridSynth.h"
#include <map>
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
    X(vibDelay) X(pitchEnv) X(pitchTime) X(pluckDecay) X(pluckTone) X(formant) X(vowel) \
    X(chorus) X(delay) X(delayTime) X(delayFeedback) X(reverb) X(roomSize) X(gain) \
    X(grainSize) X(grainDensity) X(grainSpray) X(grainShimmer) \
    X(modalMaterial) X(modalDecay) X(modalDamp) X(modalHardness) X(modalSpread)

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
// v10: harps, lutes, dulcimers, harpsichords, celestas, glockenspiels, chimes and music boxes were
// too bright and cutting. Plucked strings get a darker string and pick; bells and mallets get a
// lower filter ceiling and gentler FM (the FM partials were the shrill part).
static bool isBellLike (const std::string& n)
{
    for (const char* k : { "Bell", "Chime", "Celesta", "Glock", "Music Box", "Kalimba", "Marimba", "Glass", "Crystal",
                           "Dulcimer", "Lyre", "Zither", "Harp", "Lute", "Mandolin", "Kantele", "Harpsichord", "Ocarina" })
        if (n.find (k) != std::string::npos) return true;
    return false;
}

static bool isNewEngine (const SynthParams& p)
{
    for (int w : { p.waveA, p.waveB }) if (w == (int) Wave::Grain || w == (int) Wave::Modal) return true;
    return false;
}

static bool isPluckOrBell (const SynthPreset& sp)
{
    const std::string name = sp.name, cat = sp.category;
    if (name.rfind ("FX ", 0) == 0) return false;
    const auto& p = sp.params;
    if (isNewEngine (p)) return false;   // v12: granular and modal sounds are voiced (and level-matched) as they are
    return p.waveA == (int) Wave::Pluck || p.waveB == (int) Wave::Pluck
        || cat == "Mallets & Bells" || cat == "Plucked" || cat == "Fantasy Instruments" || isBellLike (name);
}

static void tameBrightSounds (std::vector<SynthPreset>& v)
{
    for (auto& sp : v)
    {
        const std::string name = sp.name;
        if (! isPluckOrBell (sp)) continue;
        auto& p = sp.params;
        const bool pluck = p.waveA == (int) Wave::Pluck || p.waveB == (int) Wave::Pluck;
        if (pluck)
        {
            p.pluckTone = 0.12f + 0.6f * p.pluckTone;
            p.cutoff = std::min (p.cutoff, 0.7f);
            if (p.waveB == (int) Wave::Saw || p.waveB == (int) Wave::Square) p.mixB *= 0.55f;
        }
        else
        {
            p.cutoff = std::min (p.cutoff, 0.76f);
            p.fm *= 0.7f;
            if (p.semiB >= 12.0f) p.mixB *= 0.8f;
        }
    }
}

static const std::vector<SynthPreset>& rawSynthPresets()
{
    static const std::vector<SynthPreset> presets = []
    {
        std::vector<SynthPreset> v;
        const char* cat = "";
        auto add = [&] (const char* name, std::function<void (SynthParams&)> f)
        {
            SynthParams p; f (p); v.push_back ({ name, p, cat });
        };
        using W = Wave;
        // ---------------- strings
        cat = "Strings";
        add ("String Ensemble", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.fineB = 0.11f; p.mixB = 0.5f; p.unison = 4; p.detune = 0.14f;
            p.cutoff = 0.5f; p.filterEnv = 0.08f; p.keyTrack = 0.5f; p.aA = 0.35f; p.aD = 0.8f; p.aS = 0.9f; p.aR = 0.8f;
            p.fA = 0.5f; p.fD = 1.0f; p.fS = 0.6f; p.lfoPitch = 0.08f; p.lfoRate = 5.2f; p.vibDelay = 0.6f;
            p.chorus = 0.45f; p.reverb = 0.5f; p.roomSize = 0.75f; p.gain = 0.5f; });
        add ("Violins Legato", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.fineB = 0.07f; p.mixB = 0.45f; p.unison = 3; p.detune = 0.1f;
            p.cutoff = 0.58f; p.filterEnv = 0.05f; p.keyTrack = 0.6f; p.aA = 0.18f; p.aD = 0.5f; p.aS = 0.92f; p.aR = 0.5f;
            p.lfoPitch = 0.12f; p.lfoRate = 5.6f; p.vibDelay = 0.35f; p.chorus = 0.3f; p.reverb = 0.45f; p.roomSize = 0.7f; p.gain = 0.5f; });
        add ("Low Strings", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.semiB = -12; p.fineB = 0.05f; p.mixB = 0.4f; p.unison = 3; p.detune = 0.12f;
            p.cutoff = 0.38f; p.filterEnv = 0.1f; p.keyTrack = 0.3f; p.aA = 0.2f; p.aD = 0.6f; p.aS = 0.9f; p.aR = 0.6f;
            p.lfoPitch = 0.06f; p.lfoRate = 4.8f; p.vibDelay = 0.5f; p.chorus = 0.3f; p.reverb = 0.4f; p.roomSize = 0.7f; p.gain = 0.6f; });
        add ("Spiccato Strings", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.fineB = 0.1f; p.mixB = 0.5f; p.unison = 3; p.detune = 0.12f;
            p.cutoff = 0.42f; p.filterEnv = 0.3f; p.fA = 0.002f; p.fD = 0.12f; p.fS = 0.0f;
            p.aA = 0.004f; p.aD = 0.16f; p.aS = 0.0f; p.aR = 0.12f; p.chorus = 0.25f; p.reverb = 0.4f; p.roomSize = 0.7f; p.gain = 0.6f; });
        add ("Tremolo Strings", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.fineB = 0.12f; p.mixB = 0.5f; p.unison = 4; p.detune = 0.15f;
            p.cutoff = 0.5f; p.lfoFilter = 0.45f; p.lfoRate = 11.0f; p.aA = 0.08f; p.aS = 0.85f; p.aR = 0.5f;
            p.chorus = 0.35f; p.reverb = 0.45f; p.roomSize = 0.75f; p.gain = 0.5f; });
        add ("Pizzicato", [] (SynthParams& p) {
            p.waveA = (int) W::Pluck; p.pluckDecay = 0.12f; p.pluckTone = 0.45f; p.mixB = 0.0f;
            p.cutoff = 0.62f; p.filterEnv = 0.0f; p.aA = 0.001f; p.aD = 0.5f; p.aS = 0.0f; p.aR = 0.25f;
            p.reverb = 0.45f; p.roomSize = 0.7f; p.gain = 0.9f; });
        // ---------------- plucked
        cat = "Plucked";
        add ("Concert Harp", [] (SynthParams& p) {
            p.waveA = (int) W::Pluck; p.pluckDecay = 0.55f; p.pluckTone = 0.55f; p.waveB = (int) W::Sine; p.semiB = 12; p.fineB = 0; p.mixB = 0.08f;
            p.cutoff = 0.75f; p.filterEnv = 0; p.aA = 0.001f; p.aD = 2.5f; p.aS = 0.0f; p.aR = 1.2f;
            p.chorus = 0.15f; p.reverb = 0.5f; p.roomSize = 0.75f; p.gain = 0.85f; });
        add ("Lute", [] (SynthParams& p) {
            p.waveA = (int) W::Pluck; p.pluckDecay = 0.35f; p.pluckTone = 0.7f; p.mixB = 0;
            p.filterMode = (int) FilterMode::LowPass; p.cutoff = 0.62f; p.resonance = 0.25f; p.filterEnv = 0;
            p.aA = 0.001f; p.aD = 1.4f; p.aS = 0.0f; p.aR = 0.5f; p.chorus = 0.2f; p.reverb = 0.3f; p.roomSize = 0.4f; p.gain = 0.9f; });
        add ("Hammered Dulcimer", [] (SynthParams& p) {
            p.waveA = (int) W::Pluck; p.pluckDecay = 0.6f; p.pluckTone = 0.85f; p.unison = 2; p.detune = 0.06f; p.mixB = 0;
            p.cutoff = 0.85f; p.filterEnv = 0; p.aA = 0.001f; p.aD = 2.0f; p.aS = 0.0f; p.aR = 1.0f;
            p.chorus = 0.3f; p.reverb = 0.4f; p.roomSize = 0.5f; p.gain = 0.8f; });
        add ("Harpsichord", [] (SynthParams& p) {
            p.waveA = (int) W::Pluck; p.pluckDecay = 0.4f; p.pluckTone = 0.95f; p.waveB = (int) W::Saw; p.semiB = 12; p.fineB = 0.02f; p.mixB = 0.18f;
            p.cutoff = 0.82f; p.filterEnv = 0.15f; p.fD = 0.2f; p.fS = 0; p.aA = 0.001f; p.aD = 1.2f; p.aS = 0.0f; p.aR = 0.2f;
            p.reverb = 0.3f; p.roomSize = 0.45f; p.gain = 0.7f; });
        add ("Bard's Mandolin", [] (SynthParams& p) {
            p.waveA = (int) W::Pluck; p.pluckDecay = 0.25f; p.pluckTone = 0.8f; p.unison = 2; p.detune = 0.08f; p.mixB = 0;
            p.cutoff = 0.7f; p.aA = 0.001f; p.aD = 0.8f; p.aS = 0.0f; p.aR = 0.3f; p.reverb = 0.3f; p.roomSize = 0.4f; p.gain = 0.85f; });
        add ("Kalimba", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Triangle; p.semiB = 31; p.fineB = 0; p.mixB = 0.08f; p.fm = 0.15f;
            p.cutoff = 0.75f; p.filterEnv = 0; p.aA = 0.001f; p.aD = 0.6f; p.aS = 0; p.aR = 0.4f; p.reverb = 0.35f; });
        // ---------------- mallets & bells
        cat = "Mallets & Bells";
        add ("Celesta", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Sine; p.semiB = 12; p.fineB = 0; p.mixB = 0.2f; p.fm = 0.2f;
            p.cutoff = 0.9f; p.filterEnv = 0; p.aA = 0.001f; p.aD = 0.9f; p.aS = 0.0f; p.aR = 0.7f; p.reverb = 0.45f; p.roomSize = 0.7f; p.delay = 0.12f; });
        add ("Glockenspiel", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Sine; p.semiB = 27; p.fineB = 0.3f; p.mixB = 0.12f; p.fm = 0.35f;
            p.cutoff = 1.0f; p.filterEnv = 0; p.aA = 0.001f; p.aD = 1.4f; p.aS = 0.0f; p.aR = 1.0f; p.reverb = 0.45f; p.roomSize = 0.7f; p.gain = 0.55f; });
        add ("Music Box", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Sine; p.semiB = 24; p.fineB = 0.15f; p.mixB = 0.18f; p.fm = 0.25f;
            p.cutoff = 0.95f; p.filterEnv = 0; p.aA = 0.001f; p.aD = 1.1f; p.aS = 0.0f; p.aR = 0.9f; p.delay = 0.18f; p.delayTime = 0.25f;
            p.reverb = 0.4f; p.roomSize = 0.5f; p.gain = 0.6f; });
        add ("Tubular Bells", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Sine; p.semiB = 15; p.fineB = 0.4f; p.mixB = 0.2f; p.fm = 0.55f;
            p.cutoff = 0.85f; p.filterEnv = 0; p.aA = 0.001f; p.aD = 3.5f; p.aS = 0.0f; p.aR = 2.5f; p.reverb = 0.55f; p.roomSize = 0.9f; p.gain = 0.55f; });
        add ("Crystal Cave", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Sine; p.semiB = 19; p.fineB = 0.0f; p.mixB = 0.15f; p.fm = 0.6f;
            p.cutoff = 0.9f; p.filterEnv = 0; p.aA = 0.001f; p.aD = 2.0f; p.aS = 0.0f; p.aR = 1.5f;
            p.delay = 0.35f; p.delayFeedback = 0.45f; p.reverb = 0.6f; p.roomSize = 0.95f; p.gain = 0.6f; });
        add ("Glass Harmonica", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Sine; p.semiB = 12; p.fineB = 0.05f; p.mixB = 0.3f; p.fm = 0.08f;
            p.cutoff = 0.85f; p.filterEnv = 0; p.aA = 0.25f; p.aD = 1.0f; p.aS = 0.7f; p.aR = 1.2f; p.lfoPitch = 0.04f; p.lfoRate = 4.0f;
            p.chorus = 0.4f; p.reverb = 0.6f; p.roomSize = 0.85f; p.gain = 0.65f; });
        add ("Marimba", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Sine; p.semiB = 24; p.fineB = 0; p.mixB = 0.1f; p.fm = 0.3f;
            p.cutoff = 0.7f; p.filterEnv = 0; p.aA = 0.001f; p.aD = 0.4f; p.aS = 0.0f; p.aR = 0.3f; p.reverb = 0.3f; });
        // ---------------- brass
        cat = "Brass";
        add ("French Horns", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Triangle; p.mixB = 0.35f; p.fineB = 0.05f; p.unison = 2; p.detune = 0.06f;
            p.cutoff = 0.3f; p.filterEnv = 0.22f; p.resonance = 0.1f; p.keyTrack = 0.4f; p.fA = 0.12f; p.fD = 0.6f; p.fS = 0.6f;
            p.aA = 0.09f; p.aD = 0.5f; p.aS = 0.85f; p.aR = 0.45f; p.lfoPitch = 0.04f; p.lfoRate = 4.8f; p.vibDelay = 0.6f;
            p.reverb = 0.5f; p.roomSize = 0.8f; p.gain = 0.6f; });
        add ("Brass Fanfare", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.fineB = 0.08f; p.mixB = 0.5f; p.unison = 3; p.detune = 0.08f;
            p.cutoff = 0.36f; p.filterEnv = 0.4f; p.resonance = 0.15f; p.fA = 0.04f; p.fD = 0.3f; p.fS = 0.45f; p.drive = 0.2f;
            p.aA = 0.02f; p.aD = 0.3f; p.aS = 0.8f; p.aR = 0.25f; p.reverb = 0.45f; p.roomSize = 0.8f; p.gain = 0.55f; });
        add ("Trumpet Herald", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Square; p.pulseWidth = 0.35f; p.mixB = 0.25f;
            p.cutoff = 0.45f; p.filterEnv = 0.35f; p.fA = 0.03f; p.fD = 0.25f; p.fS = 0.55f; p.keyTrack = 0.5f;
            p.aA = 0.02f; p.aD = 0.2f; p.aS = 0.85f; p.aR = 0.18f; p.lfoPitch = 0.06f; p.lfoRate = 5.5f; p.vibDelay = 0.4f;
            p.reverb = 0.4f; p.roomSize = 0.75f; p.gain = 0.5f; });
        add ("Low Brass", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.semiB = -12; p.mixB = 0.35f; p.unison = 2; p.detune = 0.07f;
            p.cutoff = 0.25f; p.filterEnv = 0.3f; p.fA = 0.06f; p.fD = 0.5f; p.fS = 0.4f; p.drive = 0.3f;
            p.aA = 0.05f; p.aD = 0.4f; p.aS = 0.85f; p.aR = 0.35f; p.reverb = 0.4f; p.roomSize = 0.8f; p.gain = 0.65f; });
        // ---------------- woodwinds
        cat = "Woodwinds";
        add ("Flute", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Triangle; p.mixB = 0.25f; p.fineB = 0; p.noise = 0.06f;
            p.cutoff = 0.6f; p.filterEnv = 0.05f; p.lfoPitch = 0.1f; p.lfoRate = 5.0f; p.vibDelay = 0.3f;
            p.aA = 0.06f; p.aD = 0.3f; p.aS = 0.85f; p.aR = 0.2f; p.reverb = 0.4f; p.roomSize = 0.7f; });
        add ("Recorder", [] (SynthParams& p) {
            p.waveA = (int) W::Triangle; p.waveB = (int) W::Sine; p.semiB = 12; p.fineB = 0; p.mixB = 0.15f; p.noise = 0.04f;
            p.cutoff = 0.55f; p.filterEnv = 0; p.aA = 0.03f; p.aD = 0.2f; p.aS = 0.8f; p.aR = 0.12f; p.reverb = 0.3f; p.roomSize = 0.4f; p.gain = 0.65f; });
        add ("Shepherd's Pipe", [] (SynthParams& p) {
            p.waveA = (int) W::Triangle; p.waveB = (int) W::Square; p.pulseWidth = 0.3f; p.mixB = 0.12f; p.noise = 0.09f;
            p.cutoff = 0.5f; p.resonance = 0.2f; p.aA = 0.04f; p.aS = 0.8f; p.aR = 0.18f; p.lfoPitch = 0.14f; p.lfoRate = 5.8f; p.vibDelay = 0.25f;
            p.delay = 0.15f; p.reverb = 0.45f; p.roomSize = 0.6f; p.gain = 0.6f; });
        add ("Oboe", [] (SynthParams& p) {
            p.waveA = (int) W::Square; p.pulseWidth = 0.18f; p.waveB = (int) W::Saw; p.mixB = 0.3f;
            p.filterMode = (int) FilterMode::BandPass; p.cutoff = 0.62f; p.resonance = 0.35f; p.keyTrack = 0.6f;
            p.aA = 0.04f; p.aD = 0.3f; p.aS = 0.85f; p.aR = 0.15f; p.lfoPitch = 0.08f; p.lfoRate = 5.4f; p.vibDelay = 0.35f;
            p.reverb = 0.35f; p.roomSize = 0.65f; p.gain = 0.9f; });
        add ("Clarinet", [] (SynthParams& p) {
            p.waveA = (int) W::Square; p.pulseWidth = 0.5f; p.waveB = (int) W::Sine; p.mixB = 0.2f;
            p.cutoff = 0.42f; p.filterEnv = 0.08f; p.keyTrack = 0.6f; p.aA = 0.04f; p.aD = 0.3f; p.aS = 0.9f; p.aR = 0.15f;
            p.lfoPitch = 0.04f; p.lfoRate = 5; p.vibDelay = 0.5f; p.reverb = 0.35f; p.roomSize = 0.6f; p.gain = 0.65f; });
        add ("Bassoon", [] (SynthParams& p) {
            p.waveA = (int) W::Square; p.pulseWidth = 0.25f; p.waveB = (int) W::Saw; p.mixB = 0.3f;
            p.cutoff = 0.32f; p.resonance = 0.25f; p.keyTrack = 0.4f; p.aA = 0.05f; p.aD = 0.3f; p.aS = 0.85f; p.aR = 0.15f;
            p.reverb = 0.35f; p.roomSize = 0.6f; p.gain = 0.7f; });
        // ---------------- voices
        cat = "Voices & Choir";
        add ("Cathedral Choir", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.fineB = 0.1f; p.mixB = 0.5f; p.unison = 4; p.detune = 0.12f;
            p.cutoff = 0.62f; p.formant = 0.85f; p.vowel = 0.0f; p.aA = 0.45f; p.aD = 0.8f; p.aS = 0.9f; p.aR = 1.0f;
            p.lfoPitch = 0.07f; p.lfoRate = 4.8f; p.vibDelay = 0.5f; p.chorus = 0.5f; p.reverb = 0.6f; p.roomSize = 0.95f; p.gain = 0.6f; });
        add ("Ethereal Choir", [] (SynthParams& p) {
            p.waveA = (int) W::Table; p.tableA = 0.55f; p.waveB = (int) W::Saw; p.fineB = 0.12f; p.mixB = 0.4f; p.unison = 4; p.detune = 0.16f;
            p.cutoff = 0.68f; p.formant = 0.7f; p.vowel = 0.55f; p.aA = 0.9f; p.aD = 1.0f; p.aS = 0.9f; p.aR = 1.8f;
            p.lfoFilter = 0.1f; p.lfoRate = 0.25f; p.chorus = 0.6f; p.delay = 0.2f; p.reverb = 0.7f; p.roomSize = 0.95f; p.gain = 0.6f; });
        add ("Monks' Chant", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.semiB = -12; p.fineB = 0.06f; p.mixB = 0.4f; p.unison = 3; p.detune = 0.08f;
            p.cutoff = 0.45f; p.formant = 0.9f; p.vowel = 0.85f; p.aA = 0.3f; p.aS = 0.9f; p.aR = 0.9f;
            p.chorus = 0.35f; p.reverb = 0.65f; p.roomSize = 0.95f; p.gain = 0.7f; });
        add ("Elven Voices", [] (SynthParams& p) {
            p.waveA = (int) W::Triangle; p.waveB = (int) W::Saw; p.semiB = 12; p.fineB = 0.08f; p.mixB = 0.35f; p.unison = 3; p.detune = 0.1f;
            p.cutoff = 0.7f; p.formant = 0.6f; p.vowel = 0.3f; p.aA = 0.6f; p.aS = 0.85f; p.aR = 1.5f;
            p.lfoPitch = 0.05f; p.lfoRate = 4.5f; p.vibDelay = 0.8f; p.chorus = 0.55f; p.delay = 0.25f; p.reverb = 0.7f; p.roomSize = 0.9f; p.gain = 0.65f; });
        // ---------------- keys, organs, folk
        cat = "Keys, Organ & Folk";
        add ("Pipe Organ", [] (SynthParams& p) {
            p.waveA = (int) W::Square; p.pulseWidth = 0.5f; p.waveB = (int) W::Sine; p.semiB = 12; p.fineB = 0; p.mixB = 0.45f; p.sub = 0.35f;
            p.cutoff = 0.62f; p.filterEnv = 0; p.aA = 0.04f; p.aD = 0.1f; p.aS = 1.0f; p.aR = 0.35f;
            p.reverb = 0.65f; p.roomSize = 1.0f; p.gain = 0.5f; });
        add ("Hurdy-Gurdy", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Square; p.pulseWidth = 0.2f; p.semiB = -12; p.mixB = 0.35f; p.drive = 0.35f;
            p.filterMode = (int) FilterMode::BandPass; p.cutoff = 0.6f; p.resonance = 0.4f; p.lfoFilter = 0.08f; p.lfoRate = 7;
            p.aA = 0.06f; p.aS = 0.9f; p.aR = 0.2f; p.noise = 0.03f; p.reverb = 0.3f; p.roomSize = 0.45f; p.gain = 0.85f; });
        add ("Bagpipe Drone", [] (SynthParams& p) {
            p.waveA = (int) W::Square; p.pulseWidth = 0.15f; p.waveB = (int) W::Saw; p.semiB = -12; p.mixB = 0.4f; p.drive = 0.4f;
            p.filterMode = (int) FilterMode::BandPass; p.cutoff = 0.66f; p.resonance = 0.3f;
            p.aA = 0.05f; p.aS = 1.0f; p.aR = 0.15f; p.reverb = 0.35f; p.roomSize = 0.6f; p.gain = 0.8f; });
        add ("Fireside Piano", [] (SynthParams& p) {
            p.waveA = (int) W::Pluck; p.pluckDecay = 0.65f; p.pluckTone = 0.5f; p.waveB = (int) W::Sine; p.fineB = 0; p.mixB = 0.25f;
            p.cutoff = 0.6f; p.aA = 0.001f; p.aD = 2.5f; p.aS = 0.0f; p.aR = 0.6f; p.chorus = 0.15f; p.reverb = 0.35f; p.roomSize = 0.5f; p.gain = 0.8f; });
        // ---------------- pads & atmospheres
        cat = "Pads & Atmospheres";
        add ("Elven Pad", [] (SynthParams& p) {
            p.waveA = (int) W::Table; p.tableA = 0.4f; p.waveB = (int) W::Triangle; p.semiB = 7; p.mixB = 0.4f; p.unison = 3; p.detune = 0.12f;
            p.cutoff = 0.55f; p.lfoFilter = 0.2f; p.lfoRate = 0.3f; p.aA = 1.0f; p.aD = 1.2f; p.aS = 0.85f; p.aR = 2.0f;
            p.chorus = 0.55f; p.delay = 0.25f; p.reverb = 0.7f; p.roomSize = 0.9f; p.gain = 0.6f; });
        add ("Dark Cathedral", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.semiB = -12; p.mixB = 0.4f; p.unison = 4; p.detune = 0.2f;
            p.cutoff = 0.32f; p.formant = 0.5f; p.vowel = 0.9f; p.lfoFilter = 0.15f; p.lfoRate = 0.12f;
            p.aA = 1.2f; p.aD = 2.0f; p.aS = 0.9f; p.aR = 2.5f; p.chorus = 0.4f; p.reverb = 0.75f; p.roomSize = 1.0f; p.gain = 0.6f; });
        add ("Frozen Wastes", [] (SynthParams& p) {
            p.waveA = (int) W::Table; p.tableA = 0.1f; p.waveB = (int) W::Noise; p.mixB = 0.12f; p.unison = 2; p.detune = 0.1f;
            p.filterMode = (int) FilterMode::BandPass; p.cutoff = 0.7f; p.resonance = 0.5f; p.lfoFilter = 0.3f; p.lfoRate = 0.2f;
            p.aA = 1.5f; p.aS = 0.8f; p.aR = 2.0f; p.delay = 0.3f; p.reverb = 0.75f; p.roomSize = 0.95f; p.gain = 0.75f; });
        add ("Ancient Drone", [] (SynthParams& p) {
            p.waveA = (int) W::Table; p.tableA = 0.3f; p.waveB = (int) W::Saw; p.semiB = -12; p.mixB = 0.3f; p.unison = 4; p.detune = 0.3f;
            p.cutoff = 0.35f; p.lfoFilter = 0.35f; p.lfoRate = 0.15f; p.aA = 2.0f; p.aD = 2.0f; p.aS = 0.9f; p.aR = 3.0f;
            p.chorus = 0.6f; p.delay = 0.3f; p.reverb = 0.8f; p.roomSize = 0.95f; p.gain = 0.5f; });
        add ("Timpani", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Noise; p.mixB = 0.18f; p.sub = 0.2f;
            p.cutoff = 0.3f; p.filterEnv = 0.25f; p.fA = 0.001f; p.fD = 0.15f; p.fS = 0.0f;
            p.aA = 0.001f; p.aD = 0.9f; p.aS = 0.0f; p.aR = 0.8f; p.lfoPitch = 0; p.reverb = 0.5f; p.roomSize = 0.85f; p.gain = 0.9f; });
        // ---------------- ambient & cutscene
        cat = "Ambient & Cutscene";
        add ("Cutscene Strings Swell", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.fineB = 0.12f; p.mixB = 0.5f; p.unison = 4; p.detune = 0.16f;
            p.cutoff = 0.32f; p.filterEnv = 0.3f; p.fA = 2.5f; p.fD = 2.0f; p.fS = 0.8f; p.fR = 3.0f;
            p.aA = 2.2f; p.aD = 1.5f; p.aS = 0.9f; p.aR = 3.0f; p.lfoPitch = 0.06f; p.lfoRate = 4.6f; p.vibDelay = 1.5f;
            p.chorus = 0.5f; p.reverb = 0.7f; p.roomSize = 0.95f; p.gain = 0.55f; });
        add ("Misty Vale", [] (SynthParams& p) {
            p.waveA = (int) W::Table; p.tableA = 0.2f; p.waveB = (int) W::Noise; p.mixB = 0.1f; p.unison = 3; p.detune = 0.14f;
            p.cutoff = 0.45f; p.lfoFilter = 0.25f; p.lfoRate = 0.08f; p.formant = 0.35f; p.vowel = 0.4f;
            p.aA = 3.0f; p.aD = 2.0f; p.aS = 0.85f; p.aR = 4.0f; p.chorus = 0.6f; p.delay = 0.3f; p.delayTime = 0.6f;
            p.delayFeedback = 0.55f; p.reverb = 0.8f; p.roomSize = 1.0f; p.gain = 0.6f; });
        add ("Starlit Sky", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Sine; p.semiB = 19; p.fineB = 0.1f; p.mixB = 0.25f; p.fm = 0.2f; p.unison = 2; p.detune = 0.08f;
            p.cutoff = 0.85f; p.filterEnv = 0; p.aA = 1.2f; p.aD = 2.0f; p.aS = 0.6f; p.aR = 4.0f;
            p.chorus = 0.5f; p.delay = 0.45f; p.delayTime = 0.75f; p.delayFeedback = 0.6f; p.reverb = 0.8f; p.roomSize = 1.0f; p.gain = 0.6f; });
        add ("Ancient Ruins Pad", [] (SynthParams& p) {
            p.waveA = (int) W::Table; p.tableA = 0.45f; p.waveB = (int) W::Table; p.tableB = 0.8f; p.semiB = 7; p.mixB = 0.35f; p.unison = 4; p.detune = 0.2f;
            p.filterMode = (int) FilterMode::BandPass; p.cutoff = 0.5f; p.resonance = 0.35f; p.lfoFilter = 0.3f; p.lfoRate = 0.1f;
            p.aA = 2.5f; p.aS = 0.9f; p.aR = 4.0f; p.chorus = 0.5f; p.reverb = 0.8f; p.roomSize = 0.95f; p.gain = 0.75f; });
        add ("Memory Flashback", [] (SynthParams& p) {
            p.waveA = (int) W::Pluck; p.pluckDecay = 0.8f; p.pluckTone = 0.4f; p.waveB = (int) W::Sine; p.semiB = 12; p.fineB = 0.2f; p.mixB = 0.3f;
            p.cutoff = 0.55f; p.lfoPitch = 0.12f; p.lfoRate = 0.6f; p.aA = 0.001f; p.aD = 3.0f; p.aS = 0.0f; p.aR = 2.0f;
            p.chorus = 0.7f; p.delay = 0.45f; p.delayTime = 0.5f; p.delayFeedback = 0.6f; p.reverb = 0.75f; p.roomSize = 0.95f; p.gain = 0.8f; });
        add ("Dream Sequence", [] (SynthParams& p) {
            p.waveA = (int) W::Triangle; p.waveB = (int) W::Sine; p.semiB = 12; p.mixB = 0.4f; p.unison = 3; p.detune = 0.25f;
            p.cutoff = 0.6f; p.lfoPitch = 0.2f; p.lfoRate = 0.25f; p.aA = 1.5f; p.aS = 0.8f; p.aR = 3.5f;
            p.chorus = 0.8f; p.delay = 0.4f; p.delayTime = 0.66f; p.delayFeedback = 0.6f; p.reverb = 0.85f; p.roomSize = 1.0f; p.gain = 0.6f; });
        add ("Sunrise Over the Kingdom", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Triangle; p.semiB = 12; p.mixB = 0.35f; p.unison = 4; p.detune = 0.12f;
            p.cutoff = 0.2f; p.filterEnv = 0.5f; p.fA = 4.0f; p.fD = 2.0f; p.fS = 0.9f; p.fR = 3.0f;
            p.aA = 2.5f; p.aS = 0.9f; p.aR = 3.0f; p.chorus = 0.5f; p.reverb = 0.7f; p.roomSize = 0.9f; p.gain = 0.55f; });
        add ("Celestial Choir Pad", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Table; p.tableB = 0.5f; p.semiB = 12; p.fineB = 0.1f; p.mixB = 0.4f; p.unison = 4; p.detune = 0.18f;
            p.cutoff = 0.7f; p.formant = 0.75f; p.vowel = 0.15f; p.lfoFilter = 0.1f; p.lfoRate = 0.15f;
            p.aA = 2.0f; p.aS = 0.9f; p.aR = 4.0f; p.chorus = 0.6f; p.delay = 0.2f; p.reverb = 0.85f; p.roomSize = 1.0f; p.gain = 0.6f; });
        add ("Underworld Drone", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Square; p.semiB = -12; p.fineB = 0.3f; p.mixB = 0.45f; p.unison = 4; p.detune = 0.35f; p.sub = 0.4f;
            p.cutoff = 0.22f; p.resonance = 0.4f; p.lfoFilter = 0.4f; p.lfoRate = 0.07f; p.drive = 0.4f;
            p.aA = 3.0f; p.aS = 1.0f; p.aR = 5.0f; p.formant = 0.3f; p.vowel = 1.0f; p.reverb = 0.8f; p.roomSize = 1.0f; p.gain = 0.6f; });
        add ("Sorrowful Wind", [] (SynthParams& p) {
            p.waveA = (int) W::Noise; p.waveB = (int) W::Sine; p.mixB = 0.15f;
            p.filterMode = (int) FilterMode::BandPass; p.cutoff = 0.55f; p.resonance = 0.85f; p.keyTrack = 1.0f; p.lfoFilter = 0.35f; p.lfoRate = 0.2f;
            p.aA = 2.0f; p.aS = 0.8f; p.aR = 3.0f; p.reverb = 0.8f; p.roomSize = 1.0f; p.gain = 1.2f; });
        add ("Fog Bells", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Sine; p.semiB = 15; p.fineB = 0.45f; p.mixB = 0.2f; p.fm = 0.45f;
            p.cutoff = 0.65f; p.aA = 0.01f; p.aD = 5.0f; p.aS = 0.0f; p.aR = 5.0f;
            p.chorus = 0.4f; p.delay = 0.35f; p.delayTime = 0.9f; p.delayFeedback = 0.55f; p.reverb = 0.85f; p.roomSize = 1.0f; p.gain = 0.6f; });
        add ("Ocean of Stars", [] (SynthParams& p) {
            p.waveA = (int) W::Table; p.tableA = 0.05f; p.waveB = (int) W::Sine; p.semiB = 24; p.mixB = 0.2f; p.unison = 4; p.detune = 0.1f;
            p.cutoff = 0.75f; p.lfoFilter = 0.15f; p.lfoRate = 0.12f; p.aA = 2.5f; p.aS = 0.85f; p.aR = 5.0f;
            p.chorus = 0.7f; p.delay = 0.5f; p.delayTime = 1.0f; p.delayFeedback = 0.65f; p.reverb = 0.9f; p.roomSize = 1.0f; p.gain = 0.55f; });
        // ---------------- magic sound effects
        cat = "Magic Sound Effects";
        add ("FX Spell Cast", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Sine; p.semiB = 7; p.mixB = 0.4f; p.fm = 0.3f; p.unison = 3; p.detune = 0.3f;
            p.pitchEnv = -24; p.pitchTime = 0.35f; p.cutoff = 0.3f; p.filterEnv = 0.6f; p.fA = 0.2f; p.fD = 0.6f; p.fS = 0.2f; p.resonance = 0.5f;
            p.aA = 0.05f; p.aD = 0.8f; p.aS = 0.3f; p.aR = 1.2f; p.delay = 0.35f; p.delayTime = 0.25f; p.reverb = 0.6f; p.roomSize = 0.9f; p.gain = 0.55f; });
        add ("FX Fairy Sparkle", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Sine; p.semiB = 31; p.fineB = 0.2f; p.mixB = 0.2f; p.fm = 0.4f;
            p.pitchEnv = 12; p.pitchTime = 0.06f; p.cutoff = 1.0f; p.filterEnv = 0;
            p.aA = 0.001f; p.aD = 0.4f; p.aS = 0.0f; p.aR = 0.5f; p.delay = 0.45f; p.delayTime = 0.18f; p.delayFeedback = 0.6f;
            p.reverb = 0.6f; p.roomSize = 0.9f; p.gain = 0.55f; });
        add ("FX Healing Light", [] (SynthParams& p) {
            p.waveA = (int) W::Table; p.tableA = 0.1f; p.waveB = (int) W::Sine; p.semiB = 12; p.mixB = 0.4f; p.unison = 4; p.detune = 0.12f;
            p.pitchEnv = -5; p.pitchTime = 1.2f; p.cutoff = 0.4f; p.filterEnv = 0.45f; p.fA = 1.0f; p.fS = 0.6f;
            p.formant = 0.4f; p.vowel = 0.1f; p.aA = 0.6f; p.aS = 0.8f; p.aR = 2.5f; p.chorus = 0.6f; p.delay = 0.3f; p.reverb = 0.8f; p.roomSize = 1.0f; p.gain = 0.6f; });
        add ("FX Portal Swirl", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Noise; p.mixB = 0.25f; p.unison = 4; p.detune = 0.6f;
            p.filterMode = (int) FilterMode::BandPass; p.cutoff = 0.5f; p.resonance = 0.75f; p.lfoFilter = 0.8f; p.lfoRate = 3.5f;
            p.lfoPitch = 0.5f; p.pitchEnv = -12; p.pitchTime = 2.0f;
            p.aA = 0.06f; p.aD = 0.4f; p.aS = 0.7f; p.aR = 1.5f; p.chorus = 0.7f; p.delay = 0.3f; p.reverb = 0.7f; p.roomSize = 1.0f; p.gain = 0.7f; });
        add ("FX Teleport Zap", [] (SynthParams& p) {
            p.waveA = (int) W::Square; p.pulseWidth = 0.2f; p.waveB = (int) W::Saw; p.semiB = 12; p.mixB = 0.3f; p.fm = 0.5f;
            p.pitchEnv = 36; p.pitchTime = 0.25f; p.cutoff = 0.8f; p.filterEnv = -0.3f; p.fD = 0.3f; p.fS = 0;
            p.aA = 0.001f; p.aD = 0.35f; p.aS = 0.0f; p.aR = 0.3f; p.delay = 0.3f; p.delayTime = 0.12f; p.reverb = 0.5f; p.gain = 0.45f; });
        add ("FX Ice Shards", [] (SynthParams& p) {
            p.waveA = (int) W::Pluck; p.pluckDecay = 0.3f; p.pluckTone = 1.0f; p.waveB = (int) W::Sine; p.semiB = 26; p.fineB = 0.4f; p.mixB = 0.3f;
            p.pitchEnv = 7; p.pitchTime = 0.03f; p.filterMode = (int) FilterMode::HighPass; p.cutoff = 0.45f;
            p.aA = 0.001f; p.aD = 0.6f; p.aS = 0.0f; p.aR = 0.6f; p.delay = 0.4f; p.delayTime = 0.15f; p.delayFeedback = 0.5f;
            p.reverb = 0.65f; p.roomSize = 0.9f; p.gain = 0.9f; });
        add ("FX Fireball Whoosh", [] (SynthParams& p) {
            p.waveA = (int) W::Noise; p.waveB = (int) W::Saw; p.semiB = -24; p.mixB = 0.2f; p.sub = 0.2f; p.drive = 0.5f;
            p.filterMode = (int) FilterMode::BandPass; p.cutoff = 0.2f; p.resonance = 0.4f; p.filterEnv = 0.6f; p.fA = 0.35f; p.fD = 0.8f; p.fS = 0.0f;
            p.pitchEnv = 12; p.pitchTime = 0.8f; p.aA = 0.25f; p.aD = 0.9f; p.aS = 0.0f; p.aR = 0.8f; p.reverb = 0.5f; p.roomSize = 0.8f; p.gain = 0.9f; });
        add ("FX Thunder Strike", [] (SynthParams& p) {
            p.waveA = (int) W::Noise; p.waveB = (int) W::Sine; p.semiB = -24; p.mixB = 0.25f; p.sub = 0.5f; p.drive = 0.7f;
            p.cutoff = 0.5f; p.filterEnv = 0.4f; p.fA = 0.001f; p.fD = 0.3f; p.fS = 0.15f; p.fR = 2.0f; p.keyTrack = 0;
            p.pitchEnv = -12; p.pitchTime = 1.5f; p.aA = 0.001f; p.aD = 2.5f; p.aS = 0.0f; p.aR = 2.5f; p.reverb = 0.7f; p.roomSize = 1.0f; p.gain = 1.0f; });
        add ("FX Magic Riser", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Noise; p.mixB = 0.2f; p.unison = 4; p.detune = 0.25f;
            p.pitchEnv = -36; p.pitchTime = 4.0f; p.cutoff = 0.15f; p.filterEnv = 0.7f; p.fA = 4.0f; p.fS = 1.0f; p.resonance = 0.5f;
            p.aA = 3.0f; p.aS = 1.0f; p.aR = 1.0f; p.chorus = 0.5f; p.reverb = 0.6f; p.roomSize = 0.95f; p.gain = 0.55f; });
        add ("FX Level Up Chime", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Sine; p.semiB = 12; p.mixB = 0.35f; p.fm = 0.25f;
            p.pitchEnv = -1; p.pitchTime = 0.04f; p.cutoff = 1.0f; p.filterEnv = 0;
            p.aA = 0.001f; p.aD = 1.2f; p.aS = 0.0f; p.aR = 1.0f; p.delay = 0.3f; p.delayTime = 0.2f; p.reverb = 0.5f; p.roomSize = 0.8f; p.gain = 0.6f; });
        add ("FX Treasure Shimmer", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Triangle; p.semiB = 24; p.fineB = 0.12f; p.mixB = 0.3f; p.fm = 0.3f; p.unison = 3; p.detune = 0.1f;
            p.lfoPitch = 0.3f; p.lfoRate = 9.0f; p.cutoff = 0.95f; p.aA = 0.4f; p.aD = 1.5f; p.aS = 0.4f; p.aR = 2.0f;
            p.chorus = 0.5f; p.delay = 0.5f; p.delayTime = 0.15f; p.delayFeedback = 0.65f; p.reverb = 0.75f; p.roomSize = 1.0f; p.gain = 0.5f; });
        add ("FX Curse", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.semiB = 1; p.fineB = 0.2f; p.mixB = 0.5f; p.unison = 4; p.detune = 0.5f;
            p.pitchEnv = 7; p.pitchTime = 2.5f; p.cutoff = 0.4f; p.resonance = 0.6f; p.lfoFilter = 0.5f; p.lfoRate = 5.0f;
            p.formant = 0.6f; p.vowel = 0.9f; p.drive = 0.4f; p.aA = 0.5f; p.aS = 0.9f; p.aR = 2.0f; p.reverb = 0.7f; p.roomSize = 1.0f; p.gain = 0.6f; });
        add ("FX Summoning Rumble", [] (SynthParams& p) {
            p.waveA = (int) W::Noise; p.waveB = (int) W::Saw; p.semiB = -24; p.mixB = 0.5f; p.sub = 0.6f; p.drive = 0.6f;
            p.cutoff = 0.15f; p.filterEnv = 0.35f; p.fA = 3.0f; p.fS = 0.8f; p.keyTrack = 0; p.lfoFilter = 0.3f; p.lfoRate = 6.0f;
            p.pitchEnv = -7; p.pitchTime = 3.0f; p.aA = 2.0f; p.aS = 1.0f; p.aR = 3.0f; p.reverb = 0.7f; p.roomSize = 1.0f; p.gain = 0.8f; });
        add ("FX Wind Gust", [] (SynthParams& p) {
            p.waveA = (int) W::Noise; p.mixB = 0.0f; p.filterMode = (int) FilterMode::BandPass; p.cutoff = 0.4f; p.resonance = 0.6f;
            p.filterEnv = 0.35f; p.fA = 1.2f; p.fD = 1.5f; p.fS = 0.1f; p.keyTrack = 0.5f; p.lfoFilter = 0.2f; p.lfoRate = 0.7f;
            p.aA = 1.0f; p.aD = 1.5f; p.aS = 0.2f; p.aR = 2.0f; p.reverb = 0.6f; p.roomSize = 0.9f; p.gain = 1.1f; });
        add ("FX Item Pickup", [] (SynthParams& p) {
            p.waveA = (int) W::Triangle; p.waveB = (int) W::Square; p.pulseWidth = 0.25f; p.semiB = 12; p.mixB = 0.2f;
            p.pitchEnv = -12; p.pitchTime = 0.05f; p.cutoff = 0.9f; p.aA = 0.001f; p.aD = 0.25f; p.aS = 0.0f; p.aR = 0.2f;
            p.delay = 0.2f; p.delayTime = 0.1f; p.reverb = 0.35f; p.gain = 0.55f; });
#include "SynthPresetsExtra.inc"
#include "SynthPresetsV5.inc"
#include "SynthPresetsV9.inc"
#include "SynthPresetsV11.inc"
#include "SynthPresetsV12.inc"
        regroupByCategory (v);
        tameBrightSounds (v);
        return v;
    }();
    return presets;
}

// Loudness trims measured by Tools/measure_loudness.cpp: each preset's gain is scaled so all
// of them play at about the same level (the loud brass, drums and FX came out much louder).
struct LoudnessTrim { const char* name; float trim; };
static const LoudnessTrim kLoudness[] = {
#include "SynthLoudness.inc"
    { nullptr, 1.0f }
};

const std::vector<SynthPreset>& synthPresets (bool normalized)
{
    if (! normalized) return rawSynthPresets();
    static const std::vector<SynthPreset> presets = []
    {
        auto v = rawSynthPresets();
        for (auto& sp : v)
        {
            for (auto* t = kLoudness; t->name != nullptr; ++t)
                if (std::string (t->name) == sp.name) { sp.params.gain *= t->trim; break; }
            // v10: plucks and bells are matched by their loudest moment, then sit a further
            // 3.5 dB back: their attack cuts through a mix far more than a held pad does
            if (isPluckOrBell (sp) && (sp.params.waveA == (int) Wave::Pluck || sp.params.waveB == (int) Wave::Pluck
                                       || std::string (sp.category) != "Fantasy Instruments" || isBellLike (sp.name)))
                sp.params.gain *= 0.67f;
            // long releases sounded like stuck notes once the key was let go
            sp.params.aR = std::min (sp.params.aR, isNewEngine (sp.params) ? 6.0f : 2.5f);   // v12: a bell rings on
            sp.params.delayFeedback = std::min (sp.params.delayFeedback, 0.55f);
        }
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
    const size_t ksSize = (size_t) (sr / 20.0) + 8;          // lowest plucked pitch ~20 Hz
    for (auto& v : voices) { v = Voice(); v.ks.assign (ksSize, 0.f); }
    dynTarget = -1; dynCur = 0.78f; exprTarget = exprCur = 1;
    std::fill (chorusBuf.begin(), chorusBuf.end(), 0.f);
    std::fill (delayL.begin(), delayL.end(), 0.f);
    std::fill (delayR.begin(), delayR.end(), 0.f);
    for (auto& c : combs) std::fill (c.buf.begin(), c.buf.end(), 0.f);
    for (auto& a : allpasses) std::fill (a.buf.begin(), a.buf.end(), 0.f);
    for (auto& f : formantState) f = Svf();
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
    v.t = 0;
    {
        // instrument behaviour: soft bows start slower, loud brass is brighter and scoops into pitch...
        const float vl = v.velocity;
        v.attackScale = 1; v.releaseScale = 1; v.scoop = 0; v.scoopTime = 0.05f; v.bright = 0;
        switch (behavior)
        {
            case 1: v.attackScale = 1.0f + (1.0f - vl) * 1.4f; v.releaseScale = 1.15f; v.bright = (vl - 0.6f) * 0.12f; break;
            case 2: v.attackScale = 1.3f - vl * 0.6f; v.scoop = -(0.25f + (1.0f - vl) * 0.5f); v.scoopTime = 0.045f; v.bright = (vl - 0.55f) * 0.35f; break;
            case 3: v.attackScale = 1.0f + (1.0f - vl) * 0.6f; v.scoop = -0.12f; v.scoopTime = 0.03f; v.bright = (vl - 0.6f) * 0.18f; break;
            case 4: v.attackScale = 0.5f; v.releaseScale = 0.6f; v.bright = (vl - 0.5f) * 0.3f; break;
            default: break;
        }
    }
    if (params.waveA == (int) Wave::Pluck || params.waveB == (int) Wave::Pluck)
    {
        // Karplus-Strong excitation: a noise burst, low-passed by the tone control
        double f = std::max (22.0, 440.0 * std::pow (2.0, (note - 69.0) / 12.0));   // fits the preallocated string
        float tone = std::clamp (params.pluckTone, 0.f, 1.f);
        float lpCoef = 0.05f + (1.0f - tone) * 0.6f;                   // string damping filter
        v.ksD = std::max (2.0, sr / f - lpCoef / (1.0f - lpCoef) - 0.5);
        size_t need = (size_t) v.ksD + 4;
        if (v.ks.size() < need) v.ks.assign (std::max (need, (size_t) 64), 0.f);
        float st = 0, exLp = 0.15f + tone * 0.8f;
        for (size_t i = 0; i < v.ks.size(); ++i)
        {
            noiseSeed = noiseSeed * 196314165u + 907633515u;
            float nz = (float) ((int) (noiseSeed >> 9) - (1 << 22)) / (float) (1 << 22);
            st += (nz - st) * exLp;
            v.ks[i] = i < need ? st * (0.6f + 0.4f * vel / 127.0f) : 0.f;
        }
        v.ksW = (int) need - 1;
        v.ksLp = 0;
    }
    if (params.waveA == (int) Wave::Modal || params.waveB == (int) Wave::Modal)
        startModal (v, note + (params.waveA == (int) Wave::Modal ? 0.0 : params.semiB + params.fineB));
    if (params.waveA == (int) Wave::Grain || params.waveB == (int) Wave::Grain)
    {
        for (auto& g : v.grains) g.on = false;
        v.grainWait = 0;
    }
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


// ---------------------------------------------------------------------------
// v12: granular and modal synthesis
float HybridSynth::rnd()
{
    noiseSeed = noiseSeed * 196314165u + 907633515u;
    return (float) ((int) (noiseSeed >> 9) - (1 << 22)) / (float) (1 << 22);
}

namespace
{
struct MaterialDef { int n; float ratio[12]; float amp[12]; };
// partial frequencies (relative to the note) and levels of each struck object
const MaterialDef& material (int m)
{
    static const MaterialDef defs[(int) ModalMaterial::NumMaterials] = {
        // wood bar (marimba, xylophone): tuned bar, few strong partials
        { 4, { 1.0f, 3.99f, 10.65f, 20.8f }, { 1.0f, 0.38f, 0.12f, 0.04f } },
        // bell: hum (octave below), prime, minor third, fifth, nominal, and upper partials
        { 10, { 0.5f, 1.0f, 1.183f, 1.506f, 2.0f, 2.514f, 2.662f, 3.011f, 4.166f, 5.433f },
              { 0.55f, 1.0f, 0.62f, 0.4f, 0.65f, 0.3f, 0.26f, 0.22f, 0.14f, 0.08f } },
        // glass / celesta / singing bowl
        { 5, { 1.0f, 2.756f, 5.404f, 8.933f, 13.34f }, { 1.0f, 0.45f, 0.22f, 0.1f, 0.05f } },
        // gong / metal plate: dense and inharmonic
        { 12, { 1.0f, 1.42f, 1.79f, 2.31f, 2.66f, 3.17f, 3.73f, 4.41f, 5.08f, 5.82f, 6.63f, 7.51f },
              { 1.0f, 0.85f, 0.8f, 0.7f, 0.62f, 0.55f, 0.48f, 0.4f, 0.34f, 0.28f, 0.22f, 0.18f } },
        // timpani / drum membrane (the tuned principal mode and its neighbours)
        { 9, { 1.0f, 1.504f, 1.742f, 2.0f, 2.245f, 2.494f, 2.8f, 2.92f, 3.15f },
             { 1.0f, 0.7f, 0.45f, 0.5f, 0.35f, 0.28f, 0.2f, 0.18f, 0.12f } },
        // tine / kalimba / music-box comb
        { 4, { 1.0f, 5.9f, 9.1f, 16.7f }, { 1.0f, 0.25f, 0.1f, 0.06f } },
        // v13: plucked string (harp, lute, dulcimer, harpsichord): harmonic partials, plucked near the end
        { 12, { 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f, 8.0f, 9.0f, 10.0f, 11.0f, 12.0f },
              { 1.0f, 0.82f, 0.62f, 0.46f, 0.33f, 0.22f, 0.13f, 0.05f, 0.06f, 0.08f, 0.07f, 0.05f } },
    };
    return defs[std::clamp (m, 0, (int) ModalMaterial::NumMaterials - 1)];
}
} // namespace

void HybridSynth::startModal (Voice& v, double note)
{
    const auto& p = params;
    const auto& md = material (p.modalMaterial);
    const double f0 = 440.0 * std::pow (2.0, (note - 69.0) / 12.0);
    const double baseT = 0.15 * std::pow (14.0 / 0.15, (double) std::clamp (p.modalDecay, 0.f, 1.f));
    const float stretch = 1.0f + std::clamp (p.modalSpread, 0.f, 1.f) * 0.09f;
    v.modes = 0;
    for (int k = 0; k < md.n && v.modes < Voice::kModes; ++k)
    {
        const double r = std::pow ((double) md.ratio[k], (double) stretch);
        const double f = f0 * r;
        if (f > sr * 0.42 || f < 20.0) continue;
        const double w = kTwoPi * f / sr;
        const double t60 = baseT / (1.0 + std::clamp (p.modalDamp, 0.f, 1.f) * 2.5 * std::max (0.0, r - 1.0)) * (r < 1.0 ? 1.4 : 1.0);
        const double rad = std::exp (-6.9078 / (std::max (0.02, t60) * sr));
        const int m = v.modes++;
        v.mB1[(size_t) m] = (float) (2.0 * rad * std::cos (w));
        v.mB2[(size_t) m] = (float) (-rad * rad);
        // impulse response peaks at about 1 / sin(w): scale the input so every mode starts at its level
        v.mG[(size_t) m] = md.amp[k] * (float) std::sin (w);
        v.mY1[(size_t) m] = v.mY2[(size_t) m] = 0;   // a new strike; the old ring was cut by the envelope anyway
    }
    // the mallet: a short half-sine push; harder = shorter = brighter
    const float hard = std::clamp (p.modalHardness, 0.f, 1.f);
    v.exciteLen = std::max (2, (int) (sr * (0.0004 + (1.0 - hard) * 0.007)));
    v.exciteLeft = v.exciteLen;
    v.exciteLp = 0;
}

float HybridSynth::modalSample (Voice& v)
{
    float x = 0;
    if (v.exciteLeft > 0)
    {
        const float ph = 1.0f - (float) v.exciteLeft / (float) v.exciteLen;
        const float hard = std::clamp (params.modalHardness, 0.f, 1.f);
        x = std::sin (3.14159265f * ph) * (1.0f + rnd() * (0.15f + 0.5f * hard)) * (0.4f + 0.6f * v.velocity);
        x *= 6.0f / std::sqrt ((float) v.exciteLen);   // the same push from a soft or a hard mallet
        --v.exciteLeft;
    }
    float y = 0;
    for (int m = 0; m < v.modes; ++m)
    {
        const size_t i = (size_t) m;
        // a mode that has died away stays silent: skip it (and never let it decay into denormal
        // numbers, which are very slow where the CPU can't flush them, e.g. the web version)
        if (x == 0.0f && v.mY1[i] == 0.0f && v.mY2[i] == 0.0f) continue;
        float o = v.mB1[i] * v.mY1[i] + v.mB2[i] * v.mY2[i] + v.mG[i] * x;
        if (std::abs (o) < 1.0e-12f) o = 0.0f;   // -240 dB
        v.mY2[i] = v.mY1[i]; v.mY1[i] = o;
        y += o;
    }
    return y * 0.12f;
}

void HybridSynth::grainCloud (Voice& v, double baseNote, float& outL, float& outR)
{
    const auto& p = params;
    const double density = 4.0 + 86.0 * std::pow ((double) std::clamp (p.grainDensity, 0.f, 1.f), 1.5);
    const double lenS = 0.015 + 0.385 * std::pow ((double) std::clamp (p.grainSize, 0.f, 1.f), 1.6);
    const float spray = std::clamp (p.grainSpray, 0.f, 1.f);
    v.grainWait -= 1.0;
    if (v.grainWait <= 0)
    {
        for (auto& g : v.grains)
            if (! g.on)
            {
                double semis = rnd() * spray * 0.6;   // up to +-60 cents
                const float sh = std::clamp (p.grainShimmer, 0.f, 1.f);
                const float pick = (rnd() + 1.0f) * 0.5f;
                if (pick < sh * 0.45f) semis += 12.0;
                else if (pick < sh * 0.7f) semis += 19.0;
                else if (pick < sh * 0.8f) semis -= 12.0;
                const double f = 440.0 * std::pow (2.0, (baseNote + semis - 69.0) / 12.0);
                g.inc = f / sr;
                g.phase = (rnd() + 1.0) * 0.5;
                g.len = std::max (16, (int) (lenS * sr * (1.0 + rnd() * spray * 0.4)));
                g.age = 0;
                const float pan = 0.5f + rnd() * 0.45f;
                g.gl = std::sqrt (1.0f - pan); g.gr = std::sqrt (pan);
                g.on = true;
                break;
            }
        v.grainWait += sr / density * (1.0 + rnd() * spray * 0.8);
    }
    float l = 0, r = 0;
    for (auto& g : v.grains)
    {
        if (! g.on) continue;
        const float w = std::sin (3.14159265f * (float) g.age / (float) g.len);
        const float s = osc ((int) Wave::Table, g.phase, g.inc, p.tableA, 0.5f) * w * w;
        l += s * g.gl; r += s * g.gr;
        g.phase += g.inc; if (g.phase >= 1.0) g.phase -= 1.0;
        if (++g.age >= g.len) g.on = false;
    }
    // overlapping grains add up: keep the cloud about as loud as one oscillator
    const float norm = 1.0f / std::sqrt ((float) std::max (1.0, density * lenS * 0.5));
    outL = l * norm; outR = r * norm;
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
        float ampEnv = v.amp.next (p.aA * v.attackScale, p.aD, p.aS, p.aR * v.releaseScale, (float) sr);
        float fEnv = v.filt.next (p.fA, p.fD, p.fS, p.fR, (float) sr);
        if (v.amp.stage == Env::Off) { v.note = -1; return; }

        float vibAmt = p.vibDelay > 0.001f ? std::min (1.0f, (float) (v.t / (p.vibDelay * sr))) : 1.0f;
        double pEnv = 0.0;
        if (std::abs (p.pitchEnv) > 0.01f)
            pEnv = p.pitchEnv * std::exp (-4.6 * (double) v.t / (std::max (0.005f, p.pitchTime) * sr));
        if (v.scoop != 0.0f) pEnv += v.scoop * std::exp (-(double) v.t / (v.scoopTime * sr));
        if ((behavior == 1 || behavior == 3) && p.lfoPitch < 0.05f)
        {
            // bowed / blown: a gentle vibrato grows in after the note has settled
            const double secs = (double) v.t / sr, start = behavior == 1 ? 0.35 : 0.25;
            const double depth = (behavior == 1 ? 0.11 : 0.08) * std::clamp ((secs - start) / 0.5, 0.0, 1.0);
            if (depth > 0) pEnv += depth * std::sin (kTwoPi * (behavior == 1 ? 5.6 : 5.0) * secs);
        }
        ++v.t;
        double baseNote = v.note + p.lfoPitch * vibAmt * lfo + pEnv;

        float ksOut = 0;
        const bool pluck = (p.waveA == (int) Wave::Pluck || p.waveB == (int) Wave::Pluck) && ! v.ks.empty();
        if (pluck)
        {
            const int N = (int) v.ks.size();
            double rp = v.ksW - v.ksD; while (rp < 0) rp += N;
            int i0 = (int) rp; float fr = (float) (rp - i0);
            float sOut = v.ks[(size_t) i0] * (1 - fr) + v.ks[(size_t) ((i0 + 1) % N)] * fr;
            float tone = std::clamp (p.pluckTone, 0.f, 1.f);
            float lpCoef = 0.05f + (1.0f - tone) * 0.6f;
            v.ksLp = sOut * (1.0f - lpCoef) + v.ksLp * lpCoef;
            double f0 = sr / std::max (2.0, v.ksD);
            double ring = 0.3 + 7.7 * std::pow ((double) std::clamp (p.pluckDecay, 0.f, 1.f), 1.6);
            float fb = (float) std::pow (0.001, 1.0 / (ring * f0));
            v.ksW = (v.ksW + 1) % N;
            v.ks[(size_t) v.ksW] = v.ksLp * fb;
            ksOut = sOut * 1.6f;
        }
        // v12: granular cloud and modal ring (computed once per voice, not per unison voice)
        float gL = 0, gR = 0, gM = 0, modalOut = 0;
        const bool grain = p.waveA == (int) Wave::Grain || p.waveB == (int) Wave::Grain;
        if (grain) { grainCloud (v, baseNote + (p.waveA == (int) Wave::Grain ? 0.0 : p.semiB + p.fineB), gL, gR); gM = 0.5f * (gL + gR); }
        if (p.waveA == (int) Wave::Modal || p.waveB == (int) Wave::Modal) modalOut = modalSample (v);
        auto special = [&] (int w, float& out) -> bool
        {
            if (w == (int) Wave::Pluck) { out = ksOut; return true; }
            if (w == (int) Wave::Grain) { out = gM; return true; }
            if (w == (int) Wave::Modal) { out = modalOut; return true; }
            return false;
        };
        float sumL = 0, sumR = 0;
        for (int u = 0; u < U; ++u)
        {
            double spread = U > 1 ? (u / (double) (U - 1) - 0.5) * 2.0 * p.detune : 0.0;
            double fA = 440.0 * std::pow (2.0, (baseNote + spread - 69.0) / 12.0);
            double fB = fA * std::pow (2.0, (p.semiB + p.fineB) / 12.0);
            double incA = fA / sr, incB = fB / sr;
            float b = 0, a = 0;
            if (! special (p.waveB, b)) b = osc (p.waveB, v.phaseB[(size_t) u], incB, p.tableB, p.pulseWidth);
            if (! special (p.waveA, a)) a = osc (p.waveA, v.phaseA[(size_t) u] + p.fm * 0.5 * b, incA, p.tableA, p.pulseWidth);
            v.phaseA[(size_t) u] += incA; if (v.phaseA[(size_t) u] >= 1.0) v.phaseA[(size_t) u] -= 1.0;
            v.phaseB[(size_t) u] += incB; if (v.phaseB[(size_t) u] >= 1.0) v.phaseB[(size_t) u] -= 1.0;
            float s = (1.f - p.mixB) * a + p.mixB * b;
            float pan = U > 1 ? (float) (u / (double) (U - 1)) : 0.5f;
            sumL += s * (1.f - pan * 0.7f);
            sumR += s * (0.3f + pan * 0.7f);
        }
        sumL *= uNorm; sumR *= uNorm;
        if (grain)
        {
            // keep the cloud's own stereo spread (the grains are panned one by one)
            const float share = p.waveA == (int) Wave::Grain ? (1.f - p.mixB) : p.mixB;
            sumL += 0.5f * (gL - gR) * share; sumR -= 0.5f * (gL - gR) * share;
        }

        double fSub = 440.0 * std::pow (2.0, (baseNote - 12.0 - 69.0) / 12.0);
        float sub = (v.phaseSub < 0.5 ? 1.f : -1.f) * p.sub;
        v.phaseSub += fSub / sr; if (v.phaseSub >= 1.0) v.phaseSub -= 1.0;
        float nz = p.noise > 0 ? osc ((int) Wave::Noise, 0, 0, 0, 0) * p.noise : 0.f;
        if (behavior == 3) nz += osc ((int) Wave::Noise, 0, 0, 0, 0) * 0.025f * ampEnv;   // breath

        float mono = 0.5f * (sumL + sumR) + sub + nz;
        float side = 0.5f * (sumL - sumR);

        // filter (TPT state-variable)
        float c = p.cutoff + p.filterEnv * fEnv + p.keyTrack * (v.note - 60) / 120.f + p.lfoFilter * 0.3f * (float) lfo
                + v.bright + (dynTarget >= 0 ? (dynCur - 0.75f) * 0.2f : 0.0f);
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
        float amp = ampEnv * (0.25f + 0.75f * v.velocity) * 0.5f * exprCur
                  * (dynTarget >= 0 ? (0.4f + 0.6f * dynCur) / (0.4f + 0.6f * 0.78f) : 1.0f);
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
            else if ((e.status & 0xF0) == 0xB0 && e.data1 == 1) dynTarget = e.data2 / 127.0f;
            else if ((e.status & 0xF0) == 0xB0 && e.data1 == 11) exprTarget = e.data2 / 127.0f;
            else if ((e.status & 0xF0) == 0xB0 && e.data1 == 121) { dynTarget = -1; exprTarget = 1; }
        }
        int end = numSamples;
        if (ei < events.size()) end = std::min (numSamples, std::max (pos + 1, events[ei].sampleOffset));
        int n = end - pos;
        {
            const float k = 1.0f - std::exp (-(float) n / (0.03f * (float) sr));
            if (dynTarget >= 0) dynCur += (dynTarget - dynCur) * k;
            exprCur += (exprTarget - exprCur) * k;
        }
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
    const float combFb = 0.70f + 0.27f * std::clamp (p.roomSize, 0.f, 1.f);
    const float revDamp = 0.15f + 0.25f * std::clamp (p.roomSize, 0.f, 1.f);

    // vowel formants (Hz, bandwidth Q): A, O, U - morphed by `vowel`
    float fHz[3], fGain[3] = { 1.0f, 0.6f, 0.25f };
    if (p.formant > 0.001f)
    {
        static const float tbl[3][3] = { { 800, 1150, 2900 }, { 450, 800, 2830 }, { 325, 700, 2530 } };
        float pos = std::clamp (p.vowel, 0.f, 1.f) * 2.f;
        int seg = std::min (1, (int) pos); float fr = pos - seg;
        for (int k = 0; k < 3; ++k) fHz[k] = tbl[seg][k] + (tbl[seg + 1][k] - tbl[seg][k]) * fr;
    }
    float fg[3], fk = 2.0f - 1.96f * 0.82f;
    for (int k = 0; k < 3; ++k) fg[k] = p.formant > 0.001f ? (float) std::tan (3.14159265 * std::min ((double) fHz[k], sr * 0.45) / sr) : 0.f;

    for (int i = 0; i < numSamples; ++i)
    {
        float l = left[i], r = right[i];

        if (p.formant > 0.001f)
        {
            float io[2] = { l, r };
            for (int ch = 0; ch < 2; ++ch)
            {
                float sum = 0;
                for (int k = 0; k < 3; ++k)
                {
                    auto& st = formantState[(size_t) (ch * 3 + k)];
                    float g = fg[k];
                    float a1 = 1.f / (1.f + g * (g + fk)), a2 = g * a1, a3 = g * a2;
                    float v3 = io[ch] - st.ic2;
                    float v1 = a1 * st.ic1 + a2 * v3;
                    float v2 = st.ic2 + a2 * st.ic1 + a3 * v3;
                    st.ic1 = 2 * v1 - st.ic1; st.ic2 = 2 * v2 - st.ic2;
                    sum += v1 * fk * fGain[k];
                }
                io[ch] = io[ch] * (1.f - p.formant) + sum * 1.6f * p.formant;
            }
            l = io[0]; r = io[1];
        }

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
                cb.store = o * (1.0f - revDamp) + cb.store * revDamp;       // damping
                cb.buf[(size_t) cb.pos] = in + cb.store * combFb;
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

namespace cp
{
const SynthParams* findSynthPreset (const std::string& nameIn)
{
    // v10: sessions saved before the taiko was replaced load the medieval war drum
    const std::string name = nameIn == "Taiko War Drum" ? std::string ("Medieval War Drum") : nameIn;
    for (auto& p : synthPresets()) if (name == p.name) return &p.params;
    return nullptr;
}

const char* modalVersionOf (const std::string& name)
{
    static const std::map<std::string, const char*> m = {
        // plucked strings
        { "Concert Harp", "Modal Concert Harp" }, { "Moon Harp", "Modal Moon Harp" }, { "Titan Hammer Harp", "Modal Titan Harp" },
        { "Harp Bass", "Modal Harp Bass" }, { "Lute", "Modal Lute" }, { "Bard's Lute Bright", "Modal Lute Bright" },
        { "Elven Lute", "Modal Elven Lute" }, { "Bard's Mandolin", "Modal Mandolin" }, { "Hammered Dulcimer", "Modal Hammered Dulcimer" },
        { "Fairy Dulcimer", "Modal Fairy Dulcimer" }, { "Harpsichord", "Modal Harpsichord" }, { "Baroque Harpsichord", "Modal Harpsichord" },
        { "Court Harpsichord Duo", "Modal Harpsichord" }, { "Kantele", "Modal Kantele" }, { "Crystal Lyre", "Modal Crystal Lyre" },
        { "Elven Zither", "Modal Elven Zither" }, { "Pizzicato", "Modal Pizzicato" }, { "Contrabass Pizzicato", "Modal Contrabass Pizzicato" },
        // bells, mallets and tines
        { "Celesta", "Modal Celesta" }, { "Glockenspiel", "Modal Glockenspiel" }, { "Music Box", "Modal Music Box" },
        { "Merchant's Music Box", "Modal Music Box" }, { "Tubular Bells", "Modal Tubular Bells" }, { "Marimba", "Modal Marimba" },
        { "Starglass Marimba", "Modal Starglass Marimba" }, { "Crystal Chimes", "Modal Crystal Chimes" }, { "Crystal Cave", "Modal Crystal Cave" },
        { "Kalimba", "Modal Kalimba" }, { "Rune Kalimba", "Modal Rune Kalimba" }, { "Spirit Bells", "Modal Spirit Bells" },
        { "Fog Bells", "Modal Fog Bells" }, { "Bone Chimes", "Modal Bone Chimes" },
        // bright and ringing percussion
        { "Tam-Tam Gong", "Modal Temple Gong" }, { "Concert Timpani", "Modal Concert Timpani" }, { "Anvil Strike", "Modal Anvil" },
        { "Anvil Forge Hit", "Modal Anvil" }, { "Woodblock", "Modal Woodblock" },
    };
    auto it = m.find (name);
    return it == m.end() ? nullptr : it->second;
}

const std::vector<DrumKitDef>& drumKits()
{
    // rows: Kick, Stick, Snare, Clap, Lo Tom, Mid Tom, Hi Tom, Cl Hat, Op Hat, Tamb, Crash, Ride
    static const std::vector<DrumKitDef> kits = {
        { "Orchestral Battle Kit", {{ { "Big Bass Drum", 36, 1.0f }, { "Woodblock", 72, 0.8f }, { "Battle Snare", 50, 1.0f },
            { "Anvil Strike", 72, 0.7f }, { "War Toms", 43, 1.0f }, { "War Toms", 48, 1.0f }, { "War Toms", 53, 1.0f },
            { "Tambourine", 84, 0.5f }, { "Crash Cymbal", 72, 0.5f }, { "Tambourine", 72, 0.8f },
            { "Crash Cymbal", 60, 0.9f }, { "Tam-Tam Gong", 43, 0.9f } }} },
        { "Medieval War Drums", {{ { "Medieval War Drum", 36, 1.0f }, { "Woodblock", 76, 0.8f }, { "Medieval Field Snare", 55, 1.0f },
            { "Medieval Field Snare", 50, 0.8f }, { "Concert Timpani", 41, 1.0f }, { "Concert Timpani", 45, 1.0f }, { "Concert Timpani", 48, 1.0f },
            { "Castanets", 79, 0.6f }, { "Tambourine", 76, 0.6f }, { "Tambourine", 72, 0.8f },
            { "Tam-Tam Gong", 48, 0.9f }, { "Timpani Roll", 40, 0.9f } }} },
        { "Medieval Folk Kit", {{ { "Bodhran", 40, 1.0f }, { "Castanets", 72, 0.8f }, { "Frame Drum", 55, 1.0f },
            { "Castanets", 67, 0.8f }, { "Frame Drum Deep", 43, 1.0f }, { "Frame Drum Deep", 48, 1.0f }, { "Frame Drum Deep", 52, 1.0f },
            { "Tambourine", 84, 0.45f }, { "Tambourine", 72, 0.6f }, { "Tambourine", 76, 0.8f },
            { "Crash Cymbal", 60, 0.8f }, { "Woodblock", 67, 0.8f } }} },
        { "Marching Army Kit", {{ { "Big Bass Drum", 38, 1.0f }, { "Woodblock", 72, 0.8f }, { "Marching Snare", 55, 1.0f },
            { "Battle Snare", 60, 0.8f }, { "Timpani", 41, 1.0f }, { "Timpani", 45, 1.0f }, { "Timpani", 48, 1.0f },
            { "Castanets", 84, 0.5f }, { "Crash Cymbal", 76, 0.5f }, { "Tambourine", 72, 0.8f },
            { "Crash Cymbal", 60, 0.9f }, { "Timpani Roll", 40, 0.9f } }} },
        { "Dungeon Percussion", {{ { "Thunder Drum Ensemble", 36, 1.0f }, { "Woodblock", 67, 0.8f }, { "Anvil Strike", 60, 0.8f },
            { "Anvil Forge Hit", 64, 0.7f }, { "War Toms", 38, 1.0f }, { "War Toms", 43, 1.0f }, { "War Toms", 48, 1.0f },
            { "Castanets", 76, 0.5f }, { "Bone Chimes", 84, 0.5f }, { "Tambourine", 72, 0.7f },
            { "Tam-Tam Gong", 40, 0.9f }, { "Tam-Tam Gong", 48, 0.8f } }} },
    };
    return kits;
}

int findDrumKit (const std::string& nameIn)
{
    const std::string name = nameIn == "Taiko Ensemble" ? std::string ("Medieval War Drums") : nameIn;
    auto& k = drumKits();
    for (size_t i = 0; i < k.size(); ++i) if (name == k[i].name) return (int) i;
    return -1;
}

void DrumKitSynth::prepare (double sampleRate, int maxBlock)
{
    sr = sampleRate; block = std::max (16, maxBlock);
    tl.assign ((size_t) block, 0.f); tr.assign ((size_t) block, 0.f);
    int k = kit; kit = -1;
    setKit (k < 0 ? 0 : k);
}

void DrumKitSynth::setKit (int index)
{
    index = std::clamp (index, 0, (int) drumKits().size() - 1);
    if (index == kit && ! synths.empty()) return;
    kit = index;
    synths.clear();
    std::vector<std::string> names;
    auto& def = drumKits()[(size_t) index];
    for (int r = 0; r < kDrumRows; ++r)
    {
        std::string nm = def.pieces[(size_t) r].sound;
        auto it = std::find (names.begin(), names.end(), nm);
        if (it == names.end())
        {
            names.push_back (nm);
            auto sy = std::make_unique<HybridSynth>();
            sy->prepare (sr, block);
            // v13: woodblocks, anvils and gongs in the kits ring on the modal synth
            const char* mv = modalVersionOf (nm);
            if (auto* p = findSynthPreset (mv != nullptr ? std::string (mv) : nm)) sy->params = *p;
            synths.push_back (std::move (sy));
            synthOfRow[(size_t) r] = (int) synths.size() - 1;
        }
        else synthOfRow[(size_t) r] = (int) (it - names.begin());
    }
    evs.assign (synths.size(), {});
}

void DrumKitSynth::allNotesOff() { for (auto& s : synths) s->allNotesOff(); }

static int drumRowForNote (int note)
{
    for (int r = 0; r < kDrumRows; ++r) if (drumRowNote (r) == note) return r;
    switch (note)
    {
        case 35: return 0;  case 40: return 2;  case 43: return 4;  case 47: return 5;  case 50: return 6;
        case 44: return 7;  case 52: case 55: case 57: return 10;   case 53: case 59: return 11;
        default: return -1;
    }
}

void DrumKitSynth::render (const std::vector<MidiEvent>& events, float* left, float* right, int numSamples)
{
    std::fill (left, left + numSamples, 0.f);
    std::fill (right, right + numSamples, 0.f);
    if (synths.empty()) return;
    if ((int) tl.size() < numSamples) { tl.resize ((size_t) numSamples); tr.resize ((size_t) numSamples); }
    for (auto& e : evs) e.clear();
    auto& def = drumKits()[(size_t) kit];
    for (auto& e : events)
    {
        if (e.isNoteOn() || e.isNoteOff())
        {
            int r = drumRowForNote (e.data1);
            if (r < 0) continue;
            auto& pc = def.pieces[(size_t) r];
            MidiEvent x = e;
            x.data1 = (uint8_t) pc.note;
            if (e.isNoteOn()) x.data2 = (uint8_t) std::clamp ((int) std::lround (e.data2 * pc.gain), 1, 127);
            evs[(size_t) synthOfRow[(size_t) r]].push_back (x);
        }
        else for (auto& v : evs) v.push_back (e);
    }
    for (size_t i = 0; i < synths.size(); ++i)
    {
        synths[i]->behavior = behavior;
        synths[i]->render (evs[i], tl.data(), tr.data(), numSamples);
        for (int n = 0; n < numSamples; ++n) { left[n] += tl[(size_t) n]; right[n] += tr[(size_t) n]; }
    }
}
} // namespace cp
