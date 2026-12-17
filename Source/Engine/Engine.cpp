#include "Engine.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace cp
{
static constexpr int kPassThrough = 3;

Engine::Engine()
{
    for (auto& p : playStep) p.store (-1);
    for (auto& p : labelPool) p.store (0);
    voices.reserve (512);
    inputMap.fill (-1);
}

void Engine::prepare (double sr) { sampleRate = sr > 0 ? sr : 44100.0; reset(); }

void Engine::reset()
{
    voices.clear();
    held.clear(); latched.clear(); chordPool.clear();
    inputMap.fill (-1);
    active = false;
    pos.fill (0); nextK.fill (0); running.fill (false);
    for (auto& p : playStep) p.store (-1);
    recState = RecState::Idle; recStateAtomic.store (0);
}

int Engine::totalSteps (int s) const
{
    auto& ss = settings.section[(size_t) s];
    return stepsPerBar (settings.timeSig, ss.rate) * std::clamp (ss.bars, 1, 8);
}

double Engine::stepTime (int s, long long k) const
{
    double sq = stepQuarters (s);
    double swing = std::clamp ((double) settings.section[(size_t) s].swing, 0.0, 0.5);
    return k * sq + ((k & 1) ? swing * sq : 0.0);
}

long long Engine::firstStepAtOrAfter (int s, double p) const
{
    long long k = (long long) std::floor (p / stepQuarters (s)) - 1;
    if (k < 0) k = 0;
    while (stepTime (s, k) < p - 1e-9) ++k;
    return k;
}

void Engine::resetSection (int s, double p)
{
    pos[(size_t) s] = p;
    nextK[(size_t) s] = firstStepAtOrAfter (s, p);
}

std::vector<int> Engine::defaultTriad (const EngineSettings& s)
{
    int tonic = 60 + s.key - (s.key > 6 ? 12 : 0);
    return { degreeToNote (tonic, s.scale, 0), degreeToNote (tonic, s.scale, 2), degreeToNote (tonic, s.scale, 4) };
}

std::vector<int> Engine::effectiveHeld() const
{
    if (! held.empty()) return held;
    if (settings.latch && ! latched.empty()) return latched;
    if (settings.play) return defaultTriad (settings);
    return {};
}

void Engine::chordTonic (int lowest, const EngineSettings& s, int& tonic, int& degreeOffset)
{
    degreeOffset = 0;
    tonic = lowest;
    if (s.scaleLock)
    {
        // stay inside the key: the held note selects the starting degree
        int snapped = snapToScale (lowest, s.key, s.scale);
        int keyTonic = snapped - (((snapped - s.key) % 12) + 12) % 12;
        int n = (int) scales()[(size_t) std::clamp (s.scale, 0, (int) scales().size() - 1)].intervals.size();
        for (int d = 0; d < n; ++d)
            if (degreeToNote (keyTonic, s.scale, d) == snapped) { degreeOffset = d; break; }
        tonic = keyTonic;
    }
}

std::vector<int> Engine::chordNotesForRow (int row) const
{
    auto h = effectiveHeld();
    int lowest = h.empty() ? defaultTriad (settings)[0] : h.front();
    int tonic, off;
    chordTonic (lowest, settings, tonic, off);
    auto notes = buildChord (tonic, settings.scale, row + off, settings.chordType,
                             settings.inversion, settings.voicing);
    return notes;
}

int Engine::arpRowToNote (const std::vector<int>& pool, int row, ArpMode mode, int key, int scale)
{
    if (pool.empty()) return -1;
    if (mode == ArpMode::ScaleSteps)
    {
        int base = snapToScale (pool.front(), key, scale);
        int keyTonic = base - (((base - key) % 12) + 12) % 12;
        int n = (int) scales()[(size_t) std::clamp (scale, 0, (int) scales().size() - 1)].intervals.size();
        int d0 = 0;
        for (int d = 0; d < n; ++d)
            if (degreeToNote (keyTonic, scale, d) == base) { d0 = d; break; }
        return degreeToNote (keyTonic, scale, d0 + row);
    }
    int n = (int) pool.size();
    return pool[(size_t) (row % n)] + 12 * (row / n);
}

bool Engine::sectionRunning (int s) const
{
    if (s == RecordSection) return settings.recordPlayback && ! patterns[RecordSection].empty();
    return active && settings.section[(size_t) s].enabled;
}

void Engine::primeChordPool()
{
    // Use the chord at or before the current position, so Follow has notes from the first step.
    auto& p = patterns[ChordSection];
    chordPool.clear();
    lastChordRows.clear();
    if (p.empty()) return;
    int total = totalSteps (ChordSection);
    long long k = nextK[ChordSection];
    int idx = (int) (((k % total) + total) % total);
    const SeqNote* best = nullptr;
    for (auto& n : p.notes)
        if (n.start <= idx + 1e-9 && n.start < total) best = &n;
    if (! best)
        for (auto& n : p.notes) if (n.start < total) best = &n; // wrap to last chord
    lastChordRows.clear();
    if (best)
        for (auto& n : p.notes)
            if (n.start == best->start) lastChordRows.push_back (n.row);
    rebuildChordPool();
}

// ---------------------------------------------------------------------------
void Engine::schedule (int note, int vel, double on, double off, int source)
{
    if (note < 0 || note > 127) return;
    Voice v;
    v.note = note; v.vel = std::clamp (vel, 1, 127);
    v.onClock = on; v.offClock = std::max (off, on + 0.01);
    v.source = source; v.alive = true;
    voices.push_back (v);
}

void Engine::emitOn (Voice& v, int offset, std::vector<MidiEvent>& out)
{
    // retrigger: one sounding instance per pitch
    for (auto& o : voices)
        if (&o != &v && o.alive && o.started && o.note == v.note)
            emitOff (o, offset, out);
    out.push_back (MidiEvent::noteOn (settings.outChannel, v.note, v.vel, offset));
    v.started = true;
    if (v.source != RecordSection) recordNoteOn (v.note, v.vel, clock);
}

void Engine::emitOff (Voice& v, int offset, std::vector<MidiEvent>& out)
{
    if (v.alive && v.started)
    {
        out.push_back (MidiEvent::noteOff (settings.outChannel, v.note, offset));
        if (v.source != RecordSection) recordNoteOff (v.note, clock);
    }
    v.alive = false;
}

void Engine::killSource (int source, int offset, std::vector<MidiEvent>& out)
{
    for (auto& v : voices)
        if (v.alive && v.source == source) emitOff (v, offset, out);
}

void Engine::killAll (int offset, std::vector<MidiEvent>& out)
{
    for (auto& v : voices) if (v.alive) emitOff (v, offset, out);
}

void Engine::fireStep (int s, long long k, double clockAt)
{
    auto& ss = settings.section[(size_t) s];
    const int total = totalSteps (s);
    const int idx = (int) (k % total);
    playStep[(size_t) s].store (idx);
    const double sq = stepQuarters (s);
    std::uniform_real_distribution<float> u (0.f, 1.f);

    const bool followMode = settings.follow && settings.section[ArpSection].enabled && s == ChordSection;

    std::vector<int> newRows;
    for (auto& n : patterns[(size_t) s].notes)
    {
        if (n.start < idx - 1e-9 || n.start >= idx + 1 - 1e-9 || n.start >= total) continue;

        double on = clockAt + (n.start - idx) * sq;
        double len = std::max (0.02, std::min (n.length, total - n.start) * sq * ss.gate);
        int vel = (int) std::lround (n.velocity * ss.velocity * 127.0f);

        if (s == ChordSection)
        {
            newRows.push_back (n.row);
            if (followMode) continue;   // chord feeds the arp pool instead of sounding
            auto notes = chordNotesForRow (n.row);
            for (auto& x : notes) x += 12 * ss.octave;
            if (u (rng) > ss.density) continue;
            for (int x : notes) schedule (x, vel, on, on + len, ChordSection);
        }
        else if (s == ArpSection)
        {
            if (u (rng) > ss.density) continue;
            std::vector<int> pool = (settings.follow && settings.section[ChordSection].enabled && ! chordPool.empty())
                                        ? chordPool : effectiveHeld();
            std::sort (pool.begin(), pool.end());
            int note = arpRowToNote (pool, n.row, settings.arpMode, settings.key, settings.scale);
            if (note >= 0) schedule (note + 12 * ss.octave, vel, on, on + len, ArpSection);
        }
        else
        {
            if (u (rng) > ss.density) continue;
            schedule (n.row + 12 * ss.octave, vel, on, on + len, RecordSection);
        }
    }

    if (s == ChordSection && ! newRows.empty())
    {
        lastChordRows = newRows;
        rebuildChordPool();
    }
}

void Engine::rebuildChordPool()
{
    chordPool.clear();
    for (int r : lastChordRows)
        for (int x : chordNotesForRow (r))
            chordPool.push_back (x + 12 * settings.section[ChordSection].octave);
    std::sort (chordPool.begin(), chordPool.end());
    chordPool.erase (std::unique (chordPool.begin(), chordPool.end()), chordPool.end());
}

// ---------------------------------------------------------------------------
void Engine::updateActivity (int offset, std::vector<MidiEvent>& out)
{
    bool nowActive = ! effectiveHeld().empty();
    if (nowActive && ! active)
    {
        active = true;
        for (int s : { (int) ArpSection, (int) ChordSection })
        {
            if (settings.retrigger == Retrigger::Restart) resetSection (s, 0);
            else resetSection (s, pos[(size_t) s]);
        }
        primeChordPool();
    }
    else if (nowActive && ! lastChordRows.empty())
    {
        rebuildChordPool(); // held notes changed: transpose the current chord
    }
    else if (! nowActive && active)
    {
        active = false;
        killSource (ArpSection, offset, out);
        killSource (ChordSection, offset, out);
        playStep[ArpSection].store (-1);
        playStep[ChordSection].store (-1);
    }
}

void Engine::handleInput (const MidiEvent& e, std::vector<MidiEvent>& out)
{
    const bool generating = settings.section[ArpSection].enabled || settings.section[ChordSection].enabled;

    if (e.isNoteOn())
    {
        int n = e.data1;
        int mapped = settings.scaleLock ? snapToScale (n, settings.key, settings.scale) : n;
        inputMap[(size_t) n] = mapped;
        if (held.empty() && settings.latch) latched.clear();
        if (std::find (held.begin(), held.end(), mapped) == held.end())
        {
            held.push_back (mapped);
            std::sort (held.begin(), held.end());
        }
        if (settings.latch) { latched = held; }

        if (! generating)
        {
            Voice v; v.note = mapped; v.vel = e.data2; v.onClock = clock;
            v.offClock = std::numeric_limits<double>::max(); v.source = kPassThrough; v.alive = true;
            voices.push_back (v);
            emitOn (voices.back(), e.sampleOffset, out);
        }
        updateActivity (e.sampleOffset, out);
    }
    else if (e.isNoteOff())
    {
        int n = e.data1;
        int mapped = inputMap[(size_t) n] >= 0 ? inputMap[(size_t) n] : n;
        inputMap[(size_t) n] = -1;
        held.erase (std::remove (held.begin(), held.end(), mapped), held.end());
        for (auto& v : voices)
            if (v.alive && v.source == kPassThrough && v.note == mapped) emitOff (v, e.sampleOffset, out);
        updateActivity (e.sampleOffset, out);
    }
    else
    {
        out.push_back (e); // CCs, pitch bend, aftertouch… pass through untouched
    }
}

void Engine::advance (int segStart, int segLen, double bpm, std::vector<MidiEvent>& out)
{
    if (segLen <= 0) return;
    const double dtQ = segLen * bpm / (60.0 * sampleRate);
    const double E0 = clock;

    for (int s = 0; s < NumSections; ++s)
    {
        bool r = sectionRunning (s);
        if (r && ! running[(size_t) s] && s == RecordSection
            && settings.retrigger != Retrigger::Host) resetSection (s, 0);
        if (! r && running[(size_t) s]) playStep[(size_t) s].store (-1);
        running[(size_t) s] = r;
    }

    auto toOffset = [&] (double rel)
    {
        int o = segStart + (int) std::floor (rel / dtQ * segLen);
        return std::clamp (o, segStart, segStart + segLen - 1);
    };

    for (int guard = 0; guard < 4096; ++guard)
    {
        // find the next event in this segment
        double best = dtQ; int kind = -1; Voice* bv = nullptr;
        for (auto& v : voices)
        {
            if (! v.alive) continue;
            if (v.started)
            {
                double t = std::max (0.0, v.offClock - E0);
                if (t < best || (t <= best && kind > 0)) { best = t; kind = 0; bv = &v; }
            }
        }
        for (auto& v : voices)
        {
            if (! v.alive || v.started) continue;
            double t = std::max (0.0, v.onClock - E0);
            if (t < best) { best = t; kind = 1; bv = &v; }
        }
        // section steps: chord first so Follow can feed the arp at the same instant
        for (int s : { (int) ChordSection, (int) ArpSection, (int) RecordSection })
        {
            if (! running[(size_t) s]) continue;
            double t = std::max (0.0, stepTime (s, nextK[(size_t) s]) - pos[(size_t) s]);
            if (t < best || (kind == 1 && t <= best)) { best = t; kind = 10 + s; bv = nullptr; }
        }
        if (kind < 0) break;

        clock = E0 + best;
        int off = toOffset (best);
        if (kind == 0)      emitOff (*bv, off, out);
        else if (kind == 1) emitOn (*bv, off, out);
        else
        {
            int s = kind - 10;
            fireStep (s, nextK[(size_t) s], clock);
            nextK[(size_t) s]++;
        }
    }

    for (int s = 0; s < NumSections; ++s)
        if (running[(size_t) s] || settings.retrigger == Retrigger::Host) pos[(size_t) s] += dtQ;
    clock = E0 + dtQ;

    if (recState == RecState::Recording)
    {
        double len = settings.section[RecordSection].bars * settings.timeSig.quartersPerBar();
        if (clock - recStart >= len) finishRecording (recStart + len);
    }

    voices.erase (std::remove_if (voices.begin(), voices.end(), [] (const Voice& v) { return ! v.alive; }), voices.end());
}

void Engine::process (const std::vector<MidiEvent>& in, int numSamples, const HostInfo& host,
                      std::vector<MidiEvent>& out)
{
    out.clear();

    if (panicRequest.exchange (false))
    {
        killAll (0, out);
        for (int ch = 1; ch <= 16; ++ch)
        {
            out.push_back (MidiEvent::cc (ch, 123, 0, 0));
            out.push_back (MidiEvent::cc (ch, 120, 0, 0));
        }
        held.clear(); latched.clear(); inputMap.fill (-1);
        voices.clear();
        updateActivity (0, out);
    }

    if (int r = recRequest.exchange (0))
    {
        if (r == 1)
        {
            if (! settings.overdub) patterns[RecordSection].clear();
            recState = RecState::Armed;
            recOnClock.fill (-1);
        }
        else if (recState == RecState::Recording) finishRecording (clock);
        else recState = RecState::Idle;
    }

    double bpm = (settings.syncToHost && host.valid) ? host.bpm : settings.bpm;
    if (bpm <= 1) bpm = 120;
    currentBpm = bpm;

    // Host-locked positions
    if (settings.retrigger == Retrigger::Host && host.valid && host.playing)
    {
        for (int s = 0; s < NumSections; ++s)
        {
            double len = totalSteps (s) * stepQuarters (s);
            double hp = std::fmod (host.ppq, len);
            if (hp < 0) hp += len;
            double cur = std::fmod (pos[(size_t) s], len);
            if (! hostWasPlaying || std::abs (hp - cur) > 1e-3)
                resetSection (s, host.ppq);
        }
    }
    hostWasPlaying = host.valid && host.playing;

    // latch / play changes can alter activity outside of note events
    if (! settings.latch) latched.clear();
    updateActivity (0, out);

    int cur = 0;
    for (auto& e : in)
    {
        int at = std::clamp (e.sampleOffset, 0, numSamples);
        advance (cur, at - cur, bpm, out);
        cur = at;
        MidiEvent ev = e; ev.sampleOffset = std::min (at, numSamples - 1);
        handleInput (ev, out);
    }
    advance (cur, numSamples - cur, bpm, out);

    std::stable_sort (out.begin(), out.end(), [] (const MidiEvent& a, const MidiEvent& b)
    {
        if (a.sampleOffset != b.sampleOffset) return a.sampleOffset < b.sampleOffset;
        return ! a.isNoteOn() && b.isNoteOn();
    });

    // label context for the UI
    auto pool = (settings.follow && settings.section[ChordSection].enabled && ! chordPool.empty())
                    ? chordPool : effectiveHeld();
    if (pool.empty()) pool = defaultTriad (settings);
    int n = std::min ((int) pool.size(), 16);
    for (int i = 0; i < n; ++i) labelPool[(size_t) i].store (pool[(size_t) i]);
    labelPoolSize.store (n);
    auto h = effectiveHeld();
    int tonic, offs;
    chordTonic (h.empty() ? defaultTriad (settings)[0] : h.front(), settings, tonic, offs);
    labelTonic.store (tonic);
    labelDegreeOffset.store (offs);
    recStateAtomic.store ((int) recState);
}

std::vector<int> Engine::getLabelPool() const
{
    std::vector<int> p;
    int n = labelPoolSize.load();
    for (int i = 0; i < n; ++i) p.push_back (labelPool[(size_t) i].load());
    return p;
}

// ---------------------------------------------------------------------------
void Engine::recordNoteOn (int note, int vel, double c)
{
    if (recState == RecState::Armed)
    {
        recState = RecState::Recording;
        recStart = c;
        recOnClock.fill (-1);
    }
    if (recState != RecState::Recording) return;
    const double len = settings.section[RecordSection].bars * settings.timeSig.quartersPerBar();
    if (c - recStart >= len - 1e-9) { finishRecording (recStart + len); return; }
    recOnClock[(size_t) note] = c;
    recOnVel[(size_t) note] = vel;
}

void Engine::recordNoteOff (int note, double c)
{
    if (recState != RecState::Recording) return;
    double on = recOnClock[(size_t) note];
    if (on < 0) return;
    recOnClock[(size_t) note] = -1;

    auto& rs = settings.section[RecordSection];
    const double sq = rateToQuarters (rs.rate);
    const double total = totalSteps (RecordSection);
    double start = (on - recStart) / sq;
    double end = (c - recStart) / sq;

    if (settings.quantize)
    {
        double g = rateToQuarters (settings.quantizeRate) / sq;   // grid in steps
        double s = settings.quantizeStrength;
        double qs = std::round (start / g) * g;
        double qe = std::round (end / g) * g;
        if (qe <= qs) qe = qs + g;
        start += (qs - start) * s;
        end += (qe - end) * s;
    }
    if (start >= total - 1e-6) return;   // quantized past the end of the clip
    if (start < 0) start = 0;

    int pitch = note;
    if (settings.scaleLock) pitch = snapToScale (pitch, settings.key, settings.scale);

    SeqNote n;
    n.start = start;
    n.length = std::max (0.05, std::min (end - start, total - start));
    n.row = pitch;
    n.velocity = recOnVel[(size_t) note] / 127.0f;
    patterns[RecordSection].notes.push_back (n);
    patterns[RecordSection].sortByTime();
}

void Engine::finishRecording (double c)
{
    for (int i = 0; i < 128; ++i)
        if (recOnClock[(size_t) i] >= 0) recordNoteOff (i, c);
    recState = RecState::Idle;
}
} // namespace cp
