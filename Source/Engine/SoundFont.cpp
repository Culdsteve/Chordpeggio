#include "SoundFont.h"
#include "HybridSynth.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <vector>
#include <map>
#include <mutex>

#if defined (_MSC_VER)
 #pragma warning (push)
 #pragma warning (disable: 4244 4245 4267 4456 4457 4701 4706 4996)
#elif defined (__GNUC__)
 #pragma GCC diagnostic push
 #pragma GCC diagnostic ignored "-Wconversion"
 #pragma GCC diagnostic ignored "-Wsign-conversion"
 #pragma GCC diagnostic ignored "-Wshadow"
 #pragma GCC diagnostic ignored "-Wunused-parameter"
 #pragma GCC diagnostic ignored "-Wimplicit-fallthrough"
 #pragma GCC diagnostic ignored "-Wmissing-field-initializers"
 #pragma GCC diagnostic ignored "-Wcast-align"
 #pragma GCC diagnostic ignored "-Wfloat-equal"
 #pragma GCC diagnostic ignored "-Wold-style-cast"
 #pragma GCC diagnostic ignored "-Wzero-as-null-pointer-constant"
 #pragma GCC diagnostic ignored "-Wdouble-promotion"
 #pragma GCC diagnostic ignored "-Wcast-qual"
 #pragma GCC diagnostic ignored "-Wunused-function"
#endif
#define TSF_IMPLEMENTATION
#include "../ThirdParty/tsf.h"
#if defined (_MSC_VER)
 #pragma warning (pop)
#elif defined (__GNUC__)
 #pragma GCC diagnostic pop
#endif

