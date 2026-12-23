// The functions the web page calls (WebAssembly exports). Every call returns plain numbers or a JSON
// string. The page runs one instance in its AudioWorklet (playback) and, for exports, a second one in
// a Worker that loads the same saved state.
#include "PluginProcessor.h"
#include "FactoryPresets.h"
#include "Engine/Presets.h"
#include <random>
#include <sstream>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#define API extern "C" EMSCRIPTEN_KEEPALIVE
#else
#define API extern "C"
#endif

using namespace cp;

namespace
{
ChordpeggioProcessor* P = nullptr;
std::vector<MidiEvent> inQ;
std::vector<float> bufL, bufR;
std::string ret;
std::vector<uint8_t> bytes;
std::mt19937 rng (1234);

// ---- tiny JSON writer -----------------------------------------------------------------------
std::string q (const std::string& s)
{
    std::string r = "\"";
    for (unsigned char c : s)
    {
        if (c == '"') r += "\\\"";
        else if (c == '\\') r += "\\\\";
        else if (c == '\n') r += "\\n";
        else if (c == '\t') r += "\\t";
        else if (c < 0x20) { char b[8]; std::snprintf (b, sizeof (b), "\\u%04x", c); r += b; }
        else r += (char) c;
    }
    return r + "\"";
}
std::string q (const juce::String& s) { return q (s.toStdString()); }
std::string num (double v)
{
    if (! std::isfinite (v)) return "0";
    char b[32];
    std::snprintf (b, sizeof (b), "%.6g", v);
    return b;
}
template <typename T, typename Fn> std::string arr (const std::vector<T>& v, Fn&& fn)
{
    std::string r = "[";
    for (size_t i = 0; i < v.size(); ++i) { if (i) r += ","; r += fn (v[i]); }
    return r + "]";
}
std::string strs (const juce::StringArray& a)
{
    std::string r = "[";
    for (int i = 0; i < a.size(); ++i) { if (i) r += ","; r += q (a[i]); }
    return r + "]";
}
const char* out (std::string s) { ret = std::move (s); return ret.c_str(); }

void setParam (const juce::String& id, float plain)
{
    if (auto* prm = P->apvts.getParameter (id)) prm->setValueNotifyingHost (prm->convertTo0to1 (plain));
}

bool isLine (int s) { return s == MelodySection || s == BassSection || s == CounterSection; }
bool isStep (int s) { return s == ArpSection || s == DrumsSection; }
const std::vector<LinePreset>& linePresetsOf (int s)
{
    return s == MelodySection ? melodyPresets() : s == BassSection ? bassPresets() : counterPresets();
}
const std::vector<ArpPreset>& stepPresetsOf (int s) { return s == DrumsSection ? drumPresets() : arpPresets(); }
int lineOffset (int s) { return s == MelodySection ? kMelodyRowOffset : s == BassSection ? kBassRowOffset : kCounterRowOffset; }
int lineRows (int s) { return s == MelodySection ? kMelodyRows : s == BassSection ? kBassRows : kCounterRows; }
int rowsOf (int s)
{
    if (isLine (s)) return lineRows (s);
    if (s == DrumsSection) return kDrumRows;
    if (s == ChordSection) return kChordRows;
    if (s == RecordSection) return 128;
    return kArpRows;
}

} // namespace

// ---- life cycle and audio -------------------------------------------------------------------
API void cp_create (double sampleRate, int maxBlock)
{
    if (P == nullptr) P = new ChordpeggioProcessor();
    P->prepare (sampleRate, maxBlock);
    bufL.assign ((size_t) std::max (maxBlock, 128), 0.0f);
    bufR.assign ((size_t) std::max (maxBlock, 128), 0.0f);
    inQ.reserve (256);
}

API float* cp_left() { return bufL.data(); }
API float* cp_right() { return bufR.data(); }

API void cp_process (int n)
{
    if ((int) bufL.size() < n) { bufL.resize ((size_t) n); bufR.resize ((size_t) n); }
    P->processBlock (inQ, bufL.data(), bufR.data(), n);
    inQ.clear();
}

/** A MIDI message from the page's keyboard, the computer keys or a MIDI input. */
API void cp_midi (int status, int d1, int d2)
{
    MidiEvent e;
    e.status = (uint8_t) status; e.data1 = (uint8_t) d1; e.data2 = (uint8_t) d2;
    inQ.push_back (e);
}

