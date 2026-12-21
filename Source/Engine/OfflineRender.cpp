#include "OfflineRender.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <memory>

namespace cp
{
namespace
{
template <typename BlockFn>
void runEngine (const EngineSettings& settings, const std::array<Pattern, NumSections>& patterns,
                const std::vector<int>& held, double quarters, double sr, double tailSeconds,
                bool recordOnly, const UserPatternSet* user, BlockFn&& onBlock)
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
        for (int sec : { (int) ArpSection, (int) ChordSection, (int) MelodySection, (int) BassSection })
            eng.settings.section[(size_t) sec].enabled = false;
    }
    eng.patterns = patterns;
    if (user != nullptr)
    {
        eng.userPatterns = user->patterns;
        eng.userOwned = user->owned;
    }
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
                                    const std::vector<int>& held, double quarters, bool recordOnly,
                                    const UserPatternSet* user)
{
    const double sr = 48000.0;
    const double samplesPerQ = sr * 60.0 / settings.bpm;
    std::vector<TimedNote> notes;
    std::map<int, size_t> open;
    runEngine (settings, patterns, held, quarters, sr, 0.0, recordOnly, user, [&] (long long s, int, const std::vector<MidiEvent>& out)
    {
        for (auto& e : out)
        {
            double q = (s + e.sampleOffset) / samplesPerQ;
            int key = (e.channel() << 8) | e.data1;
            if (e.isNoteOn())
            {
                if (open.count (key)) { notes[open[key]].lengthQ = q - notes[open[key]].startQ; }
                open[key] = notes.size();
                TimedNote tn { q, 0.0, e.data1, e.data2 };
                tn.source = e.source;
                tn.channel = e.channel();
                notes.push_back (tn);
            }
            else if (e.isNoteOff() && open.count (key))
            {
                auto& n = notes[open[key]];
                n.lengthQ = std::max (0.01, q - n.startQ);
                open.erase (key);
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
    runEngine (settings, patterns, held, quarters, sr, tailSeconds, recordOnly, nullptr, [&] (long long, int n, const std::vector<MidiEvent>& out)
    {
        synth.render (out, l.data(), r.data(), n);
        left.insert (left.end(), l.begin(), l.begin() + n);
        right.insert (right.end(), r.begin(), r.begin() + n);
    });
}

void renderSections (std::array<HybridSynth, NumSections>& synths, const std::vector<MidiEvent>& events,
                     float* left, float* right, int n, std::vector<MidiEvent>& scratch,
                     std::vector<float>& tmpL, std::vector<float>& tmpR, int passThroughSection,
                     const MixerSettings* mixer, MixerMeters* meters, DrumKitSynth* drums, TrackRack* rack)
{
    if ((int) tmpL.size() < n) { tmpL.resize ((size_t) n); tmpR.resize ((size_t) n); }
    std::fill (left, left + n, 0.0f);
    std::fill (right, right + n, 0.0f);
    for (int sec = 0; sec < NumSections; ++sec)
    {
        scratch.clear();
        for (auto& e : events)
        {
            bool isNote = e.isNoteOn() || e.isNoteOff();
            int src = e.source >= 0 ? e.source : passThroughSection;
            // notes and a section's own CCs (behaviour expression) go to that section; host CCs to all
            if ((! isNote && e.source < 0) || src == sec) scratch.push_back (e);
        }
        if (rack != nullptr && rack->sf[(size_t) sec] != nullptr) rack->sf[(size_t) sec]->render (scratch, tmpL.data(), tmpR.data(), n);
        else if (sec == DrumsSection && drums != nullptr) drums->render (scratch, tmpL.data(), tmpR.data(), n);
        else synths[(size_t) sec].render (scratch, tmpL.data(), tmpR.data(), n);
        if (rack != nullptr) rack->fx[(size_t) sec].process (rack->fxSettings[(size_t) sec], tmpL.data(), tmpR.data(), n, rack->bpm);
        float gl = 1, gr = 1;
        if (mixer != nullptr) sectionGains (*mixer, sec, gl, gr);
        float pk = 0;
        for (int i = 0; i < n; ++i)
        {
            float a = tmpL[(size_t) i] * gl, b = tmpR[(size_t) i] * gr;
            left[i] += a; right[i] += b;
            pk = std::max (pk, std::max (std::abs (a), std::abs (b)));
        }
        if (meters != nullptr)
            meters->section[(size_t) sec].store (std::max (pk, meters->section[(size_t) sec].load() * 0.85f));
    }
}

void renderAudioMulti (const EngineSettings& settings, const std::array<Pattern, NumSections>& patterns,
                       const std::array<SynthParams, NumSections>& params, const std::vector<int>& held,
                       double quarters, double sr, double tailSeconds,
                       std::vector<float>& left, std::vector<float>& right, bool recordOnly,
                       const MixerSettings* mixer, int drumKit, const UserPatternSet* user, const TrackSetup* tracks)
{
    std::unique_ptr<TrackRack> rack;
    if (tracks != nullptr)
    {
        rack = std::make_unique<TrackRack>();
        rack->prepare (*tracks, sr, 256);
        rack->bpm = settings.bpm;
    }
    MasterBus master;
    master.prepare (sr);
    auto synths = std::make_unique<std::array<HybridSynth, NumSections>>();
    for (int i = 0; i < NumSections; ++i)
    {
        (*synths)[(size_t) i].prepare (sr, 256);
        (*synths)[(size_t) i].params = params[(size_t) i];
        (*synths)[(size_t) i].behavior = (int) settings.section[(size_t) i].behavior;
    }
    auto drums = std::make_unique<DrumKitSynth>();
    drums->prepare (sr, 256);
    drums->setKit (drumKit);
    drums->behavior = (int) settings.section[DrumsSection].behavior;
    left.clear(); right.clear();
    std::vector<float> l (256), r (256), tl, tr;
    std::vector<MidiEvent> scratch;
    runEngine (settings, patterns, held, quarters, sr, tailSeconds, recordOnly, user, [&] (long long, int n, const std::vector<MidiEvent>& out)
    {
        renderSections (*synths, out, l.data(), r.data(), n, scratch, tl, tr, ArpSection, mixer, nullptr, drums.get(), rack.get());
        if (mixer != nullptr) master.process (*mixer, l.data(), r.data(), n);
        left.insert (left.end(), l.begin(), l.begin() + n);
        right.insert (right.end(), r.begin(), r.begin() + n);
    });
}

void TrackRack::prepare (const TrackSetup& setup, double sampleRate, int block)
{
    for (int s = 0; s < NumSections; ++s)
    {
        sf[(size_t) s].reset();
        if (setup.usesSoundFont (s))
        {
            auto p = std::make_unique<SoundFontPlayer>();
            if (p->init (setup.bank, sampleRate))
            {
                p->setProgram (setup.sfProgram[(size_t) s], s == DrumsSection);
                sf[(size_t) s] = std::move (p);
            }
        }
        fx[(size_t) s].prepare (sampleRate, block);
        fxSettings[(size_t) s] = setup.fx[(size_t) s];
    }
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

std::vector<uint8_t> writeMidiFile (const std::vector<TimedNote>& notes, double bpm, TimeSig ts, int channel, bool useNoteChannels)
{
    const int ppq = 480;
    struct Ev { long tick; int order; uint8_t a, b, c; };
    std::vector<Ev> evs;
    for (auto& n : notes)
    {
        uint8_t ch = (uint8_t) (((useNoteChannels ? n.channel : channel) - 1) & 15);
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

std::vector<uint8_t> writeMidiTracks (const std::vector<MidiTrack>& tracks, double bpm, TimeSig ts, const std::string& songName)
{
    const int ppq = 480;
    auto meta = [] (std::vector<uint8_t>& trk, uint8_t type, const std::string& text)
    {
        putVar (trk, 0); trk.push_back (0xFF); trk.push_back (type);
        putVar (trk, (uint32_t) text.size());
        trk.insert (trk.end(), text.begin(), text.end());
    };
    std::vector<std::vector<uint8_t>> chunks;
    {
        // conductor track: tempo, time signature, song name
        std::vector<uint8_t> trk;
        meta (trk, 0x03, songName);
        uint32_t uspq = (uint32_t) std::lround (60000000.0 / bpm);
        putVar (trk, 0); trk.insert (trk.end(), { 0xFF, 0x51, 0x03, (uint8_t) (uspq >> 16), (uint8_t) (uspq >> 8), (uint8_t) uspq });
        int denPow = 0; while ((1 << denPow) < ts.den) ++denPow;
        putVar (trk, 0); trk.insert (trk.end(), { 0xFF, 0x58, 0x04, (uint8_t) ts.num, (uint8_t) denPow, 24, 8 });
        putVar (trk, 0); trk.insert (trk.end(), { 0xFF, 0x2F, 0x00 });
        chunks.push_back (trk);
    }
    for (auto& t : tracks)
    {
        struct Ev { long tick; int order; uint8_t a, b, c; };
        std::vector<Ev> evs;
        for (auto& n : t.notes)
        {
            uint8_t ch = (uint8_t) ((n.channel - 1) & 15);
            long on = std::lround (n.startQ * ppq);
            long off = std::max (on + 1, std::lround ((n.startQ + n.lengthQ) * ppq));
            evs.push_back ({ on, 1, (uint8_t) (0x90 | ch), (uint8_t) n.note, (uint8_t) std::clamp (n.velocity, 1, 127) });
            evs.push_back ({ off, 0, (uint8_t) (0x80 | ch), (uint8_t) n.note, 0 });
        }
        std::stable_sort (evs.begin(), evs.end(), [] (const Ev& x, const Ev& y) { return x.tick < y.tick || (x.tick == y.tick && x.order < y.order); });
        std::vector<uint8_t> trk;
        meta (trk, 0x03, t.name);          // track name (DAWs show it on the imported track)
        meta (trk, 0x04, t.name);          // instrument name
        long last = 0;
        for (auto& e : evs)
        {
            putVar (trk, (uint32_t) (e.tick - last)); last = e.tick;
            trk.push_back (e.a); trk.push_back (e.b); trk.push_back (e.c);
        }
        putVar (trk, 0); trk.insert (trk.end(), { 0xFF, 0x2F, 0x00 });
        chunks.push_back (trk);
    }
    std::vector<uint8_t> f { 'M', 'T', 'h', 'd' };
    put32 (f, 6); put16 (f, 1); put16 (f, (uint16_t) chunks.size()); put16 (f, ppq);
    for (auto& c : chunks)
    {
        f.insert (f.end(), { 'M', 'T', 'r', 'k' });
        put32 (f, (uint32_t) c.size());
        f.insert (f.end(), c.begin(), c.end());
    }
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
        s.row = n.note; s.velocity = n.velocity / 127.0f; s.source = n.source;
        p.notes.push_back (s);
    }
    p.sortByTime();
    return p;
}
} // namespace cp