namespace cp
{
// tsf_copy / tsf_close share a plain (non-atomic) reference count
static std::mutex& refMutex() { static std::mutex m; return m; }

SoundFontBank::~SoundFontBank()
{
    std::lock_guard<std::mutex> lock (refMutex());
    if (font != nullptr) tsf_close (font);
}

std::shared_ptr<SoundFontBank> SoundFontBank::load (const std::string& path, std::string& error)
{
    // read through std::filesystem so UTF-8 paths with accents work on Windows too
    // (tsf_load_filename uses a narrow fopen)
    std::vector<char> bytes;
    {
        std::ifstream in (std::filesystem::u8path (path), std::ios::binary | std::ios::ate);
        if (! in) { error = "Couldn't open the SoundFont " + path; return nullptr; }
        const auto size = (std::streamoff) in.tellg();
        if (size < 12 || size > (std::streamoff) 0x7fffffff) { error = "Not a SoundFont: " + path; return nullptr; }
        bytes.resize ((size_t) size);
        in.seekg (0);
        if (! in.read (bytes.data(), (std::streamsize) size)) { error = "Couldn't read the SoundFont " + path; return nullptr; }
    }
    return loadFromMemory (bytes.data(), bytes.size(), path, error);
}

std::shared_ptr<SoundFontBank> SoundFontBank::loadFromMemory (const void* data, size_t size, const std::string& path, std::string& error)
{
    if (size < 12 || size > (size_t) 0x7fffffff) { error = "Not a SoundFont: " + path; return nullptr; }
    tsf* f = tsf_load_memory (data, (int) size);
    if (f == nullptr) { error = "Couldn't read the SoundFont " + path; return nullptr; }
    auto b = std::shared_ptr<SoundFontBank> (new SoundFontBank());
    b->font = f;
    b->path = path;
    auto slash = path.find_last_of ("/\\");
    b->name = slash == std::string::npos ? path : path.substr (slash + 1);
    for (int i = 0; i < tsf_get_presetcount (f); ++i)
    {
        Preset p;
        p.bank = f->presets[i].bank;
        p.program = f->presets[i].preset;
        p.name = tsf_get_presetname (f, i);
        b->presets.push_back (p);
    }
    std::sort (b->presets.begin(), b->presets.end(), [] (const Preset& a, const Preset& c)
               { return a.bank != c.bank ? a.bank < c.bank : a.program < c.program; });
    if (b->presets.empty()) { error = "The SoundFont has no instruments: " + path; return nullptr; }
    return b;
}

bool SoundFontBank::has (int bank, int program) const
{
    for (auto& p : presets) if (p.bank == bank && p.program == program) return true;
    return false;
}

std::string SoundFontBank::presetName (int bank, int program) const
{
    for (auto& p : presets) if (p.bank == bank && p.program == program) return p.name;
    return bank == 128 ? gmDrumKitName (program) : gmProgramName (program);
}

tsf* SoundFontBank::makeCopy() const
{
    std::lock_guard<std::mutex> lock (refMutex());
    return font != nullptr ? tsf_copy (font) : nullptr;
}

void SoundFontBank::closeCopy (tsf* f)
{
    if (f == nullptr) return;
    std::lock_guard<std::mutex> lock (refMutex());
    tsf_close (f);
}

// ---------------------------------------------------------------------------
const char* gmProgramName (int program)
{
    static const char* names[128] = {
        "Acoustic Grand Piano", "Bright Piano", "Electric Grand", "Honky-tonk Piano", "Electric Piano 1", "Electric Piano 2",
        "Harpsichord", "Clavinet", "Celesta", "Glockenspiel", "Music Box", "Vibraphone", "Marimba", "Xylophone",
        "Tubular Bells", "Dulcimer", "Drawbar Organ", "Percussive Organ", "Rock Organ", "Church Organ", "Reed Organ",
        "Accordion", "Harmonica", "Bandoneon", "Nylon Guitar", "Steel Guitar", "Jazz Guitar", "Clean Guitar",
        "Muted Guitar", "Overdrive Guitar", "Distortion Guitar", "Guitar Harmonics", "Acoustic Bass", "Finger Bass",
        "Pick Bass", "Fretless Bass", "Slap Bass 1", "Slap Bass 2", "Synth Bass 1", "Synth Bass 2", "Violin", "Viola",
        "Cello", "Contrabass", "Tremolo Strings", "Pizzicato Strings", "Orchestral Harp", "Timpani", "String Ensemble 1",
        "String Ensemble 2", "Synth Strings 1", "Synth Strings 2", "Choir Aahs", "Voice Oohs", "Synth Voice",
        "Orchestra Hit", "Trumpet", "Trombone", "Tuba", "Muted Trumpet", "French Horn", "Brass Section", "Synth Brass 1",
        "Synth Brass 2", "Soprano Sax", "Alto Sax", "Tenor Sax", "Baritone Sax", "Oboe", "English Horn", "Bassoon",
        "Clarinet", "Piccolo", "Flute", "Recorder", "Pan Flute", "Blown Bottle", "Shakuhachi", "Whistle", "Ocarina",
        "Square Lead", "Saw Lead", "Calliope Lead", "Chiff Lead", "Charang Lead", "Voice Lead", "Fifths Lead",
        "Bass + Lead", "New Age Pad", "Warm Pad", "Polysynth Pad", "Choir Pad", "Bowed Glass Pad", "Metallic Pad",
        "Halo Pad", "Sweep Pad", "Rain FX", "Soundtrack FX", "Crystal FX", "Atmosphere FX", "Brightness FX",
        "Goblins FX", "Echoes FX", "Sci-fi FX", "Sitar", "Banjo", "Shamisen", "Koto", "Kalimba", "Bagpipe", "Fiddle",
        "Shanai", "Tinkle Bell", "Agogo", "Steel Drums", "Woodblock", "Taiko Drum", "Melodic Tom", "Synth Drum",
        "Reverse Cymbal", "Guitar Fret Noise", "Breath Noise", "Seashore", "Bird Tweet", "Telephone", "Helicopter",
        "Applause", "Gunshot" };
    return names[std::clamp (program, 0, 127)];
}

const std::vector<int>& gmDrumKits()
{
    static const std::vector<int> k = { 48, 0, 8, 16, 32, 40, 24, 25, 56 };
    return k;
}

const char* gmDrumKitName (int kit)
{
    switch (kit)
    {
        case 0: return "Standard Kit";   case 8: return "Room Kit";    case 16: return "Power Kit";
        case 24: return "Electronic Kit"; case 25: return "808 Kit";   case 32: return "Jazz Kit";
        case 40: return "Brush Kit";      case 48: return "Orchestra Kit (timpani)"; case 56: return "SFX Kit";
        default: return "Drum Kit";
    }
}

const std::map<std::string, int>& gmSoundTable()
{
    // real instruments only: synth pads, fantasy instruments and the FX keep the built-in synth
    static const std::map<std::string, int> table = {
        // strings
        { "String Ensemble", 48 }, { "Violins Legato", 48 }, { "Low Strings", 48 }, { "Spiccato Strings", 48 },
        { "Tremolo Strings", 44 }, { "Pizzicato", 45 }, { "Solo Cello Expressive", 42 }, { "Hall Strings Soft", 49 },
        { "Low Strings Ominous", 49 }, { "Cello Ostinato Marcato", 42 }, { "Baroque Strings", 48 }, { "Tavern Fiddle", 110 },
        { "Cutscene Strings Swell", 49 }, { "Court Strings", 48 }, { "Heroic Strings Octaves", 48 },
        // plucked
        { "Concert Harp", 46 }, { "Lute", 24 }, { "Hammered Dulcimer", 15 }, { "Harpsichord", 6 }, { "Bard's Mandolin", 25 },
        { "Kalimba", 108 }, { "Kantele", 15 }, { "Elven Lute", 24 }, { "Bard's Lute Bright", 24 }, { "Harp Bass", 46 },
        { "Court Harpsichord Duo", 6 }, { "Baroque Harpsichord", 6 },
        // mallets & bells
        { "Celesta", 8 }, { "Glockenspiel", 9 }, { "Music Box", 10 }, { "Tubular Bells", 14 }, { "Marimba", 12 },
        { "Glass Harmonica", 92 }, { "Crystal Chimes", 112 }, { "Merchant's Music Box", 10 },
        // brass
        { "French Horns", 60 }, { "Brass Fanfare", 61 }, { "Trumpet Herald", 56 }, { "Low Brass", 57 },
        { "Horn Section Warm", 60 }, { "Royal Brass Ensemble", 61 }, { "Fanfare Trumpets Bright", 56 },
        { "Imperial Trombones", 57 }, { "Brass Swell", 61 }, { "Royal Trumpets", 56 }, { "Herald Brass Section", 61 },
        { "Epic Brass Stabs", 61 }, { "War Horns", 60 }, { "Knight's Horn", 60 }, { "Victory Brass", 61 },
        { "Solo Horn Call", 60 }, { "Tuba", 58 }, { "Tuba Section", 58 },
        // woodwinds
        { "Flute", 73 }, { "Recorder", 74 }, { "Shepherd's Pipe", 75 }, { "Oboe", 68 }, { "Clarinet", 71 },
        { "Bassoon", 70 }, { "Bassoon Reedy", 70 }, { "Elven Alto Flute", 73 }, { "Forest Piccolo", 72 },
        { "Baroque Recorder", 74 }, { "Elven Flute", 73 }, { "Tin Whistle", 78 }, { "Ocarina", 79 },
        // leads, voices
        { "Solo Violin", 40 }, { "Solo Cello", 42 }, { "Bard's Fiddle", 110 }, { "Boy Soprano", 53 },
        { "Cathedral Choir", 52 }, { "Ethereal Choir", 53 }, { "Monks' Chant", 52 }, { "Elven Voices", 53 },
        { "Monks Low Chant", 52 }, { "Sirens Choir", 53 }, { "Battle Choir", 52 }, { "Low Choir Bass", 52 },
        // keys, organ, folk
        { "Pipe Organ", 19 }, { "Chamber Organ", 20 }, { "Coronation Organ", 19 }, { "Fireside Piano", 0 },
        { "Hurdy-Gurdy", 110 }, { "Hurdy-Gurdy Drone", 110 }, { "Bagpipe Drone", 109 }, { "Tavern Accordion", 21 },
        // orchestral bass
        { "Contrabass Pizzicato", 45 }, { "Cello & Bass Section", 43 },
        // pitched percussion
        { "Timpani", 47 }, { "Timpani Roll", 47 }, { "Medieval War Drum", 47 }, { "Big Bass Drum", 47 },
        { "War Toms", 117 }, { "Woodblock", 115 },
    };
    return table;
}

int gmProgramForSound (const std::string& name)
{
    auto& table = gmSoundTable();
    auto it = table.find (name == "Taiko War Drum" ? std::string ("Medieval War Drum") : name);
    return it == table.end() ? -1 : it->second;
}

const char* fxPresetForProgram (int prog, int section)
{
    if (prog < 0) return "Dry (no FX)";
    if (section == DrumsSection) return "Drums Big Room";
    if (prog == 47) return "Timpani & Toms Thunder";
    if (prog == 45) return "Strings Pizzicato";
    if (prog == 46 || (prog >= 6 && prog <= 15) || prog == 24 || prog == 25 || prog == 108 || prog == 112) return "Soft Harp & Bells";
    if ((prog >= 40 && prog <= 44) || (prog >= 48 && prog <= 51))
        return section == BassSection ? "Bass Deep Orchestral" : "Strings Section";
    if (prog >= 32 && prog <= 39) return "Bass Tight";
    if (prog == 56 || prog == 59) return "Brass Fanfare Bright";
    if (prog >= 57 && prog <= 63) return section == BassSection || prog == 58 ? "Low Brass Power" : "Brass Section";
    if (prog >= 64 && prog <= 79) return section == BassSection ? "Low Brass Power" : "Woodwinds Breath";
    if (prog >= 113 && prog <= 119) return "Percussion Punch";
    if (prog == 52 || prog == 53) return "Cathedral";
    if (prog == 21 || prog == 109 || prog == 110 || prog == 0) return "Tavern Room";
    return "Concert Hall";
}

const char* fxPresetForSynthCategory (const std::string& category, int section)
{
    if (section == DrumsSection || category == "Percussion & Battle Drums") return "Percussion Punch";
    if (category == "Brass" || category == "Royal & Battle") return section == BassSection ? "Low Brass Power" : "Brass Section";
    if (category == "Strings") return section == BassSection ? "Bass Deep Orchestral" : "Strings Section";
    if (category == "Orchestral Bass") return "Bass Deep Orchestral";
    if (category == "Woodwinds") return "Woodwinds Breath";
    if (category == "Plucked" || category == "Mallets & Bells") return "Soft Harp & Bells";
    if (category == "Modal Bells & Percussion") return section == BassSection ? "Timpani & Toms Thunder" : "Concert Hall";
    return "Dry (no FX)";   // pads, fantasy instruments, ambience and effects keep their own sound
}

const char* autoFxPreset (int program, const std::string& soundName, int section)
{
    if (program >= 0) return fxPresetForProgram (program, section);
    if (section == DrumsSection) return "Percussion Punch";
    const std::string name = soundName == "Taiko War Drum" ? std::string ("Medieval War Drum") : soundName;
    for (auto& sp : synthPresets())
    {
        if (name != sp.name) continue;
        const char* f = fxPresetForSynthCategory (sp.category, section);
        const std::string cat = sp.category;
        if (std::string (f) != "Dry (no FX)" || cat == "Synth Pads" || cat.find ("FX") != std::string::npos
            || cat.find ("Ambien") != std::string::npos || name.rfind ("FX ", 0) == 0)
            return f;
        // leads and fantasy instruments: go by the instrument the name says
        auto has = [&] (std::initializer_list<const char*> ks) { for (auto* k : ks) if (name.find (k) != std::string::npos) return true; return false; };
        if (has ({ "Flute", "Oboe", "Clarinet", "Whistle", "Piccolo", "Recorder", "Bassoon", "Ocarina", "Pipe", "Panpipe", "Shawm" }))
            return "Woodwinds Breath";
        if (has ({ "Horn", "Trumpet", "Trombone", "Tuba", "Brass", "Fanfare" })) return section == BassSection ? "Low Brass Power" : "Brass Section";
        if (has ({ "Violin", "Viola", "Cello", "Fiddle", "String" })) return section == BassSection ? "Bass Deep Orchestral" : "Strings Section";
        if (has ({ "Harp", "Lute", "Lyre", "Zither", "Dulcimer", "Bell", "Celesta", "Kalimba", "Marimba" })) return "Soft Harp & Bells";
        if (has ({ "Choir", "Voice", "Siren" })) return "Cathedral";
        return f;
    }
    return "Dry (no FX)";
}

int gmKitForDrumKit (const std::string& kit)
{
    if (kit == "Medieval Folk Kit") return 8;      // room kit: frame drums, tambourine
    return 48;                                     // orchestra kit: concert drums and timpani
}

// Level trims for the factory bank, measured by Tools/measure_loudness.cpp --sf
struct SfTrim { int bank, program; float db; };
static const SfTrim kSfTrims[] = {
#include "SoundFontLoudness.inc"
    { -1, -1, 0.0f }
};

static float sfTrimDb (const SoundFontBank& b, int bank, int program)
{
    if (b.name.rfind ("GeneralUser", 0) != 0) return 0.0f;
    for (auto* t = kSfTrims; t->bank >= 0; ++t)
        if (t->bank == bank && t->program == program) return t->db;
    return 0.0f;
}

// ---------------------------------------------------------------------------
SoundFontPlayer::~SoundFontPlayer() { SoundFontBank::closeCopy (f); }

bool SoundFontPlayer::init (std::shared_ptr<const SoundFontBank> b, double sampleRate)
{
    SoundFontBank::closeCopy (f);
    f = nullptr;
    bank = std::move (b);
    if (bank == nullptr) return false;
    f = bank->makeCopy();
    if (f == nullptr) return false;
    tsf_set_output (f, TSF_STEREO_UNWEAVED, (int) sampleRate, kGainDb);
    tsf_set_max_voices (f, 96);
    // allocate channels 0 and 9 now so nothing allocates while playing
    tsf_channel_set_presetnumber (f, 9, 0, 1);
    tsf_channel_set_presetnumber (f, 0, 0, 0);
    program = -1; drums = false;
    buf.assign (4096 * 2, 0.0f);
    return true;
}

void SoundFontPlayer::setSampleRate (double sampleRate)
{
    if (f != nullptr) tsf_set_output (f, TSF_STEREO_UNWEAVED, (int) sampleRate, kGainDb);
}

void SoundFontPlayer::setProgram (int prog, bool isDrums)
{
    if (f == nullptr || (prog == program && isDrums == drums)) return;
    tsf_channel_sounds_off_all (f, 0);
    tsf_channel_sounds_off_all (f, 9);
    program = prog; drums = isDrums;
    const int ch = drums ? 9 : 0;
    if (drums)
    {
        // a kit the bank lacks falls back to the standard kit
        int kit = bank->has (128, prog) ? prog : 0;
        tsf_channel_set_presetnumber (f, ch, kit, 1);
    }
    else tsf_channel_set_presetnumber (f, ch, std::clamp (prog, 0, 127), 0);
    trim = std::pow (10.0f, sfTrimDb (*bank, drums ? 128 : 0, drums ? (bank->has (128, prog) ? prog : 0) : prog) / 20.0f);
    applyVolume();
}

void SoundFontPlayer::applyVolume()
{
    float g = expr * (dyn >= 0 ? (0.45f + 0.55f * dyn) / (0.45f + 0.55f * 0.78f) : 1.0f);
    tsf_channel_set_volume (f, drums ? 9 : 0, std::clamp (g, 0.0f, 1.4f) * trim);
}

void SoundFontPlayer::allNotesOff()
{
    if (f == nullptr) return;
    tsf_channel_note_off_all (f, 0);
    tsf_channel_note_off_all (f, 9);
}

void SoundFontPlayer::handle (const MidiEvent& e)
{
    const int ch = drums ? 9 : 0;
    if (e.isNoteOn())
    {
        int key = e.data1;
        if (drums && program == 48)
        {
            // the orchestra kit plays timpani on 41..53: keep hats and cymbals on real cymbals
            switch (key)
            {
                case 42: case 44: key = 54; break;      // tambourine
                case 46: key = 54; break;
                case 49: case 52: case 55: case 57: key = 57; break;   // concert cymbal 2
                case 51: case 53: case 59: key = 59; break;            // concert cymbal 1
                default: break;
            }
        }
        // velocity curve: SoundFonts get loud fast, ease the top end a little
        float v = e.data2 / 127.0f;
        tsf_channel_note_on (f, ch, key, std::pow (v, 1.15f));
    }
    else if (e.isNoteOff())
    {
        int key = e.data1;
        if (drums) return;   // drum samples play out
        tsf_channel_note_off (f, ch, key);
    }
    else if ((e.status & 0xF0) == 0xB0)
    {
        switch (e.data1)
        {
            case 120: tsf_channel_sounds_off_all (f, ch); break;
            case 123: tsf_channel_note_off_all (f, ch); break;
            case 1:   dyn = e.data2 / 127.0f; break;
            case 11:  expr = e.data2 / 127.0f; break;
            case 121: dyn = -1; expr = 1; break;
            case 64:  tsf_channel_set_sustain (f, ch, e.data2 >= 64); break;
            default: break;
        }
        applyVolume();
    }
}

void SoundFontPlayer::render (const std::vector<MidiEvent>& events, float* left, float* right, int numSamples)
{
    std::fill (left, left + numSamples, 0.0f);
    std::fill (right, right + numSamples, 0.0f);
    if (f == nullptr) return;
    int pos = 0;
    size_t ei = 0;
    while (pos < numSamples)
    {
        while (ei < events.size() && events[ei].sampleOffset <= pos) handle (events[ei++]);
        int end = numSamples;
        if (ei < events.size()) end = std::min (numSamples, std::max (pos + 1, events[ei].sampleOffset));
        while (pos < end)
        {
            const int n = std::min (end - pos, (int) buf.size() / 2);
            tsf_render_float (f, buf.data(), n, 0);
            for (int i = 0; i < n; ++i) { left[pos + i] = buf[(size_t) i]; right[pos + i] = buf[(size_t) (n + i)]; }
            pos += n;
        }
    }
}
} // namespace cp