API void cp_panic()
{
    P->engine.requestPanic();
}

API void* cp_alloc (int size) { return std::malloc ((size_t) size); }
API void cp_free (void* p) { std::free (p); }
API uint8_t* cp_bytes() { return bytes.data(); }
API int cp_bytes_len() { return (int) bytes.size(); }

API const char* cp_load_soundfont (const uint8_t* data, int size, const char* name)
{
    std::string err;
    const bool ok = P->loadSoundFontMemory (data, (size_t) size, name, err);
    auto bank = P->getSoundFontBank();
    std::string r = "{\"ok\":" + std::string (ok ? "true" : "false") + ",\"error\":" + q (err);
    if (ok && bank != nullptr)
    {
        r += ",\"name\":" + q (bank->name) + ",\"presets\":"
           + arr (bank->presets, [] (const SoundFontBank::Preset& p) { return "[" + num (p.bank) + "," + num (p.program) + "," + q (p.name) + "]"; });
    }
    return out (r + "}");
}

// ---- static lists ---------------------------------------------------------------------------
API const char* cp_info()
{
    std::string r = "{\"params\":[";
    bool first = true;
    for (auto& prm : P->apvts.params)
    {
        if (! first) r += ",";
        first = false;
        static const char* kinds[] = { "float", "int", "bool", "choice" };
        r += "{\"id\":" + q (prm->id) + ",\"name\":" + q (prm->name) + ",\"kind\":\"" + kinds[(int) prm->kind] + "\""
           + ",\"min\":" + num (prm->range.start) + ",\"max\":" + num (prm->range.end) + ",\"step\":" + num (prm->range.interval)
           + ",\"skew\":" + num (prm->range.skew) + ",\"def\":" + num (prm->defaultPlain);
        if (prm->kind == juce::RangedAudioParameter::Kind::Choice) r += ",\"choices\":" + strs (prm->choices);
        r += "}";
    }
    r += "],\"presets\":" + arr (getFactoryPresets(), [] (const FactoryPreset& f) { return q (f.name); });
    r += ",\"sounds\":" + arr (synthPresets(), [] (const SynthPreset& s) { return "[" + q (std::string (s.category)) + "," + q (std::string (s.name)) + "]"; });
    r += ",\"kits\":" + arr (drumKits(), [] (const DrumKitDef& k) { return q (std::string (k.name)); });
    auto steps = [] (const ArpPreset& a) { return "[" + q (std::string (a.category)) + "," + q (std::string (a.name)) + "]"; };
    auto lines = [] (const LinePreset& a) { return "[" + q (std::string (a.category)) + "," + q (std::string (a.name)) + "]"; };
    r += ",\"arp\":" + arr (arpPresets(), steps) + ",\"drums\":" + arr (drumPresets(), steps);
    r += ",\"melody\":" + arr (melodyPresets(), lines) + ",\"bass\":" + arr (bassPresets(), lines) + ",\"counter\":" + arr (counterPresets(), lines);
    r += ",\"progressions\":" + arr (chordProgressions(), [] (const ChordProgression& c)
         { return "[" + q (std::string (c.category)) + "," + q (std::string (c.name)) + "," + num (c.scale) + "," + num (c.rhythm) + "]"; });
    r += ",\"rhythms\":" + arr (chordRhythms(), [] (const ChordRhythm& c) { return q (std::string (c.name)); });
    r += ",\"styles\":" + strs (diceStyleNames()) + ",\"arrangements\":" + strs (arrangementNames());
    r += ",\"scales\":" + arr (scaleNames(), [] (const std::string& s) { return q (s); });
    r += ",\"fxPresets\":" + arr (fxPresets(), [] (const FxPreset& f) { return q (std::string (f.name)); });
    r += ",\"gm\":[";
    for (int i = 0; i < 128; ++i) { if (i) r += ","; r += q (std::string (gmProgramName (i))); }
    r += "],\"gmKits\":" + arr (gmDrumKits(), [] (int k) { return "[" + num (k) + "," + q (std::string (gmDrumKitName (k))) + "]"; });
    return out (r + "}");
}

