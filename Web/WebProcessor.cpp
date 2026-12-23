// The web version's processor: the plug-in's own parameter, pattern and sound code (extracted from
// Source/Plugin/PluginProcessor.cpp into ProcessorShared.inc at build time) plus a web audio path.
#include "PluginProcessor.h"
#include "FactoryPresets.h"
#include "Engine/Presets.h"
#include <map>

using namespace cp;

#include "ProcessorShared.inc"

ChordpeggioProcessor::ChordpeggioProcessor()
    : apvts (*this, nullptr, "PARAMS", createLayout())
{
    // the same start-up sequence as the plug-in (PluginProcessor.cpp's constructor)
    auto s = buildSettings();
    const ArpPreset* ap = &arpPresets()[0];
    for (auto& a : arpPresets()) if (std::string (a.name) == "Lute Fingerpicking") { ap = &a; break; }
    engine.patterns[ArpSection] = makeArpPattern (*ap, s.timeSig, 1);
    int bars = 4;
    auto& pr = chordProgressions()[0];
    engine.patterns[ChordSection] = makeChordPattern (pr, chordRhythms()[(size_t) pr.rhythm], s.timeSig, s.section[ChordSection].rate, bars);
    {
        auto& mp = melodyPresets();
        const LinePreset* m = &mp[0];
        for (auto& x : mp) if (std::string (x.name) == "Hero's Call") m = &x;
        engine.patterns[MelodySection] = makeLinePattern (*m, s.timeSig, 4, kMelodyRowOffset, kMelodyRows);
        auto& bp = bassPresets();
        const LinePreset* b = &bp[0];
        for (auto& x : bp) if (std::string (x.name) == "Root & Fifth Halves") b = &x;
        engine.patterns[BassSection] = makeLinePattern (*b, s.timeSig, 4, kBassRowOffset, kBassRows);
        for (auto& x : counterPresets()) if (std::string (x.name) == "Rising Answer")
            engine.patterns[CounterSection] = makeLinePattern (x, s.timeSig, 4, kCounterRowOffset, kCounterRows);
        for (auto& x : drumPresets()) if (std::string (x.name) == "Overworld Groove") engine.patterns[DrumsSection] = makeArpPattern (x, s.timeSig, 1);
    }
    synths = std::make_unique<std::array<HybridSynth, NumSections>>();
    const char* defaults[NumSections] = { "Concert Harp", "String Ensemble", "Concert Harp", "Elven Flute", "Cello & Bass Section",
                                          "French Horns", "Orchestral Battle Kit" };
    for (int i = 0; i < NumSections; ++i)
    {
        const char* mv = modalVersionOf (defaults[i]);
        sectionSynthNames[(size_t) i] = mv != nullptr ? mv : defaults[i];
        for (auto& sp : synthPresets())
            if (sectionSynthNames[(size_t) i] == sp.name) pendingSynth[(size_t) i] = sp.params;
    }
    static const char* fxIds[] = { "fxOn", "fxLowCut", "fxHighCut", "fxLow", "fxMid", "fxMidHz", "fxHigh", "fxUniVoices", "fxUniCents", "fxUniMix", "fxChoMix", "fxChoRate", "fxChoDepth", "fxDlyMix", "fxDlyTime", "fxDlyFb", "fxRevMix", "fxRevSize", "fxRevTone" };
    for (int sec = 0; sec < NumSections; ++sec)
    {
        for (int k = 0; k < 19; ++k) fxRaw[(size_t) sec].v[k] = apvts.getRawParameterValue (PID::sec (sec, fxIds[k]));
        srcRaw[(size_t) sec] = apvts.getRawParameterValue (PID::sec (sec, "src"));
        progRaw[(size_t) sec] = apvts.getRawParameterValue (PID::sec (sec, "sfprog"));
        autoProgram[(size_t) sec] = -1;
    }
    updateAutoPrograms();
    applyAutoSoundSources();
}

ChordpeggioProcessor::~ChordpeggioProcessor() = default;

void ChordpeggioProcessor::stopPlayback()
{
    if (auto* pp = apvts.getParameter ("play")) pp->setValueNotifyingHost (0.0f);
    engine.requestPanic();
}

juce::String ChordpeggioProcessor::sectionSoundLabel (int section) const
{
    section = juce::jlimit (0, NumSections - 1, section);
    if (sectionWantsSoundFont (section) && sfBank != nullptr)
    {
        const int prog = soundFontProgram (section);
        if (prog >= 0) return "SoundFont: " + juce::String (sfBank->presetName (section == DrumsSection ? 128 : 0, prog));
    }
    return sectionSynthNames[(size_t) section];
}

