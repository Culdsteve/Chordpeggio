#include "TrackFx.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <sstream>

namespace cp
{
static constexpr double kPi = 3.14159265358979323846;

#define CP_FX_FIELDS(X) \
    X(on) X(lowCutHz) X(highCutHz) X(lowDb) X(midDb) X(midHz) X(highDb) X(unisonVoices) X(unisonCents) \
    X(unisonMix) X(chorusMix) X(chorusRate) X(chorusDepth) X(delayMix) X(delayDiv) X(delayFeedback) \
    X(reverbMix) X(reverbSize) X(reverbTone)

std::string FxSettings::toString() const
{
    std::ostringstream os;
#define CP_W(f) os << #f << "=" << (double) f << ";";
    CP_FX_FIELDS (CP_W)
#undef CP_W
    return os.str();
}

FxSettings FxSettings::fromString (const std::string& s)
{
    FxSettings p;
    std::stringstream ss (s);
    std::string item;
    while (std::getline (ss, item, ';'))
    {
        auto eq = item.find ('=');
        if (eq == std::string::npos) continue;
        auto key = item.substr (0, eq);
        double v = std::atof (item.c_str() + eq + 1);
#define CP_R(f) if (key == #f) p.f = (decltype (p.f)) v;
        CP_FX_FIELDS (CP_R)
#undef CP_R
    }
    return p;
}

bool FxSettings::eqActive() const
{
    return lowCutHz > 21.0f || highCutHz < 19900.0f || std::abs (lowDb) > 0.05f || std::abs (midDb) > 0.05f
        || std::abs (highDb) > 0.05f;
}

bool FxSettings::active() const
{
    return on && (eqActive() || (unisonVoices > 1 && unisonMix > 0.001f) || chorusMix > 0.001f
                  || delayMix > 0.001f || reverbMix > 0.001f);
}

const std::vector<std::string>& delayDivisionNames()
{
    static const std::vector<std::string> n = { "1/16", "1/8 T", "1/8", "1/8 .", "1/4", "1/4 .", "1/2" };
    return n;
}

double delayDivisionQuarters (int i)
{
    static const double q[] = { 0.25, 1.0 / 3.0, 0.5, 0.75, 1.0, 1.5, 2.0 };
    return q[std::clamp (i, 0, 6)];
}

const std::vector<FxPreset>& fxPresets()
{
    static const std::vector<FxPreset> presets = []
    {
        std::vector<FxPreset> v;
        auto add = [&] (const char* name, auto fn) { FxSettings f; fn (f); v.push_back ({ name, f }); };
        add ("Dry (no FX)", [] (FxSettings&) {});
        add ("Small Room", [] (FxSettings& f) { f.reverbMix = 0.18f; f.reverbSize = 0.3f; f.reverbTone = 0.55f; });
        add ("Concert Hall", [] (FxSettings& f) { f.reverbMix = 0.28f; f.reverbSize = 0.68f; f.reverbTone = 0.5f; });
        add ("Cathedral", [] (FxSettings& f) { f.reverbMix = 0.4f; f.reverbSize = 0.92f; f.reverbTone = 0.42f; f.lowCutHz = 60; });
        add ("Tavern Room", [] (FxSettings& f) { f.reverbMix = 0.16f; f.reverbSize = 0.25f; f.reverbTone = 0.4f; f.midDb = 1.5f; f.midHz = 700; });
        add ("Soft Harp & Bells", [] (FxSettings& f) {
            f.highCutHz = 9000; f.highDb = -3.0f; f.reverbMix = 0.3f; f.reverbSize = 0.7f; f.reverbTone = 0.4f; f.chorusMix = 0.12f; });
        add ("Elven Shimmer", [] (FxSettings& f) {
            f.chorusMix = 0.3f; f.chorusRate = 0.35f; f.delayMix = 0.18f; f.delayDiv = 3; f.delayFeedback = 0.4f;
            f.reverbMix = 0.38f; f.reverbSize = 0.85f; f.reverbTone = 0.55f; f.highCutHz = 11000; });
        add ("Wide Unison", [] (FxSettings& f) {
            f.unisonVoices = 3; f.unisonCents = 14; f.unisonMix = 0.7f; f.reverbMix = 0.22f; f.reverbSize = 0.6f; });
        add ("Huge Unison Pad", [] (FxSettings& f) {
            f.unisonVoices = 4; f.unisonCents = 18; f.unisonMix = 0.8f; f.chorusMix = 0.25f; f.reverbMix = 0.4f; f.reverbSize = 0.9f; });
        add ("Warm Strings", [] (FxSettings& f) {
            f.lowDb = 1.5f; f.highDb = -2.0f; f.highCutHz = 12000; f.reverbMix = 0.3f; f.reverbSize = 0.72f; f.reverbTone = 0.45f; });
        add ("Low Strings Weight", [] (FxSettings& f) {
            f.lowCutHz = 35; f.lowDb = 3.0f; f.midDb = -2.0f; f.midHz = 400; f.reverbMix = 0.22f; f.reverbSize = 0.6f; f.reverbTone = 0.4f; });
        add ("Royal Brass Hall", [] (FxSettings& f) {
            f.midDb = 1.5f; f.midHz = 1500; f.reverbMix = 0.3f; f.reverbSize = 0.75f; f.reverbTone = 0.55f; });
        add ("Battle Drums", [] (FxSettings& f) {
            f.lowDb = 3.0f; f.midDb = -2.5f; f.midHz = 450; f.reverbMix = 0.22f; f.reverbSize = 0.55f; f.reverbTone = 0.45f; });
        add ("Dungeon Echo", [] (FxSettings& f) {
            f.lowCutHz = 80; f.highCutHz = 7000; f.delayMix = 0.28f; f.delayDiv = 5; f.delayFeedback = 0.5f;
            f.reverbMix = 0.42f; f.reverbSize = 0.9f; f.reverbTone = 0.3f; });
        add ("Dreamy Delay", [] (FxSettings& f) {
            f.delayMix = 0.3f; f.delayDiv = 3; f.delayFeedback = 0.5f; f.chorusMix = 0.2f; f.reverbMix = 0.3f; f.reverbSize = 0.8f; });
        add ("Ghostly", [] (FxSettings& f) {
            f.unisonVoices = 3; f.unisonCents = 32; f.unisonMix = 0.6f; f.chorusMix = 0.35f; f.chorusDepth = 0.8f;
            f.highCutHz = 6000; f.reverbMix = 0.5f; f.reverbSize = 0.95f; f.reverbTone = 0.35f; });
        add ("Lo-Fi Music Box", [] (FxSettings& f) {
            f.lowCutHz = 250; f.highCutHz = 5000; f.chorusMix = 0.4f; f.chorusRate = 0.9f; f.chorusDepth = 0.7f; f.reverbMix = 0.2f; });
        add ("Bright Air", [] (FxSettings& f) { f.highDb = 3.0f; f.lowCutHz = 90; f.reverbMix = 0.2f; f.reverbSize = 0.6f; f.reverbTone = 0.7f; });
        // v11: instrument-family presets, EQ and space voiced for each family
        add ("Brass Section", [] (FxSettings& f) {          // clear the rumble, a little bite at 1.2 kHz, tame the rasp
            f.lowCutHz = 70; f.lowDb = 1.0f; f.midDb = 2.0f; f.midHz = 1200; f.highDb = -1.5f; f.highCutHz = 14000;
            f.reverbMix = 0.27f; f.reverbSize = 0.7f; f.reverbTone = 0.5f; });
        add ("Brass Fanfare Bright", [] (FxSettings& f) {   // heraldic trumpets: forward and ringing
            f.lowCutHz = 110; f.midDb = 3.0f; f.midHz = 1800; f.highDb = 1.0f; f.highCutHz = 15000;
            f.delayMix = 0.08f; f.delayDiv = 4; f.delayFeedback = 0.25f; f.reverbMix = 0.32f; f.reverbSize = 0.78f; f.reverbTone = 0.58f; });
        add ("Low Brass Power", [] (FxSettings& f) {        // horns, trombones, tuba: weight without boom
            f.lowCutHz = 40; f.lowDb = 2.5f; f.midDb = -1.5f; f.midHz = 350; f.highDb = -2.0f; f.highCutHz = 10000;
            f.reverbMix = 0.25f; f.reverbSize = 0.72f; f.reverbTone = 0.42f; });
        add ("Strings Section", [] (FxSettings& f) {        // less mud, a silky top, hall
            f.lowCutHz = 50; f.lowDb = 0.5f; f.midDb = -2.0f; f.midHz = 320; f.highDb = 1.5f; f.highCutHz = 16000;
            f.reverbMix = 0.32f; f.reverbSize = 0.75f; f.reverbTone = 0.5f; });
        add ("Strings Lush", [] (FxSettings& f) {           // big romantic strings: chorus and a long hall
            f.lowCutHz = 45; f.lowDb = 1.5f; f.midDb = -2.0f; f.midHz = 300; f.highDb = 1.0f; f.highCutHz = 14000;
            f.unisonVoices = 2; f.unisonCents = 8; f.unisonMix = 0.4f; f.chorusMix = 0.15f; f.chorusRate = 0.3f;
            f.reverbMix = 0.4f; f.reverbSize = 0.85f; f.reverbTone = 0.48f; });
        add ("Strings Pizzicato", [] (FxSettings& f) {      // short and plucky: a room, not a cave
            f.lowCutHz = 60; f.midDb = 1.5f; f.midHz = 900; f.highDb = -1.0f; f.highCutHz = 11000;
            f.reverbMix = 0.24f; f.reverbSize = 0.5f; f.reverbTone = 0.5f; });
        add ("Bass Tight", [] (FxSettings& f) {             // clean low end that sits under everything
            f.lowCutHz = 30; f.lowDb = 2.0f; f.midDb = -3.0f; f.midHz = 380; f.highDb = -3.0f; f.highCutHz = 6000;
            f.reverbMix = 0.08f; f.reverbSize = 0.35f; f.reverbTone = 0.35f; });
        add ("Bass Deep Orchestral", [] (FxSettings& f) {   // cellos and basses: body and a little hall
            f.lowCutHz = 32; f.lowDb = 3.0f; f.midDb = -2.5f; f.midHz = 300; f.highDb = -2.0f; f.highCutHz = 8000;
            f.reverbMix = 0.18f; f.reverbSize = 0.6f; f.reverbTone = 0.4f; });
        add ("Woodwinds Breath", [] (FxSettings& f) {       // flutes, oboes, clarinets: no rumble, airy breath
            f.lowCutHz = 130; f.midDb = 1.5f; f.midHz = 2500; f.highDb = -1.0f; f.highCutHz = 13000;
            f.reverbMix = 0.3f; f.reverbSize = 0.68f; f.reverbTone = 0.55f; });
        add ("Woodwinds Pastoral", [] (FxSettings& f) {     // soft woodland winds: warmer, a gentle echo
            f.lowCutHz = 110; f.lowDb = 1.0f; f.midDb = 1.0f; f.midHz = 1800; f.highDb = -2.5f; f.highCutHz = 10000;
            f.chorusMix = 0.1f; f.delayMix = 0.12f; f.delayDiv = 5; f.delayFeedback = 0.3f;
            f.reverbMix = 0.36f; f.reverbSize = 0.8f; f.reverbTone = 0.5f; });
        add ("Percussion Punch", [] (FxSettings& f) {       // hand percussion and drums: thump and snap, short room
            f.lowCutHz = 35; f.lowDb = 3.0f; f.midDb = -3.0f; f.midHz = 420; f.highDb = 2.0f; f.highCutHz = 16000;
            f.reverbMix = 0.16f; f.reverbSize = 0.4f; f.reverbTone = 0.5f; });
        add ("Drums Big Room", [] (FxSettings& f) {         // the kit in a large stone hall
            f.lowCutHz = 30; f.lowDb = 3.5f; f.midDb = -3.5f; f.midHz = 450; f.highDb = 1.5f; f.highCutHz = 15000;
            f.reverbMix = 0.26f; f.reverbSize = 0.68f; f.reverbTone = 0.45f; });
        add ("Timpani & Toms Thunder", [] (FxSettings& f) { // war drums and timpani: deep, wide, rolling hall
            f.lowCutHz = 28; f.lowDb = 4.0f; f.midDb = -3.0f; f.midHz = 500; f.highDb = -1.0f; f.highCutHz = 9000;
            f.unisonVoices = 2; f.unisonCents = 6; f.unisonMix = 0.3f; f.reverbMix = 0.3f; f.reverbSize = 0.82f; f.reverbTone = 0.38f; });
        return v;
    }();
    return presets;
}

const FxSettings* findFxPreset (const std::string& name)
{
    for (auto& p : fxPresets()) if (name == p.name) return &p.fx;
    return nullptr;
}

// ---------------------------------------------------------------------------
void TrackFx::prepare (double sampleRate, int)
{
    sr = sampleRate;
    const double sc = sr / 44100.0;
    uniL.assign ((size_t) (0.08 * sr) + 8, 0.f); uniR = uniL;
    choL.assign ((size_t) (0.05 * sr) + 8, 0.f); choR = choL;
    dlyL.assign ((size_t) (3.2 * sr) + 8, 0.f); dlyR = dlyL;
    preL.assign ((size_t) (0.03 * sr) + 4, 0.f); preR = preL;
    static const int combSizes[8] = { 1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617 };
    static const int apSizes[4] = { 556, 441, 341, 225 };
    for (int i = 0; i < 8; ++i)
    {
        combL[(size_t) i].buf.assign ((size_t) (combSizes[i] * sc) + 1, 0.f);
        combR[(size_t) i].buf.assign ((size_t) ((combSizes[i] + 23) * sc) + 1, 0.f);
    }
    for (int i = 0; i < 4; ++i)
    {
        apL[(size_t) i].buf.assign ((size_t) (apSizes[i] * sc) + 1, 0.f);
        apR[(size_t) i].buf.assign ((size_t) ((apSizes[i] + 23) * sc) + 1, 0.f);
    }
    eqDirty = true;
    reset();
}

void TrackFx::reset()
{
    for (auto* v : { &uniL, &uniR, &choL, &choR, &dlyL, &dlyR, &preL, &preR }) std::fill (v->begin(), v->end(), 0.f);
    for (auto* cs : { &combL, &combR }) for (auto& c : *cs) { std::fill (c.buf.begin(), c.buf.end(), 0.f); c.pos = 0; c.store = 0; }
    for (auto* as : { &apL, &apR }) for (auto& a : *as) { std::fill (a.buf.begin(), a.buf.end(), 0.f); a.pos = 0; }
    for (auto* b : { &hp, &lp, &low, &mid, &high }) b->reset();
    uniPos = choPos = dlyPos = prePos = 0;
    uniPhase = { 0.0, 0.33, 0.66 };
    choPhase = 0;
    dlyLp = dlyLpR = 0;
    dlySmooth = -1;
}

void TrackFx::updateEq (const FxSettings& s)
{
    if (! eqDirty && s.lowCutHz == eqLast.lowCutHz && s.highCutHz == eqLast.highCutHz && s.lowDb == eqLast.lowDb
        && s.midDb == eqLast.midDb && s.midHz == eqLast.midHz && s.highDb == eqLast.highDb) return;
    eqDirty = false;
    eqLast = s;
    if (s.lowCutHz > 21.0f) hp.set (Biquad::HighPass, sr, s.lowCutHz, 0.707, 0); else hp.bypass();
    if (s.highCutHz < 19900.0f) lp.set (Biquad::LowPass, sr, s.highCutHz, 0.707, 0); else lp.bypass();
    if (std::abs (s.lowDb) > 0.05f) low.set (Biquad::LowShelf, sr, 200.0, 0.707, s.lowDb); else low.bypass();
    if (std::abs (s.midDb) > 0.05f) mid.set (Biquad::Peak, sr, std::clamp (s.midHz, 100.0f, 10000.0f), 0.9, s.midDb); else mid.bypass();
    if (std::abs (s.highDb) > 0.05f) high.set (Biquad::HighShelf, sr, 5000.0, 0.707, s.highDb); else high.bypass();
}

static inline float readFrac (const std::vector<float>& b, int writePos, double delay)
{
    const int N = (int) b.size();
    double rp = writePos - delay;
    while (rp < 0) rp += N;
    int i0 = (int) rp;
    float fr = (float) (rp - i0);
    return b[(size_t) i0] * (1.0f - fr) + b[(size_t) ((i0 + 1) % N)] * fr;
}

void TrackFx::process (const FxSettings& s, float* L, float* R, int n, double bpm)
{
    if (! s.active())
    {
        if (wasActive) { reset(); wasActive = false; }
        return;
    }
    wasActive = true;
    antiDenormal (L, R, n, denormSeed);

    // ---- EQ
    if (s.eqActive())
    {
        updateEq (s);
        for (int i = 0; i < n; ++i)
        {
            float l = L[i], r = R[i];
            hp.process (l, r); lp.process (l, r); low.process (l, r); mid.process (l, r); high.process (l, r);
            L[i] = l; R[i] = r;
        }
    }

    // ---- Unison: each extra voice is a small pitch shifter (two crossfaded taps on a moving delay)
    const int voices = std::clamp (s.unisonVoices, 1, 4);
    if (voices > 1 && s.unisonMix > 0.001f)
    {
        const int extra = voices - 1;
        static const float off[3][3] = { { 1, 0, 0 }, { -1, 1, 0 }, { -1, 1, 0.5f } };
        static const float pan[3][3] = { { 0, 0, 0 }, { -0.8f, 0.8f, 0 }, { -0.8f, 0.8f, 0 } };
        const double window = 0.035 * sr;
        const int N = (int) uniL.size();
        const float mix = std::clamp (s.unisonMix, 0.f, 1.f);
        const float dryG = 1.0f - 0.35f * mix, wetG = mix * 0.85f / std::sqrt ((float) extra);
        double inc[3], base[3];
        for (int k = 0; k < extra; ++k)
        {
            const double cents = off[extra - 1][k] * std::clamp (s.unisonCents, 0.f, 50.f);
            inc[k] = (1.0 - std::pow (2.0, cents / 1200.0)) / window;
            base[k] = (0.004 + 0.003 * k) * sr;
        }
        for (int i = 0; i < n; ++i)
        {
            uniL[(size_t) uniPos] = L[i];
            uniR[(size_t) uniPos] = R[i];
            float wl = 0, wr = 0;
            for (int k = 0; k < extra; ++k)
            {
                double ph = uniPhase[(size_t) k];
                double ph2 = ph + 0.5; if (ph2 >= 1.0) ph2 -= 1.0;
                const double sn = std::sin (kPi * ph);
                const float g1 = (float) (sn * sn), g2 = 1.0f - g1;
                const double d1 = base[k] + ph * window, d2 = base[k] + ph2 * window;
                float vl = readFrac (uniL, uniPos, d1) * g1 + readFrac (uniL, uniPos, d2) * g2;
                float vr = readFrac (uniR, uniPos, d1) * g1 + readFrac (uniR, uniPos, d2) * g2;
                const float p = pan[extra - 1][k];
                wl += vl * (p <= 0 ? 1.0f : 1.0f - p) + vr * (p < 0 ? -p * 0.5f : 0.0f);
                wr += vr * (p >= 0 ? 1.0f : 1.0f + p) + vl * (p > 0 ? p * 0.5f : 0.0f);
                ph += inc[k];
                if (ph >= 1.0) ph -= 1.0;
                if (ph < 0.0) ph += 1.0;
                uniPhase[(size_t) k] = ph;
            }
            L[i] = L[i] * dryG + wl * wetG;
            R[i] = R[i] * dryG + wr * wetG;
            if (++uniPos >= N) uniPos = 0;
        }
    }

    // ---- Chorus
    if (s.chorusMix > 0.001f)
    {
        const int N = (int) choL.size();
        const double rate = std::clamp ((double) s.chorusRate, 0.05, 5.0) / sr;
        const double depth = std::clamp ((double) s.chorusDepth, 0.0, 1.0) * 0.007 * sr;
        const double base = 0.012 * sr;
        const float mix = std::clamp (s.chorusMix, 0.f, 1.f);
        for (int i = 0; i < n; ++i)
        {
            choL[(size_t) choPos] = L[i];
            choR[(size_t) choPos] = R[i];
            const double ml = base + depth * (0.5 + 0.5 * std::sin (2 * kPi * choPhase));
            const double mr = base + depth * (0.5 + 0.5 * std::sin (2 * kPi * choPhase + kPi * 0.5));
            const float wl = readFrac (choL, choPos, ml), wr = readFrac (choR, choPos, mr);
            L[i] = L[i] * (1.0f - 0.4f * mix) + wl * mix * 0.75f;
            R[i] = R[i] * (1.0f - 0.4f * mix) + wr * mix * 0.75f;
            choPhase += rate; if (choPhase >= 1.0) choPhase -= 1.0;
            if (++choPos >= N) choPos = 0;
        }
    }

    // ---- Delay (ping-pong, darker repeats)
    if (s.delayMix > 0.001f)
    {
        const int N = (int) dlyL.size();
        const double target = std::clamp (delayDivisionQuarters (s.delayDiv) * 60.0 / std::max (20.0, bpm) * sr, 16.0, (double) N - 4);
        if (dlySmooth < 0) dlySmooth = target;
        const float fb = std::clamp (s.delayFeedback, 0.f, 0.9f);
        const float mix = std::clamp (s.delayMix, 0.f, 1.f);
        for (int i = 0; i < n; ++i)
        {
            dlySmooth += (target - dlySmooth) * 0.0005;
            const float wl = readFrac (dlyL, dlyPos, dlySmooth), wr = readFrac (dlyR, dlyPos, dlySmooth);
            dlyLp += (wr - dlyLp) * 0.45f;
            dlyLpR += (wl - dlyLpR) * 0.45f;
            const float mono = 0.5f * (L[i] + R[i]);
            dlyL[(size_t) dlyPos] = mono + fb * dlyLp;
            dlyR[(size_t) dlyPos] = fb * dlyLpR;
            L[i] += wl * mix;
            R[i] += wr * mix;
            if (++dlyPos >= N) dlyPos = 0;
        }
    }

    // ---- Reverb
    if (s.reverbMix > 0.001f)
    {
        const float size = std::clamp (s.reverbSize, 0.f, 1.f);
        const float fb = 0.7f + 0.28f * size;
        const float damp = 0.15f + 0.55f * (1.0f - std::clamp (s.reverbTone, 0.f, 1.f));
        const float mix = std::clamp (s.reverbMix, 0.f, 1.f);
        const int preN = (int) preL.size();
        const int preD = std::clamp ((int) ((0.005 + 0.02 * size) * sr), 1, preN - 1);
        for (int i = 0; i < n; ++i)
        {
            preL[(size_t) prePos] = L[i]; preR[(size_t) prePos] = R[i];
            int rp = prePos - preD; if (rp < 0) rp += preN;
            const float inL = preL[(size_t) rp] * 0.015f, inR = preR[(size_t) rp] * 0.015f;
            if (++prePos >= preN) prePos = 0;
            float outL = 0, outR = 0;
            for (int c = 0; c < 8; ++c)
            {
                auto run = [&] (Comb& cb, float in)
                {
                    float y = cb.buf[(size_t) cb.pos];
                    cb.store = y * (1.0f - damp) + cb.store * damp;
                    cb.buf[(size_t) cb.pos] = in + cb.store * fb;
                    if (++cb.pos >= (int) cb.buf.size()) cb.pos = 0;
                    return y;
                };
                outL += run (combL[(size_t) c], inL);
                outR += run (combR[(size_t) c], inR);
            }
            for (int a = 0; a < 4; ++a)
            {
                auto run = [] (AllPass& ap, float in)
                {
                    float b = ap.buf[(size_t) ap.pos];
                    ap.buf[(size_t) ap.pos] = in + b * 0.5f;
                    if (++ap.pos >= (int) ap.buf.size()) ap.pos = 0;
                    return b - in;
                };
                outL = run (apL[(size_t) a], outL);
                outR = run (apR[(size_t) a], outR);
            }
            L[i] = L[i] * (1.0f - 0.35f * mix) + outL * 3.0f * mix;
            R[i] = R[i] * (1.0f - 0.35f * mix) + outR * 3.0f * mix;
        }
    }
}
} // namespace cp