// ---- state ----------------------------------------------------------------------------------
/** Every parameter's value and each track's sound, for the page to show. */
API const char* cp_state()
{
    std::string r = "{\"values\":[";
    bool first = true;
    for (auto& prm : P->apvts.params) { if (! first) r += ","; first = false; r += num (prm->getPlain()); }
    r += "],\"texts\":[";
    first = true;
    for (auto& prm : P->apvts.params) { if (! first) r += ","; first = false; r += q (prm->getText (prm->getPlain())); }
    r += "],\"sections\":[";
    for (int s = 0; s < NumSections; ++s)
    {
        if (s) r += ",";
        std::string owned = "[";
        for (int k = 1; k < kMaxPatterns; ++k) { if (k > 1) owned += ","; owned += P->isPatternOwned (s, k) ? "1" : "0"; }
        owned += "]";
        r += "{\"label\":" + q (P->sectionSoundLabel (s)) + ",\"sound\":" + q (P->getSectionSynthName (s))
           + ",\"wantsSf\":" + (P->sectionWantsSoundFont (s) ? std::string ("true") : std::string ("false"))
           + ",\"usesSf\":" + (P->sectionUsesSoundFont (s) ? std::string ("true") : std::string ("false"))
           + ",\"sfProgram\":" + num (P->soundFontProgram (s)) + ",\"autoProgram\":" + num (P->autoSoundFontProgram (s))
           + ",\"order\":" + q (P->getOrderText (s)) + ",\"owned\":" + owned + "}";
    }
    r += "],\"style\":" + q (P->styleName) + ",\"bpm\":" + num (P->getCurrentBpm());
    r += ",\"songLength\":" + num (P->buildSettings().songLength()) + "}";
    return out (r);
}

/** What is playing right now (the page polls it for the play heads and meters). */
API const char* cp_status()
{
    std::string r = "{\"steps\":[";
    for (int s = 0; s < NumSections; ++s) { if (s) r += ","; r += num (P->engine.getPlayStep (s)); }
    r += "],\"parts\":[";
    for (int s = 0; s < NumSections; ++s) { if (s) r += ","; r += num (P->engine.getPlayStep (s) >= 0 ? P->engine.getPlayingPart (s) : -1); }
    r += "],\"variants\":[";
    for (int s = 0; s < NumSections; ++s) { if (s) r += ","; r += num (P->engine.getPlayingVariant (s)); }
    r += "],\"meters\":[";
    for (int s = 0; s < NumSections; ++s) { if (s) r += ","; r += num (P->meters.section[(size_t) s].load()); }
    r += "],\"chord\":" + arr (P->engine.getLabelPool(), [] (int n) { return num (n); });
    r += ",\"tonic\":" + num (P->engine.getLabelTonic()) + "}";
    return out (r);
}

API int cp_set (const char* id, float plain)
{
    auto* prm = P->apvts.getParameter (id);
    if (prm == nullptr) return 0;
    prm->setPlain (plain);
    return 1;
}

API float cp_get (const char* id)
{
    auto* prm = P->apvts.getParameter (id);
    return prm != nullptr ? prm->getPlain() : 0.0f;
}

/** The whole song as text: parameters, patterns, sounds (for saving, sharing and the export Worker). */
API const char* cp_save()
{
    std::ostringstream o;
    o << "CHORDPEGGIO-WEB 1\n";
    for (auto& prm : P->apvts.params)
        if (prm->id != "play") o << "param\t" << prm->id.s << "\t" << num (prm->getPlain()) << "\n";
    for (int s = 0; s < NumSections; ++s)
    {
        o << "pat\t" << s << "\t" << P->getPattern (s).toString() << "\n";
        for (int k = 1; k < kMaxPatterns; ++k)
            if (P->isPatternOwned (s, k)) o << "upat\t" << s << "\t" << k << "\t" << P->getPatternN (s, k).toString() << "\n";
        auto ot = P->getOrderText (s);
        if (ot.isNotEmpty()) o << "order\t" << s << "\t" << ot.s << "\n";
        o << "sound\t" << s << "\t" << P->getSectionSynthName (s).s << "\t" << P->getSynthParams (s).toString() << "\n";
    }
    o << "style\t" << P->styleName.s << "\n";
    return out (o.str());
}

