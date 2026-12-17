#include "OfflineRender.h"
#include <algorithm>
#include <cmath>
#include <map>

namespace cp
{
namespace
{
template <typename BlockFn>
void runEngine (const EngineSettings& settings, const std::array<Pattern, NumSections>& patterns,
                const std::vector<int>& held, double quarters, double sr, double tailSeconds,
                bool recordOnly, BlockFn&& onBlock)
{
    Engine eng;
    eng.settings = settings;
    eng.settings.syncToHost = false;
    eng.settings.play = false;
    eng.settings.latch = false;
    eng.settings.retrigger = Retrigger::Restart;
    eng.settings.recordPlayback = recordOnly;
    if (recordOnly)
    {
        eng.settings.section[ArpSection].enabled = false;
        eng.settings.section[ChordSection].enabled = false;
    }
    eng.patterns = patterns;
    eng.prepare (sr);

    const int block = 256;
    const double samplesPerQ = sr * 60.0 / settings.bpm;
    const long long total = (long long) std::ceil (quarters * samplesPerQ);
    const long long tail = (long long) (tailSeconds * sr);
    std::vector<MidiEvent> in, out;
    HostInfo host;
    bool first = true;
    for (long long s = 0; s < total + tail; s += block)
    {
        int n = (int) std::min<long long> (block, total + tail - s);
        in.clear();
        if (first && ! recordOnly)
            for (int h : held) in.push_back (MidiEvent::noteOn (1, h, 100, 0));
        first = false;
        if (s < total && s + n >= total && ! recordOnly)
        {
            int at = (int) (total - s);
            for (int h : held) in.push_back (MidiEvent::noteOff (1, h, std::min (at, n - 1)));
        }
        if (s < total && s + n >= total && recordOnly)
            eng.settings.recordPlayback = false, eng.requestPanic();
        eng.process (in, n, host, out);
        onBlock (s, n, out);
    }
}
} // namespace

std::vector<TimedNote> renderNotes (const EngineSettings& settings, const std::array<Pattern, NumSections>& patterns,
                                    const std::vector<int>& held, double quarters, bool recordOnly)
{
    const double sr = 48000.0;
    const double samplesPerQ = sr * 60.0 / settings.bpm;
    std::vector<TimedNote> notes;
    std::map<int, size_t> open;
    runEngine (settings, patterns, held, quarters, sr, 0.0, recordOnly, [&] (long long s, int, const std::vector<MidiEvent>& out)
    {
        for (auto& e : out)
        {
            double q = (s + e.sampleOffset) / samplesPerQ;
            if (e.isNoteOn())
            {
                if (open.count (e.data1)) { notes[open[e.data1]].lengthQ = q - notes[open[e.data1]].startQ; }
                open[e.data1] = notes.size();
                notes.push_back ({ q, 0.0, e.data1, e.data2 });
            }
            else if (e.isNoteOff() && open.count (e.data1))
            {
                auto& n = notes[open[e.data1]];
                n.lengthQ = std::max (0.01, q - n.startQ);
                open.erase (e.data1);
            }
        }
    });
    for (auto& [k, i] : open) notes[i].lengthQ = std::max (0.01, quarters - notes[i].startQ);
    return notes;
}

void renderAudio (const EngineSettings& settings, const std::array<Pattern, NumSections>& patterns,
                  const SynthParams& synthParams, const std::vector<int>& held, double quarters,
                  double sr, double tailSeconds, std::vector<float>& left, std::vector<float>& right, bool recordOnly)
{
    HybridSynth synth;
    synth.prepare (sr, 256);
    synth.params = synthParams;
    left.clear(); right.clear();
    std::vector<float> l (256), r (256);
    runEngine (settings, patterns, held, quarters, sr, tailSeconds, recordOnly, [&] (long long, int n, const std::vector<MidiEvent>& out)
    {
        synth.render (out, l.data(), r.data(), n);
        left.insert (left.end(), l.begin(), l.begin() + n);
        right.insert (right.end(), r.begin(), r.begin() + n);
    });
}

static void put32 (std::vector<uint8_t>& v, uint32_t x) { for (int i = 3; i >= 0; --i) v.push_back ((uint8_t) (x >> (i * 8))); }
static void put16 (std::vector<uint8_t>& v, uint16_t x) { v.push_back ((uint8_t) (x >> 8)); v.push_back ((uint8_t) x); }
static void putVar (std::vector<uint8_t>& v, uint32_t x)
{
    uint8_t buf[5]; int n = 0;
    buf[n++] = x & 0x7F;
    while ((x >>= 7)) buf[n++] = (uint8_t) ((x & 0x7F) | 0x80);
    while (n) v.push_back (buf[--n]);
}

std::vector<uint8_t> writeMidiFile (const std::vector<TimedNote>& notes, double bpm, TimeSig ts, int channel)
{
    const int ppq = 480;
    struct Ev { long tick; int order; uint8_t a, b, c; };
    std::vector<Ev> evs;
    uint8_t ch = (uint8_t) ((channel - 1) & 15);
    for (auto& n : notes)
    {
        long on = std::lround (n.startQ * ppq);
        long off = std::max (on + 1, std::lround ((n.startQ + n.lengthQ) * ppq));
        evs.push_back ({ on, 1, (uint8_t) (0x90 | ch), (uint8_t) n.note, (uint8_t) std::clamp (n.velocity, 1, 127) });
        evs.push_back ({ off, 0, (uint8_t) (0x80 | ch), (uint8_t) n.note, 0 });
    }
    std::stable_sort (evs.begin(), evs.end(), [] (const Ev& x, const Ev& y) { return x.tick < y.tick || (x.tick == y.tick && x.order < y.order); });

    std::vector<uint8_t> trk;
    // tempo + time signature meta events
    uint32_t uspq = (uint32_t) std::lround (60000000.0 / bpm);
    putVar (trk, 0); trk.insert (trk.end(), { 0xFF, 0x51, 0x03, (uint8_t) (uspq >> 16), (uint8_t) (uspq >> 8), (uint8_t) uspq });
    int denPow = 0; while ((1 << denPow) < ts.den) ++denPow;
    putVar (trk, 0); trk.insert (trk.end(), { 0xFF, 0x58, 0x04, (uint8_t) ts.num, (uint8_t) denPow, 24, 8 });
    putVar (trk, 0); trk.insert (trk.end(), { 0xFF, 0x03, 0x0B, 'C', 'h', 'o', 'r', 'd', 'p', 'e', 'g', 'g', 'i', 'o' });
    long last = 0;
    for (auto& e : evs)
    {
        putVar (trk, (uint32_t) (e.tick - last)); last = e.tick;
        trk.push_back (e.a); trk.push_back (e.b); trk.push_back (e.c);
    }
    putVar (trk, 0); trk.insert (trk.end(), { 0xFF, 0x2F, 0x00 });

    std::vector<uint8_t> f { 'M', 'T', 'h', 'd' };
    put32 (f, 6); put16 (f, 0); put16 (f, 1); put16 (f, ppq);
    f.insert (f.end(), { 'M', 'T', 'r', 'k' });
    put32 (f, (uint32_t) trk.size());
    f.insert (f.end(), trk.begin(), trk.end());
    return f;
}

std::vector<uint8_t> writeWav (const std::vector<float>& l, const std::vector<float>& r, int sampleRate)
{
    std::vector<uint8_t> w;
    auto le32 = [&] (uint32_t x) { for (int i = 0; i < 4; ++i) w.push_back ((uint8_t) (x >> (8 * i))); };
    auto le16 = [&] (uint16_t x) { w.push_back ((uint8_t) x); w.push_back ((uint8_t) (x >> 8)); };
    uint32_t frames = (uint32_t) l.size();
    w.insert (w.end(), { 'R', 'I', 'F', 'F' }); le32 (36 + frames * 4);
    w.insert (w.end(), { 'W', 'A', 'V', 'E', 'f', 'm', 't', ' ' }); le32 (16);
    le16 (1); le16 (2); le32 ((uint32_t) sampleRate); le32 ((uint32_t) sampleRate * 4); le16 (4); le16 (16);
    w.insert (w.end(), { 'd', 'a', 't', 'a' }); le32 (frames * 4);
    for (uint32_t i = 0; i < frames; ++i)
    {
        le16 ((uint16_t) (int16_t) std::lround (std::clamp (l[i], -1.f, 1.f) * 32767.f));
        le16 ((uint16_t) (int16_t) std::lround (std::clamp (r[i], -1.f, 1.f) * 32767.f));
    }
    return w;
}

Pattern notesToRecordPattern (const std::vector<TimedNote>& notes, double sq)
{
    Pattern p;
    for (auto& n : notes)
    {
        SeqNote s;
        s.start = n.startQ / sq; s.length = std::max (0.05, n.lengthQ / sq);
        s.row = n.note; s.velocity = n.velocity / 127.0f;
        p.notes.push_back (s);
    }
    p.sortByTime();
    return p;
}
} // namespace cp