bool ChordpeggioProcessor::loadSoundFontMemory (const void* data, size_t size, const std::string& name, std::string& error)
{
    auto bank = SoundFontBank::loadFromMemory (data, size, name, error);
    if (bank == nullptr) return false;
    auto rack = std::make_unique<SfRack>();
    rack->bank = bank;
    for (auto& pl : rack->players)
    {
        pl = std::make_unique<SoundFontPlayer>();
        if (! pl->init (bank, sampleRate)) pl.reset();
    }
    sfActive = std::move (rack);
    sfBank = bank;
    lastSf.fill (false);
    stateChanged = true;
    return true;
}

void ChordpeggioProcessor::prepare (double sr, int maxBlock)
{
    sampleRate = sr;
    engine.prepare (sr);
    for (auto& sy : *synths) sy.prepare (sr, juce::jmax (maxBlock, 256));
    drumKit.prepare (sr, juce::jmax (maxBlock, 256));
    drumKit.setKit (pendingKit.load());
    synthDirty = true;
    synthScratch.reserve (2048);
    synthTmpL.assign ((size_t) juce::jmax (maxBlock, 4096), 0.0f);
    synthTmpR.assign ((size_t) juce::jmax (maxBlock, 4096), 0.0f);
    master.prepare (sr);
    for (auto& fx : trackFx) fx.prepare (sr, juce::jmax (maxBlock, 256));
    if (sfActive != nullptr) for (auto& pl : sfActive->players) if (pl != nullptr) pl->setSampleRate (sr);
    outEvents.reserve (2048);
}

// The plug-in's processBlock with only the built-in route (synth / SoundFont / drum kit per section).
void ChordpeggioProcessor::processBlock (const std::vector<MidiEvent>& in, float* ml, float* mr, int n)
{
    std::fill (ml, ml + n, 0.0f);
    std::fill (mr, mr + n, 0.0f);
    HostInfo host;   // no host: the page's own tempo and transport
    auto settings = buildSettings();
    lastBpm.store (settings.bpm);
    engine.settings = settings;
    engine.process (in, n, host, outEvents);

    if (synthDirty)
    {
        for (int i = 0; i < NumSections; ++i) (*synths)[(size_t) i].params = pendingSynth[(size_t) i];
        synthDirty = false;
    }
    if (pendingKit.load() != drumKit.getKit()) drumKit.setKit (pendingKit.load());
    for (int i = 0; i < NumSections; ++i) (*synths)[(size_t) i].behavior = (int) settings.section[(size_t) i].behavior;
    drumKit.behavior = (int) settings.section[DrumsSection].behavior;

    const auto mix = buildMixer();
    if ((int) synthTmpL.size() < n) { synthTmpL.resize ((size_t) n); synthTmpR.resize ((size_t) n); }
    auto sourceOf = [] (const MidiEvent& e) { return e.source >= 0 ? (int) e.source : (int) ArpSection; };
    auto belongs = [&] (const MidiEvent& e, int sec)
    {
        const bool note = e.isNoteOn() || e.isNoteOff();
        return note ? sourceOf (e) == sec : (e.source < 0 || e.source == sec);
    };
    for (int sec = 0; sec < NumSections; ++sec)
    {
        float gl, gr;
        sectionGains (mix, sec, gl, gr);
        const auto fxs = readFx (sec);
        synthScratch.clear();
        for (auto& e : outEvents)
            if (belongs (e, sec)) synthScratch.push_back (e);
        const int prog = soundFontProgram (sec);
        SoundFontPlayer* pl = (sectionWantsSoundFont (sec) && prog >= 0 && sfActive != nullptr)
                                  ? sfActive->players[(size_t) sec].get() : nullptr;
        if ((pl != nullptr) != lastSf[(size_t) sec])
        {
            if (lastSf[(size_t) sec]) { if (sfActive != nullptr && sfActive->players[(size_t) sec] != nullptr) sfActive->players[(size_t) sec]->allNotesOff(); }
            else { (*synths)[(size_t) sec].allNotesOff(); if (sec == DrumsSection) drumKit.allNotesOff(); }
            lastSf[(size_t) sec] = pl != nullptr;
        }
        if (pl != nullptr)
        {
            pl->setProgram (prog, sec == DrumsSection);
            pl->render (synthScratch, synthTmpL.data(), synthTmpR.data(), n);
        }
        else if (sec == DrumsSection) drumKit.render (synthScratch, synthTmpL.data(), synthTmpR.data(), n);
        else (*synths)[(size_t) sec].render (synthScratch, synthTmpL.data(), synthTmpR.data(), n);
        trackFx[(size_t) sec].process (fxs, synthTmpL.data(), synthTmpR.data(), n, lastBpm.load());
        float pk = 0;
        for (int i = 0; i < n; ++i)
        {
            float x = synthTmpL[(size_t) i] * gl, y = synthTmpR[(size_t) i] * gr;
            ml[i] += x; mr[i] += y;
            pk = std::max (pk, std::max (std::abs (x), std::abs (y)));
        }
        auto& m = meters.section[(size_t) sec];
        m.store (std::max (pk, m.load() * 0.85f));
    }
    master.process (mix, ml, mr, n, &meters);
}