API int cp_load (const char* text)
{
    std::istringstream in (text);
    std::string line;
    if (! std::getline (in, line) || line.rfind ("CHORDPEGGIO-WEB", 0) != 0) return 0;
    P->clearPatternExtras();
    while (std::getline (in, line))
    {
        std::vector<std::string> f;
        size_t a = 0;
        for (;;)
        {
            auto b = line.find ('\t', a);
            f.push_back (line.substr (a, b == std::string::npos ? std::string::npos : b - a));
            if (b == std::string::npos) break;
            a = b + 1;
        }
        if (f.empty()) continue;
        if (f[0] == "param" && f.size() >= 3) { if (auto* prm = P->apvts.getParameter (f[1])) prm->setPlain ((float) std::atof (f[2].c_str())); }
        else if (f[0] == "pat" && f.size() >= 3) P->setPattern (std::atoi (f[1].c_str()), Pattern::fromString (f[2]));
        else if (f[0] == "upat" && f.size() >= 4) P->setPatternN (std::atoi (f[1].c_str()), std::atoi (f[2].c_str()), Pattern::fromString (f[3]));
        else if (f[0] == "order" && f.size() >= 3) P->setOrderText (std::atoi (f[1].c_str()), f[2]);
        else if (f[0] == "sound" && f.size() >= 4) P->setSectionSynth (std::atoi (f[1].c_str()), SynthParams::fromString (f[3]), f[2]);
        else if (f[0] == "style" && f.size() >= 2) P->styleName = f[1];
    }
    P->engine.requestPanic();
    return 1;
}

// ---- presets, dice, sounds ------------------------------------------------------------------
API const char* cp_apply_preset (int index)
{
    auto& all = getFactoryPresets();
    if (index < 0 || index >= (int) all.size()) return out ("");
    auto& fp = all[(size_t) index];
    fp.apply (*P);   // keeps PLAY / LATCH as they are
    P->styleName = fp.name.contains ("-") ? fp.name.upToFirstOccurrenceOf (" - ", false, false).trim() : fp.name;
    return out (("Preset: " + fp.name).toStdString());
}

API const char* cp_roll_all (int seed)
{
    rng.seed ((unsigned) seed);
    return out (randomizeAll (*P, rng).toStdString());
}

API const char* cp_roll_section (int section, int seed)
{
    rng.seed ((unsigned) seed);
    return out (("Rolled " + randomizeSection (*P, section, rng)).toStdString());
}

API const char* cp_arrangement (int index)
{
    auto names = arrangementNames();
    if (index < 0 || index >= names.size()) return out ("");
    applyArrangement (*P, index);
    return out (("Arrangement: " + names[index]).toStdString());
}

/** A built-in sound (or drum kit) for one track; the SoundFont follows it like in the plug-in's menu. */
API const char* cp_sound (int section, const char* name)
{
    const bool ok = P->setSectionSynthByName (section, name);
    if (! ok) return out ("No sound called " + std::string (name));
    P->applyAutoSoundSource (section);
    return out ((sectionName (section) + (section == DrumsSection ? juce::String (" kit: ") : juce::String (" sound: "))
                 + P->getSectionSynthName (section)).toStdString());
}

/** Built-in synth (soundFont 0) or the SoundFont (1) with a GM program (-1 = Auto). */
API void cp_source (int section, int soundFont, int program)
{
    P->setSectionSource (section, soundFont != 0, program);
}

API const char* cp_fx_preset (int section, const char* name)
{
    if (auto* f = findFxPreset (name)) { P->setFx (section, *f); return out ("FX: " + std::string (name)); }
    return out ("");
}

