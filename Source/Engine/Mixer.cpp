#include "Mixer.h"
#include <algorithm>
#include <cmath>

namespace cp
{
static constexpr double kPi = 3.14159265358979323846;

void Biquad::set (Type t, double sr, double hz, double q, double db)
{
    hz = std::clamp (hz, 10.0, sr * 0.45);
    const double A = std::pow (10.0, db / 40.0);
    const double w = 2.0 * kPi * hz / sr, cw = std::cos (w), sw = std::sin (w);
    const double alpha = sw / (2.0 * q);
    double B0, B1, B2, A0, A1, A2;
    switch (t)
    {
        case HighPass: B0 = (1 + cw) / 2; B1 = -(1 + cw); B2 = (1 + cw) / 2; A0 = 1 + alpha; A1 = -2 * cw; A2 = 1 - alpha; break;
        case LowPass:  B0 = (1 - cw) / 2; B1 = 1 - cw; B2 = (1 - cw) / 2; A0 = 1 + alpha; A1 = -2 * cw; A2 = 1 - alpha; break;
        case Peak:     B0 = 1 + alpha * A; B1 = -2 * cw; B2 = 1 - alpha * A; A0 = 1 + alpha / A; A1 = -2 * cw; A2 = 1 - alpha / A; break;
        case LowShelf:
        {
            double s = 2 * std::sqrt (A) * alpha;
            B0 = A * ((A + 1) - (A - 1) * cw + s); B1 = 2 * A * ((A - 1) - (A + 1) * cw); B2 = A * ((A + 1) - (A - 1) * cw - s);
            A0 = (A + 1) + (A - 1) * cw + s; A1 = -2 * ((A - 1) + (A + 1) * cw); A2 = (A + 1) + (A - 1) * cw - s;
            break;
        }
        default: // HighShelf
        {
            double s = 2 * std::sqrt (A) * alpha;
            B0 = A * ((A + 1) + (A - 1) * cw + s); B1 = -2 * A * ((A - 1) + (A + 1) * cw); B2 = A * ((A + 1) + (A - 1) * cw - s);
            A0 = (A + 1) - (A - 1) * cw + s; A1 = 2 * ((A - 1) - (A + 1) * cw); A2 = (A + 1) - (A - 1) * cw - s;
            break;
        }
    }
    b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0;
}

void sectionGains (const MixerSettings& s, int section, float& gl, float& gr)
{
    float g = dbToGain (s.volumeDb[(size_t) section]);
    float p = std::clamp (s.pan[(size_t) section], -1.0f, 1.0f);
    float a = (p + 1.0f) * 0.25f * (float) kPi;   // constant power
    gl = g * std::cos (a) * 1.41421356f;
    gr = g * std::sin (a) * 1.41421356f;
}

const std::vector<EnhancerPreset>& enhancerPresets()
{
    //                                       low: thr ratio gain drive width     mid                          high                        air
    static const std::vector<EnhancerPreset> p = {
        { "Polish",          "Gentle all-round glue and sparkle",
          { -24, 2.0f, 1.0f, 0.15f, 0.9f }, { -22, 1.8f, 0.5f, 0.1f, 1.1f }, { -26, 2.0f, 1.5f, 0.1f, 1.25f }, 1.5f },
        { "Warm & Full",     "Rounder lows, softer top, a touch of tape",
          { -22, 2.5f, 2.0f, 0.35f, 0.85f }, { -20, 1.8f, 0.5f, 0.25f, 1.05f }, { -24, 2.2f, -1.0f, 0.05f, 1.1f }, -1.0f },
        { "Bright & Clear",  "Lifts harps, strings and choirs out of the mix",
          { -20, 1.8f, -0.5f, 0.05f, 0.9f }, { -24, 2.0f, 1.0f, 0.1f, 1.15f }, { -28, 2.5f, 2.5f, 0.15f, 1.3f }, 2.5f },
        { "Punchy",          "Tighter drums and bass, forward brass",
          { -18, 3.0f, 1.5f, 0.3f, 0.8f }, { -20, 2.5f, 1.5f, 0.2f, 1.0f }, { -22, 2.0f, 1.0f, 0.1f, 1.1f }, 1.0f },
        { "Wide Cinematic",  "Big stereo orchestra, lows kept centred",
          { -24, 2.0f, 1.5f, 0.1f, 0.75f }, { -24, 2.0f, 0.5f, 0.05f, 1.35f }, { -26, 2.0f, 1.5f, 0.05f, 1.6f }, 1.5f },
        { "Epic Loud",       "Battle-ready: dense, loud and driven",
          { -26, 3.5f, 2.5f, 0.4f, 0.8f }, { -26, 3.0f, 2.0f, 0.3f, 1.15f }, { -28, 3.0f, 2.5f, 0.2f, 1.3f }, 2.0f },
        { "Soft Ambient",    "Smooth and airy for pads and resting areas",
          { -26, 1.6f, 0.5f, 0.0f, 0.9f }, { -26, 1.6f, 0.0f, 0.0f, 1.25f }, { -30, 1.8f, 0.5f, 0.0f, 1.45f }, 1.0f },
        { "Vintage Tape",    "Saturated, warm and slightly dark",
          { -20, 2.2f, 1.5f, 0.6f, 0.9f }, { -20, 2.0f, 0.5f, 0.5f, 1.0f }, { -22, 2.0f, -2.0f, 0.35f, 1.0f }, -2.0f },
        { "Dungeon Depth",   "Heavier lows and a darker top for caves and crypts",
          { -22, 2.5f, 3.0f, 0.3f, 0.85f }, { -22, 2.0f, -0.5f, 0.15f, 1.1f }, { -24, 2.0f, -1.5f, 0.05f, 1.2f }, -1.5f },
        { "Crystal Shimmer", "Sparkling highs for bells, celestas and magic",
          { -22, 1.8f, -1.0f, 0.0f, 0.9f }, { -24, 1.8f, 0.5f, 0.05f, 1.2f }, { -30, 2.2f, 2.0f, 0.1f, 1.5f }, 3.0f },
    };
    return p;
}

std::vector<std::string> enhancerPresetNames()
{
    std::vector<std::string> v;
    for (auto& e : enhancerPresets()) v.push_back (e.name);
    return v;
}

void Enhancer::prepare (double sampleRate)
{
    sr = sampleRate > 0 ? sampleRate : 44100.0;
    const double f1 = 220.0, f2 = 3200.0, q = 0.70710678;
    for (auto* b : { &lp1a, &lp1b }) b->set (Biquad::LowPass, sr, f1, q, 0);
    for (auto* b : { &hp1a, &hp1b }) b->set (Biquad::HighPass, sr, f1, q, 0);
    for (auto* b : { &lp2a, &lp2b, &apLa }) b->set (Biquad::LowPass, sr, f2, q, 0);
    for (auto* b : { &hp2a, &hp2b, &apHa }) b->set (Biquad::HighPass, sr, f2, q, 0);
    apLb = apLa; apHb = apHa;
    att = 1.0f - std::exp (-1.0f / (0.012f * (float) sr));
    rel = 1.0f - std::exp (-1.0f / (0.16f * (float) sr));
    lastPreset = -1;
    ready = true;
    reset();
}

void Enhancer::reset()
{
    for (auto* b : { &lp1a, &lp1b, &hp1a, &hp1b, &lp2a, &lp2b, &hp2a, &hp2b, &apLa, &apLb, &apHa, &apHb, &air }) b->reset();
    for (auto& b : band) b.env = 0;
}

void Enhancer::update (const MixerSettings& s)
{
    if (! ready) prepare (sr);
    const float a = std::clamp (s.enhAmount, 0.0f, 1.0f);
    const int pi = std::clamp (s.enhPreset, 0, (int) enhancerPresets().size() - 1);
    if (pi == lastPreset && std::abs (a - lastAmount) < 1e-4f) return;
    const auto& p = enhancerPresets()[(size_t) pi];
    const EnhancerBand* src[3] = { &p.low, &p.mid, &p.high };
    for (int i = 0; i < 3; ++i)
    {
        const auto& e = *src[i];
        auto& b = band[(size_t) i];
        b.thr = e.threshDb;
        b.ratio = 1.0f + (e.ratio - 1.0f) * a;
        // auto make-up: half of what the compressor takes off at the threshold + 12 dB
        const float makeup = 12.0f * (1.0f - 1.0f / b.ratio) * 0.5f;
        b.gain = dbToGain ((e.gainDb + makeup) * a);
        b.drive = e.drive * a;
        b.width = 1.0f + (e.width - 1.0f) * a;
    }
    if (std::abs (p.airDb * a) > 0.05f) air.set (Biquad::HighShelf, sr, 10000.0, 0.7, p.airDb * a); else air.bypass();
    lastPreset = pi; lastAmount = a;
}

void Enhancer::process (const MixerSettings&, float& l, float& r)
{
    float lowL = l, lowR = r;   lp1a.process (lowL, lowR); lp1b.process (lowL, lowR);
    float restL = l, restR = r; hp1a.process (restL, restR); hp1b.process (restL, restR);
    float midL = restL, midR = restR; lp2a.process (midL, midR); lp2b.process (midL, midR);
    float hiL = restL, hiR = restR;   hp2a.process (hiL, hiR); hp2b.process (hiL, hiR);
    // keep the low band in phase with the mid + high sum (LR4 all-pass at the upper split)
    float aL = lowL, aR = lowR, bL = lowL, bR = lowR;
    apLa.process (aL, aR); apLb.process (aL, aR); apHa.process (bL, bR); apHb.process (bL, bR);
    lowL = aL + bL; lowR = aR + bR;

    float* bl[3] = { &lowL, &midL, &hiL };
    float* br[3] = { &lowR, &midR, &hiR };
    float outL = 0, outR = 0;
    for (int i = 0; i < 3; ++i)
    {
        auto& b = band[(size_t) i];
        float x = *bl[i], y = *br[i];
        const float db = 20.0f * std::log10 (std::max (std::abs (x), std::abs (y)) + 1e-9f);
        const float over = db - b.thr;
        float gr = over > 0 ? over * (1.0f - 1.0f / b.ratio) : 0.0f;
        b.env += (gr - b.env) * (gr > b.env ? att : rel);
        const float g = std::pow (10.0f, -b.env / 20.0f) * b.gain;
        x *= g; y *= g;
        if (b.drive > 0.001f)
        {
            const float k = 1.0f + 3.0f * b.drive;
            const float norm = 1.0f / std::tanh (k);
            x = (1.0f - b.drive) * x + b.drive * std::tanh (k * x) * norm;
            y = (1.0f - b.drive) * y + b.drive * std::tanh (k * y) * norm;
        }
        if (std::abs (b.width - 1.0f) > 0.001f)
        {
            const float m = 0.5f * (x + y), sd = 0.5f * (x - y) * b.width;
            x = m + sd; y = m - sd;
        }
        outL += x; outR += y;
    }
    air.process (outL, outR);
    l = outL; r = outR;
}

void MasterBus::prepare (double sampleRate)
{
    sr = sampleRate > 0 ? sampleRate : 44100.0;
    dirty = true;
    enhancer.prepare (sr);
    reset();
}

void MasterBus::reset()
{
    for (auto* b : { &hp1, &hp2, &low, &mud, &presence, &air, &lp1, &lp2 }) b->reset();
    envDb = 0; limGain = 1; lookL.fill (0); lookR.fill (0); lookPos = 0;
    enhancer.reset();
}

static bool sameEq (const MixerSettings& a, const MixerSettings& b)
{
    return a.rumbleHz == b.rumbleHz && a.lowDb == b.lowDb && a.mudDb == b.mudDb && a.presenceDb == b.presenceDb
        && a.airDb == b.airDb && a.hissHz == b.hissHz;
}

void MasterBus::update (const MixerSettings& s)
{
    if (! dirty && sameEq (s, last)) return;
    // 4th-order rumble filter (two Butterworth stages)
    if (s.rumbleHz > 20.5f) { hp1.set (Biquad::HighPass, sr, s.rumbleHz, 0.541, 0); hp2.set (Biquad::HighPass, sr, s.rumbleHz, 1.307, 0); }
    else { hp1.bypass(); hp2.bypass(); }
    if (std::abs (s.lowDb) > 0.05f) low.set (Biquad::LowShelf, sr, 120.0, 0.7, s.lowDb); else low.bypass();
    if (std::abs (s.mudDb) > 0.05f) mud.set (Biquad::Peak, sr, 300.0, 1.0, s.mudDb); else mud.bypass();
    if (std::abs (s.presenceDb) > 0.05f) presence.set (Biquad::Peak, sr, 3000.0, 0.9, s.presenceDb); else presence.bypass();
    if (std::abs (s.airDb) > 0.05f) air.set (Biquad::HighShelf, sr, 9000.0, 0.7, s.airDb); else air.bypass();
    if (s.hissHz < 19500.0f) { lp1.set (Biquad::LowPass, sr, s.hissHz, 0.541, 0); lp2.set (Biquad::LowPass, sr, s.hissHz, 1.307, 0); }
    else { lp1.bypass(); lp2.bypass(); }
    last = s;
    dirty = false;
}

void MasterBus::process (const MixerSettings& s, float* L, float* R, int n, MixerMeters* meters)
{
    float peakL = 0, peakR = 0, maxGr = 0;
    antiDenormal (L, R, n, denormSeed);
    if (! s.masterOn)
    {
        const float g = dbToGain (s.outputDb);
        for (int i = 0; i < n; ++i)
        {
            L[i] *= g; R[i] *= g;
            peakL = std::max (peakL, std::abs (L[i])); peakR = std::max (peakR, std::abs (R[i]));
        }
    }
    else
    {
        update (s);
        const bool enh = s.enhOn && s.enhAmount > 0.001f;
        if (enh) enhancer.update (s);
        const float thr = s.compThreshDb, ratio = std::max (1.0f, s.compRatio);
        const float att = 1.0f - std::exp (-1.0f / (std::max (0.1f, s.compAttackMs) * 0.001f * (float) sr));
        const float rel = 1.0f - std::exp (-1.0f / (std::max (5.0f, s.compReleaseMs) * 0.001f * (float) sr));
        const float makeup = dbToGain (s.compMakeupDb);
        const float ceiling = dbToGain (std::min (0.0f, s.limiterCeilingDb));
        const float outTarget = dbToGain (s.outputDb);
        const int D = (int) lookL.size();
        const float limAtt = 1.0f - std::exp (-1.0f / (D * 0.25f));
        const float limRel = 1.0f - std::exp (-1.0f / (0.08f * (float) sr));
        const float w = std::clamp (s.width, 0.0f, 2.0f);

        for (int i = 0; i < n; ++i)
        {
            float l = L[i], r = R[i];
            hp1.process (l, r); hp2.process (l, r);
            low.process (l, r); mud.process (l, r); presence.process (l, r); air.process (l, r);
            lp1.process (l, r); lp2.process (l, r);
            if (enh) enhancer.process (s, l, r);

            if (w != 1.0f)
            {
                float m = 0.5f * (l + r), sd = 0.5f * (l - r) * w;
                l = m + sd; r = m - sd;
            }

            // compressor: peak detector in dB, soft knee 6 dB
            float lvl = std::max (std::abs (l), std::abs (r));
            float db = 20.0f * std::log10 (lvl + 1e-9f);
            float over = db - thr;
            float gr = 0;
            if (over > 3.0f) gr = over * (1.0f - 1.0f / ratio);
            else if (over > -3.0f) { float k = over + 3.0f; gr = (1.0f - 1.0f / ratio) * k * k / 12.0f; }
            envDb += (gr - envDb) * (gr > envDb ? att : rel);
            float g = std::pow (10.0f, -envDb / 20.0f) * makeup;
            l *= g; r *= g;
            maxGr = std::max (maxGr, envDb);

            outGainSmoothed += (outTarget - outGainSmoothed) * 0.001f;
            l *= outGainSmoothed; r *= outGainSmoothed;

            if (s.limiterOn)
            {
                // look-ahead limiter: the gain falls before the peak reaches the output
                float pk = std::max (std::abs (l), std::abs (r));
                float need = pk > ceiling ? ceiling / pk : 1.0f;
                limGain += (need - limGain) * (need < limGain ? limAtt : limRel);
                float dl = lookL[(size_t) lookPos], dr = lookR[(size_t) lookPos];
                lookL[(size_t) lookPos] = l; lookR[(size_t) lookPos] = r;
                lookPos = (lookPos + 1) % D;
                l = dl * limGain; r = dr * limGain;
                // safety: nothing passes the ceiling
                l = std::clamp (l, -ceiling, ceiling);
                r = std::clamp (r, -ceiling, ceiling);
                maxGr = std::max (maxGr, -20.0f * std::log10 (std::max (limGain, 1e-4f)));
            }
            L[i] = l; R[i] = r;
            peakL = std::max (peakL, std::abs (l)); peakR = std::max (peakR, std::abs (r));
        }
    }
    if (meters != nullptr)
    {
        meters->masterL.store (std::max (peakL, meters->masterL.load() * 0.85f));
        meters->masterR.store (std::max (peakR, meters->masterR.load() * 0.85f));
        meters->gainReductionDb.store (maxGr);
    }
}
} // namespace cp