/** A track's pattern preset (the plug-in's preset menu on each track, whole pattern). */
API const char* cp_section_preset (int section, int index, int rhythm)
{
    P->viewPattern[(size_t) section] = 0;
    auto s = P->buildSettings();
    if (isStep (section) || isLine (section))
    {
        Pattern full;
        Rate presetRate;
        std::string name;
        int presetBars = s.section[(size_t) section].bars;
        if (isStep (section))
        {
            auto& list = stepPresetsOf (section);
            if (index < 0 || index >= (int) list.size()) return out ("");
            auto pr = list[(size_t) index];
            presetRate = pr.rate;
            if (section != ArpSection) presetBars = juce::jlimit (1, kMaxBars, juce::jmax (presetBars, cp::presetBars (pr, s.timeSig)));
            full = makeArpPattern (pr, s.timeSig, section == ArpSection ? s.section[ArpSection].bars : presetBars);
            name = pr.name;
        }
        else
        {
            auto& list = linePresetsOf (section);
            if (index < 0 || index >= (int) list.size()) return out ("");
            auto lp = list[(size_t) index];
            presetRate = lp.rate;
            presetBars = juce::jlimit (1, kMaxBars, linePresetBars (lp, s.timeSig));
            full = makeLinePattern (lp, s.timeSig, presetBars, lineOffset (section), lineRows (section));
            name = lp.name;
        }
        setParam (PID::sec (section, "rate"), (float) (int) presetRate);
        if (isLine (section) || section == DrumsSection) setParam (PID::sec (section, "bars"), (float) presetBars);
        P->setPattern (section, full);
        return out ((sectionName (section) + " preset: " + name).toStdString());
    }
    if (section == ChordSection)
    {
        if (index < 0 || index >= (int) chordProgressions().size()) return out ("");
        auto& pr = chordProgressions()[(size_t) index];
        if (rhythm < 0) rhythm = pr.rhythm;
        rhythm = juce::jlimit (0, (int) chordRhythms().size() - 1, rhythm);
        int progBars = 4;
        auto full = makeChordPattern (pr, chordRhythms()[(size_t) rhythm], s.timeSig, s.section[ChordSection].rate, progBars);
        setParam (PID::sec (ChordSection, "bars"), (float) progBars);
        setParam ("scale", (float) pr.scale);
        P->setPattern (ChordSection, full);
        return out (std::string ("Progression: ") + pr.name + " - " + scaleNames()[(size_t) pr.scale] + ", " + chordRhythms()[(size_t) rhythm].name);
    }
    return out ("");
}

API const char* cp_generate (int section, int seed)
{
    rng.seed ((unsigned) seed);
    P->viewPattern[(size_t) section] = 0;
    auto s = P->buildSettings();
    auto& ss = s.section[(size_t) section];
    Pattern p;
    switch (section)
    {
        case ArpSection:     p = generateArp (rng, s.timeSig, ss.rate, ss.bars); break;
        case ChordSection:   p = generateChords (rng, s.timeSig, ss.rate, ss.bars); break;
        case MelodySection:  p = generateMelody (rng, s.timeSig, ss.rate, ss.bars); break;
        case BassSection:    p = generateBass (rng, s.timeSig, ss.rate, ss.bars); break;
        case CounterSection: p = generateCounter (rng, s.timeSig, ss.rate, ss.bars); break;
        case DrumsSection:   p = generateDrums (rng, s.timeSig, ss.rate, ss.bars); break;
        default: return out ("");
    }
    P->setPatternN (section, 0, p);
    static const char* what[] = { "arpeggio", "progression", "", "melody", "bass line", "counter melody", "drum groove" };
    return out (std::string ("Generated a new ") + what[section]);
}

API const char* cp_vary (int section, int k, int seed)
{
    rng.seed ((unsigned) seed);
    auto st = P->buildSettings();
    auto cur = P->getPatternN (section, k);
    if (cur.empty()) return out ("Nothing to vary - load a preset or draw some notes first");
    const int perBar = stepsPerBar (st.timeSig, st.section[(size_t) section].rate);
    const int bars = juce::jlimit (1, kMaxBars, st.section[(size_t) section].bars);
    Pattern o = section == ChordSection ? varyChords (cur, rng, perBar, bars, -1, 13, st.scale)
                                        : varyArp (cur, rng, perBar, bars, -1, rowsOf (section) - 1);
    P->setPatternN (section, k, o);
    return out ("Variation");
}

API const char* cp_invert (int section, int k, int seed)
{
    rng.seed ((unsigned) seed);
    auto s = P->buildSettings();
    auto cur = P->getPatternN (section, k);
    if (cur.empty()) return out ("Nothing to invert - load a preset or draw some notes first");
    const int perBar = stepsPerBar (s.timeSig, s.section[(size_t) section].rate);
    const int bars = juce::jlimit (1, kMaxBars, s.section[(size_t) section].bars);
    Pattern o;
    if (section == ChordSection)
    {
        int tonic = P->engine.getLabelTonic(), offs = P->engine.getLabelDegreeOffset();
        if (P->engine.getLabelPool().empty()) Engine::chordTonic (Engine::defaultTriad (s)[0], s, tonic, offs);
        o = invertChords (cur, rng, tonic, offs, s.scale, s.chordType, s.voicing, s.inversion, perBar, bars, -1);
    }
    else o = invertArp (cur, rng, perBar, bars, -1, rowsOf (section) - 1);
    P->setPatternN (section, k, o);
    return out (section == ChordSection ? "Chords re-voiced with random inversions" : "Inverted");
}

/** Pattern k (0..5) of a track, for the page's grid. */
API const char* cp_pattern (int section, int k)
{
    auto s = P->buildSettings();
    auto pat = P->getPatternN (section, k);
    const int perBar = stepsPerBar (s.timeSig, s.section[(size_t) section].rate);
    std::string r = "{\"perBar\":" + num (perBar) + ",\"bars\":" + num (s.section[(size_t) section].bars)
                  + ",\"rows\":" + num (rowsOf (section)) + ",\"rowOffset\":" + num (isLine (section) ? lineOffset (section) : 0)
                  + ",\"owned\":" + (P->isPatternOwned (section, k) ? "true" : "false") + ",\"notes\":"
                  + arr (pat.notes, [] (const SeqNote& n) { return "[" + num (n.start) + "," + num (n.length) + "," + num (n.row) + "," + num (n.velocity) + "]"; });
    return out (r + "}");
}

/** Click on the grid: removes the note there, or adds one step long. */
API void cp_toggle_note (int section, int k, double step, int row, double length)
{
    P->editPatternN (section, k, [&] (Pattern& p)
    {
        if (p.findNoteAt (step, row) >= 0) p.removeAt (step, row);
        else { SeqNote n; n.start = step; n.length = std::max (0.25, length); n.row = row; n.velocity = 0.8f; p.addOrReplace (n); }
    });
}

API void cp_clear_pattern (int section, int k)
{
    P->setPatternN (section, k, Pattern {});
}

API void cp_reset_pattern (int section, int k) { P->resetPatternN (section, k); }
API void cp_order (int section, const char* text) { P->setOrderText (section, text); }
API void cp_bars (int delta) { P->changeAllBars (delta); }
API const char* cp_style_name (const char* name) { P->styleName = name; return out (name); }

// ---- exports --------------------------------------------------------------------------------
/** The song as a multi-track MIDI file (bytes in cp_bytes). */
API int cp_export_midi()
{
    auto all = P->renderAllSections();
    auto s = P->buildSettings();
    std::vector<MidiTrack> tracks;
    for (int sec : { (int) MelodySection, (int) ArpSection, (int) ChordSection, (int) BassSection, (int) CounterSection,
                     (int) DrumsSection, (int) RecordSection })
    {
        if (all[(size_t) sec].empty()) continue;
        juce::String name = sectionName (sec);
        name << " (" << P->getSectionSynthName (sec) << ")";
        tracks.push_back ({ name.toStdString(), all[(size_t) sec] });
    }
    bytes.clear();
    if (tracks.empty()) return 0;
    bytes = writeMidiTracks (tracks, P->getCurrentBpm(), s.timeSig, P->styleName.toStdString());
    return (int) bytes.size();
}

/** The song (or one track) as a 44.1 kHz WAV through the same sounds, FX and master bus (the
    plug-in's AudioJob::run, built-in sounds only). Bytes in cp_bytes. */
API int cp_export_wav (int onlySection)
{
    auto notes = P->renderAllSections();
    const double quarters = P->songQuarters();
    const double bpm = P->getCurrentBpm();
    bool any = false;
    for (int i = 0; i < NumSections; ++i)
        if ((onlySection < 0 || onlySection == i) && ! notes[(size_t) i].empty()) any = true;
    bytes.clear();
    if (! any) return 0;
    auto st = P->buildSettings();
    auto mix = P->buildMixer();
    if (onlySection >= 0) mix.volumeDb[(size_t) onlySection] = std::max (mix.volumeDb[(size_t) onlySection], -40.0f);
    const double sr = 44100.0;
    const double samplesPerQ = sr * 60.0 / bpm;
    const int total = (int) (quarters * samplesPerQ + sr * 3.5);
    const int block = 512;
    struct Ev { int pos; MidiEvent e; };
    std::array<std::vector<Ev>, NumSections> evs;
    for (int sec = 0; sec < NumSections; ++sec)
    {
        if (onlySection >= 0 && sec != onlySection) continue;
        for (auto& nt : notes[(size_t) sec])
        {
            int on = (int) (nt.startQ * samplesPerQ);
            int off = (int) ((nt.startQ + nt.lengthQ) * samplesPerQ);
            auto eOn = MidiEvent::noteOn (nt.channel, nt.note, nt.velocity, 0);
            auto eOff = MidiEvent::noteOff (nt.channel, nt.note, 0);
            eOn.source = eOff.source = (int8_t) sec;
            evs[(size_t) sec].push_back ({ on, eOn });
            evs[(size_t) sec].push_back ({ std::max (on + 1, off), eOff });
        }
        std::stable_sort (evs[(size_t) sec].begin(), evs[(size_t) sec].end(), [] (const Ev& a, const Ev& b)
        { return a.pos < b.pos || (a.pos == b.pos && ! a.e.isNoteOn() && b.e.isNoteOn()); });
    }
    auto offline = std::make_unique<std::array<HybridSynth, NumSections>>();
    for (int i = 0; i < NumSections; ++i)
    {
        (*offline)[(size_t) i].prepare (sr, block);
        (*offline)[(size_t) i].params = P->getSynthParams (i);
        (*offline)[(size_t) i].behavior = (int) st.section[(size_t) i].behavior;
    }
    auto kit = std::make_unique<DrumKitSynth>();
    kit->prepare (sr, block);
    kit->setKit (std::max (0, findDrumKit (P->getDrumKitName().toStdString())));
    kit->behavior = (int) st.section[DrumsSection].behavior;
    MasterBus bus;
    bus.prepare (sr);
    TrackRack rack;
    rack.prepare (P->buildTrackSetup(), sr, block);
    rack.bpm = bpm;
    std::vector<float> L ((size_t) total, 0.0f), R ((size_t) total, 0.0f), tl ((size_t) block), tr ((size_t) block);
    std::array<size_t, NumSections> ei {};
    std::vector<MidiEvent> blockEvents;
    for (int pos = 0; pos < total; pos += block)
    {
        const int n = std::min (block, total - pos);
        float* l = L.data() + pos;
        float* r = R.data() + pos;
        for (int sec = 0; sec < NumSections; ++sec)
        {
            if (onlySection >= 0 && sec != onlySection) continue;
            blockEvents.clear();
            auto& list = evs[(size_t) sec];
            while (ei[(size_t) sec] < list.size() && list[ei[(size_t) sec]].pos < pos + n)
            {
                auto e = list[ei[(size_t) sec]].e;
                e.sampleOffset = std::max (0, list[ei[(size_t) sec]].pos - pos);
                blockEvents.push_back (e);
                ++ei[(size_t) sec];
            }
            float gl, gr;
            sectionGains (mix, sec, gl, gr);
            if (rack.sf[(size_t) sec] != nullptr) rack.sf[(size_t) sec]->render (blockEvents, tl.data(), tr.data(), n);
            else if (sec == DrumsSection) kit->render (blockEvents, tl.data(), tr.data(), n);
            else (*offline)[(size_t) sec].render (blockEvents, tl.data(), tr.data(), n);
            rack.fx[(size_t) sec].process (rack.fxSettings[(size_t) sec], tl.data(), tr.data(), n, bpm);
            for (int i = 0; i < n; ++i) { l[i] += tl[(size_t) i] * gl; r[i] += tr[(size_t) i] * gr; }
        }
        bus.process (mix, l, r, n);
    }
    float mag = 0;
    for (int i = 0; i < total; ++i) mag = std::max (mag, std::max (std::abs (L[(size_t) i]), std::abs (R[(size_t) i])));
    if (mag > 0.99f) for (int i = 0; i < total; ++i) { L[(size_t) i] *= 0.99f / mag; R[(size_t) i] *= 0.99f / mag; }
    bytes = cp::writeWav (L, R, (int) sr);
    return (int) bytes.size();
}

/** "Fantasy - D Dorian - 120 BPM" (the plug-in's file names). */
API const char* cp_file_name()
{
    auto s = P->buildSettings();
    juce::String scale = scaleNames()[(size_t) juce::jlimit (0, (int) scaleNames().size() - 1, s.scale)];
    juce::String name = P->styleName.trim().isEmpty() ? juce::String ("Fantasy") : P->styleName.trim();
    name << " - " << keyNames()[(size_t) juce::jlimit (0, 11, s.key)] << " " << scale << " - " << juce::roundToInt (P->getCurrentBpm()) << " BPM";
    return out (name.toStdString());
}

#ifndef __EMSCRIPTEN__
// Native test: renders a preset and a styled roll to WAV, checks a few things.
#include <cstdio>
#include <chrono>
#if defined (__SSE__)
#include <xmmintrin.h>
#endif
int main (int argc, char** argv)
{
    cp_create (48000, 128);
    std::printf ("%d presets\n", (int) getFactoryPresets().size());
    int idx = -1;
    for (size_t i = 0; i < getFactoryPresets().size(); ++i) if (getFactoryPresets()[i].name == juce::String (argc > 1 ? argv[1] : "Monster - Troll Toll Bridge")) idx = (int) i;
    if (const char* sf = std::getenv ("SF2"))
        if (FILE* f = std::fopen (sf, "rb"))
        {
            std::vector<uint8_t> b; int c;
            while ((c = std::fgetc (f)) != EOF) b.push_back ((uint8_t) c);
            std::fclose (f);
            std::printf ("soundfont: %.80s\n", cp_load_soundfont (b.data(), (int) b.size(), "GeneralUser-GS.sf2"));
        }
    if (const char* bench = std::getenv ("BENCH"))
    {
#if defined (__SSE__)
        if (std::getenv ("FTZ")) _mm_setcsr (_mm_getcsr() | 0x8040);   // flush denormals, as the plug-in does
#endif
        for (size_t i = 0; i < getFactoryPresets().size(); ++i)
            if (getFactoryPresets()[i].name == juce::String (bench)) cp_apply_preset ((int) i);
        cp_set ("play", 1);
        for (int b = 0; b < 375 * 4; ++b) cp_process (128);
        // which track costs what: time with each track muted in turn
        for (int mute = -1; mute < NumSections; ++mute)
        {
            if (mute >= 0) cp_set (PID::sec (mute, "enabled").toRawUTF8(), 0);
            auto t0 = std::chrono::steady_clock::now();
            for (int b = 0; b < 375 * 10; ++b) cp_process (128);
            double ms = std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count();
            std::printf ("%-8s off: %.1fx realtime\n", mute < 0 ? "none" : sectionName (mute).toRawUTF8(), 10000.0 / ms);
            if (mute >= 0) cp_set (PID::sec (mute, "enabled").toRawUTF8(), 1);
        }
        return 0;
    }
    std::printf ("%s\n", cp_apply_preset (idx));
    std::printf ("state %zu bytes, save %zu bytes\n", std::strlen (cp_state()), std::strlen (cp_save()));
    std::string saved = cp_save();
    cp_set ("play", 1);
    double peak = 0, sum = 0; long cnt = 0;
    for (int b = 0; b < 48000 * 8 / 128; ++b)
    {
        cp_process (128);
        for (int i = 0; i < 128; ++i) { peak = std::max (peak, (double) std::abs (bufL[(size_t) i])); sum += bufL[(size_t) i] * bufL[(size_t) i]; ++cnt; }
    }
    std::printf ("live 8 s: peak %.3f rms %.4f\n", peak, std::sqrt (sum / cnt));
    std::printf ("status %s\n", cp_status());
    std::printf ("midi %d bytes\n", cp_export_midi());
    int w = cp_export_wav (-1);
    std::printf ("wav %d bytes (%.1f s)\n", w, (w - 44) / 4.0 / 44100.0);
    if (FILE* f = std::fopen ("web_native.wav", "wb")) { std::fwrite (bytes.data(), 1, bytes.size(), f); std::fclose (f); }
    cp_set ("diceStyle", 1);
    std::printf ("%s\n", cp_roll_all (4242));
    std::printf ("load saved: %d -> %s\n", cp_load (saved.c_str()), cp_state() != nullptr ? "ok" : "");
    std::printf ("same after reload: %s\n", saved == cp_save() ? "yes" : "NO");
    return 0;
}
#endif
