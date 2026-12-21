#include "FactoryPresets.h"
#include "../Engine/Presets.h"

using namespace cp;

namespace
{
void set (ChordpeggioProcessor& p, const juce::String& id, float v)
{
    if (auto* prm = p.apvts.getParameter (id)) prm->setValueNotifyingHost (prm->convertTo0to1 (v));
}

void synth (ChordpeggioProcessor& p, const char* name)
{
    p.instrument.unload();
    p.setSectionSynthByName (-1, name);   // v13: maps bells and plucks to the modal synth
}

int arpIndex (const char* name)
{
    auto& a = arpPresets();
    for (size_t i = 0; i < a.size(); ++i) if (juce::String (a[i].name) == name) return (int) i;
    return 0;
}

void arp (ChordpeggioProcessor& p, const char* name, int bars = 1)
{
    auto& pr = arpPresets()[(size_t) arpIndex (name)];
    set (p, PID::sec (ArpSection, "rate"), (float) (int) pr.rate);
    set (p, PID::sec (ArpSection, "bars"), (float) bars);
    p.setPattern (ArpSection, makeArpPattern (pr, p.buildSettings().timeSig, bars));
}

void chords (ChordpeggioProcessor& p, const char* prog, const char* rhythm = nullptr, bool setScale = true)
{
    const ChordProgression* pr = &chordProgressions()[0];
    for (auto& x : chordProgressions()) if (juce::String (x.name) == prog) pr = &x;
    const ChordRhythm* rh = &chordRhythms()[(size_t) pr->rhythm];
    if (rhythm != nullptr) for (auto& x : chordRhythms()) if (juce::String (x.name) == rhythm) rh = &x;
    if (setScale) set (p, "scale", (float) pr->scale);
    int bars = 4;
    auto s = p.buildSettings();
    p.setPattern (ChordSection, makeChordPattern (*pr, *rh, s.timeSig, s.section[ChordSection].rate, bars));
    set (p, PID::sec (ChordSection, "bars"), (float) bars);
}

const LinePreset* findLine (const std::vector<LinePreset>& v, const char* name)
{
    for (auto& x : v) if (juce::String (x.name) == name) return &x;
    jassertfalse;
    return &v[0];
}

void line (ChordpeggioProcessor& p, int section, const LinePreset& lp, int bars)
{
    const bool mel = section == MelodySection;
    auto ts = p.buildSettings().timeSig;
    if (bars <= 0) bars = juce::jlimit (1, kMaxBars, linePresetBars (lp, ts));
    set (p, PID::sec (section, "enabled"), 1);
    set (p, PID::sec (section, "rate"), (float) (int) lp.rate);
    set (p, PID::sec (section, "bars"), (float) bars);
    p.setPattern (section, makeLinePattern (lp, ts, bars, mel ? kMelodyRowOffset : kBassRowOffset,
                                            mel ? kMelodyRows : kBassRows));
}

/** Melody line from the melody presets (bars 0 = the preset's own length). */
void mel (ChordpeggioProcessor& p, const char* name, int bars = 0) { line (p, MelodySection, *findLine (melodyPresets(), name), bars); }
/** Bass line from the bass presets. */
void bass (ChordpeggioProcessor& p, const char* name, int bars = 0) { line (p, BassSection, *findLine (bassPresets(), name), bars); }

/** Sound for one section only (call after synth(), which sets every section). */
void snd (ChordpeggioProcessor& p, int section, const char* name)
{
    p.instrument.unload();
    const bool ok = p.setSectionSynthByName (section, name);
    jassert (ok); juce::ignoreUnused (ok);
}

const ArpPreset& findStep (const std::vector<ArpPreset>& v, const char* name)
{
    for (auto& x : v) if (juce::String (x.name) == name) return x;
    jassertfalse;
    return v[0];
}

/** v7: Counter melody (a second line under the tune) with its sound. */
void counter (ChordpeggioProcessor& p, const char* name, const char* sound = nullptr, int bars = 0)
{
    auto& lp = *findLine (counterPresets(), name);
    auto ts = p.buildSettings().timeSig;
    if (bars <= 0) bars = juce::jlimit (1, kMaxBars, linePresetBars (lp, ts));
    set (p, PID::sec (CounterSection, "enabled"), 1);
    set (p, PID::sec (CounterSection, "rate"), (float) (int) lp.rate);
    set (p, PID::sec (CounterSection, "bars"), (float) bars);
    p.setPattern (CounterSection, makeLinePattern (lp, ts, bars, kCounterRowOffset, kCounterRows));
    if (sound != nullptr) { p.instrument.unload(); p.setSectionSynthByName (CounterSection, sound); }
}

/** An arp written out step by step (for the FX presets that used the old drum-style arps). */
void arpSteps (ChordpeggioProcessor& p, Rate rate, const char* steps, int bars = 1)
{
    ArpPreset pr { "Custom", "Custom", rate, steps };
    set (p, PID::sec (ArpSection, "rate"), (float) (int) rate);
    set (p, PID::sec (ArpSection, "bars"), (float) bars);
    p.setPattern (ArpSection, makeArpPattern (pr, p.buildSettings().timeSig, bars));
}

/** v6: Drums groove on a built-in kit. */
void drums (ChordpeggioProcessor& p, const char* name, const char* kit = "Orchestral Battle Kit", int bars = 0)
{
    auto& pr = findStep (drumPresets(), name);
    auto ts = p.buildSettings().timeSig;
    if (bars <= 0) bars = juce::jlimit (1, kMaxBars, presetBars (pr, ts));
    set (p, PID::sec (DrumsSection, "enabled"), 1);
    set (p, PID::sec (DrumsSection, "rate"), (float) (int) pr.rate);
    set (p, PID::sec (DrumsSection, "bars"), (float) bars);
    p.setPattern (DrumsSection, makeArpPattern (pr, ts, bars));
    if (kit == nullptr) return;   // keep the current kit or VST
    const bool ok = p.setSectionSynthByName (DrumsSection, kit);
    jassert (ok); juce::ignoreUnused (ok);
}

/** v6: Var Loop / patterns / behaviour for one section. */
void evolve (ChordpeggioProcessor& p, int section, int patterns, bool varLoop, Behavior b = Behavior::Off)
{
    set (p, PID::sec (section, "patterns"), (float) patterns);
    for (int k = 0; k < 4; ++k) p.setPatternVar (section, k, varLoop);
    set (p, PID::sec (section, "behavior"), (float) (int) b);
}

/** The usual dungeon-band layout: one sound per section. */
void band (ChordpeggioProcessor& p, const char* melSnd, const char* arpSnd, const char* chordSnd, const char* bassSnd)
{
    synth (p, arpSnd);
    snd (p, MelodySection, melSnd);
    snd (p, ChordSection, chordSnd);
    snd (p, BassSection, bassSnd);
}
} // namespace

void resetToDefaults (ChordpeggioProcessor& p)
{
    // PLAY and LATCH are transport state, not part of a sound: changing preset keeps them as they are.
    for (auto* prm : p.getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (prm))
            if (r->getParameterID() != "play" && r->getParameterID() != "latch"
                && r->getParameterID() != "preferModal" && r->getParameterID() != "diceStyle")   // v13: preferences, not part of a sound
                r->setValueNotifyingHost (r->getDefaultValue());
    p.setPattern (RecordSection, {});
    p.clearPatternExtras();   // v9: patterns 2..4 follow the new pattern 1 again, plain 1 2 3 4 order
    // Classic presets are Arp + Chord only; the band presets switch Melody, Bass, Counter and Drums on themselves.
    set (p, PID::sec (MelodySection, "enabled"), 0);
    set (p, PID::sec (BassSection, "enabled"), 0);
    set (p, PID::sec (CounterSection, "enabled"), 0);
    set (p, PID::sec (DrumsSection, "enabled"), 0);
    // presets made before v6 had chords playing through the arp (the old Follow switch, on)
    set (p, "thru", (float) (int) Thru::Arp);
}

namespace
{
/** v9: a pad (Chord section, Pad style) with a simple arpeggio floating above it. */
void padArp (ChordpeggioProcessor& p, int key, const char* arpName, const char* prog, const char* arpSnd, const char* padSnd, double bpm)
{
    resetToDefaults (p);
    set (p, "key", (float) key);
    arp (p, arpName, 2);
    chords (p, prog);
    set (p, "thru", 0);
    set (p, "chordStyle", (float) (int) ChordStyle::Pad);
    set (p, PID::sec (ChordSection, "velocity"), 0.7f);
    set (p, PID::sec (ArpSection, "velocity"), 0.85f);
    synth (p, arpSnd);
    snd (p, ChordSection, padSnd);
    set (p, "bpm", (float) bpm);
}

/** v9: the order a section's patterns play in, e.g. "1 2 1 3". */
void order (ChordpeggioProcessor& p, int section, const char* text) { p.setOrderText (section, text); }
} // namespace

// Key indices: C=0 C#=1 D=2 D#=3 E=4 F=5 F#=6 G=7 G#=8 A=9 A#=10 B=11
const std::vector<FactoryPreset>& getFactoryPresets()
{
    using CT = ChordType;
    static const std::vector<FactoryPreset> presets = {
        { "Init - Harp & Strings", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); arp (p, "Lute Fingerpicking"); chords (p, "Hero's Dawn"); synth (p, "Concert Harp"); set (p, "bpm", 96); } },
        { "Kingdom Overworld", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); arp (p, "Overworld"); chords (p, "World Map");
            synth (p, "Pizzicato"); set (p, "bpm", 112); } },
        { "Tavern Jig", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 7); arp (p, "Jig"); chords (p, "Tavern Round", "Ostinato Pulse");
            set (p, PID::sec (ChordSection, "velocity"), 0.6f); synth (p, "Bard's Mandolin"); set (p, "bpm", 132); } },
        { "Elven Forest", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); arp (p, "Elven Shimmer"); chords (p, "Elven City");
            set (p, "chordType", (float) CT::Add9); synth (p, "Elven Pad"); set (p, "bpm", 84); } },
        { "Dragon's Lair Battle", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); arp (p, "Battle Charge"); chords (p, "Clash of Armies");
            set (p, PID::sec (ArpSection, "octave"), -1);
            synth (p, "Low Brass"); set (p, "bpm", 152); } },
        { "Royal Coronation", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 10); arp (p, "Royal Fanfare"); chords (p, "Coronation Hymn");
            synth (p, "Brass Fanfare"); set (p, "bpm", 100); } },
        { "Final Boss", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); arp (p, "Boss Ostinato"); chords (p, "Final Battle");
            set (p, "chordType", (float) CT::EpicFifths); set (p, PID::sec (ArpSection, "octave"), -1);
            synth (p, "Spiccato Strings"); set (p, "bpm", 164); } },
        { "Haunted Crypt", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 1); arp (p, "Haunted Crypt"); chords (p, "Haunted Crypt");
            synth (p, "Glass Harmonica"); set (p, "bpm", 72); } },
        { "Mystic Library", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 9); arp (p, "Arcane Tower"); chords (p, "Forbidden Library");
            synth (p, "Celesta"); set (p, "bpm", 88); } },
        { "Frozen Peaks", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 6); arp (p, "Frozen Lake"); chords (p, "Frozen Peaks");
            set (p, "chordType", (float) CT::Sus2); synth (p, "Crystal Cave"); set (p, "bpm", 76); } },
        { "Desert Kingdom", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); set (p, "arpMode", 1); arp (p, "Snake Charmer"); chords (p, "Desert Kingdom");
            synth (p, "Oboe"); set (p, "bpm", 104); } },
        { "Sea Voyage", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 5); arp (p, "Sailing"); chords (p, "Open Sea", "Waltz 1-2-3");
            synth (p, "Concert Harp"); set (p, "bpm", 98); } },
        { "Village Morning", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 7); set (p, "arpMode", 1); arp (p, "Shepherd's Pipe"); chords (p, "Shire Morning");
            synth (p, "Flute"); set (p, "bpm", 92); } },
        { "Monastery Chant", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); set (p, PID::sec (ArpSection, "enabled"), 0);
            chords (p, "Phrygian Monks"); set (p, "chordType", (float) CT::Power); synth (p, "Monks' Chant"); set (p, "bpm", 64); } },
        { "Fallen Hero Lament", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 9); arp (p, "Lullaby Harp"); chords (p, "Fallen Hero");
            set (p, "thru", 0); synth (p, "Violins Legato"); set (p, "bpm", 70); } },
        { "Cathedral Organ", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 0); arp (p, "Hymn"); chords (p, "Requiem");
            set (p, "voicing", (float) Voicing::Orchestral); synth (p, "Pipe Organ"); set (p, "bpm", 72); } },
        { "Music Box Lullaby", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 5); arp (p, "Music Box"); chords (p, "Wishing Star");
            synth (p, "Music Box"); set (p, "bpm", 84); } },
        { "Medieval Estampie", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); arp (p, "Estampie"); chords (p, "Dorian Dance");
            synth (p, "Hurdy-Gurdy"); set (p, "bpm", 120); } },
        // ---- cutscenes & ambience
        { "Cutscene - Prologue", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); arp (p, "Slow Bloom", 2); chords (p, "Prologue");
            set (p, "chordType", (float) CT::Add9); synth (p, "Cutscene Strings Swell"); set (p, "bpm", 70); } },
        { "Cutscene - Flashback", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 9); arp (p, "Memory Echo", 2); chords (p, "Flashback");
            synth (p, "Memory Flashback"); set (p, "bpm", 66); } },
        { "Cutscene - Starlit Camp", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 5); arp (p, "Drifting Motes", 2); chords (p, "Starlit Camp");
            synth (p, "Starlit Sky"); set (p, "bpm", 72); } },
        { "Cutscene - The Gods Awaken", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 0); set (p, PID::sec (ArpSection, "enabled"), 0); chords (p, "The Gods Awaken");
            set (p, "voicing", (float) Voicing::Orchestral); synth (p, "Celestial Choir Pad"); set (p, "bpm", 60); } },
        { "Ambient - Misty Ruins", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); set (p, PID::sec (ArpSection, "enabled"), 0); chords (p, "Misty Ruins");
            set (p, "chordType", (float) CT::Sus2); synth (p, "Misty Vale"); set (p, "bpm", 60); } },
        { "Ambient - Underworld", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 1); set (p, PID::sec (ArpSection, "enabled"), 0); chords (p, "Dark Omen");
            set (p, PID::sec (ChordSection, "octave"), -1); synth (p, "Underworld Drone"); set (p, "bpm", 56); } },
        { "Ambient - Ocean of Stars", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 7); arp (p, "Starfield", 1); chords (p, "Lost in Time");
            synth (p, "Ocean of Stars"); set (p, "bpm", 64); } },
        // ---- magic sound effects (hold a key or press PLAY)
        { "Magic FX - Spell Cast", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); arp (p, "Spell Glissando Up"); chords (p, "Spell Chord");
            synth (p, "FX Spell Cast"); set (p, "bpm", 100); } },
        { "Magic FX - Fairy Sparkle", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); arp (p, "Sparkle Burst"); chords (p, "Fairy Ring Chords");
            set (p, PID::sec (ArpSection, "octave"), 1); synth (p, "FX Fairy Sparkle"); set (p, "bpm", 96); } },
        { "Magic FX - Healing Light", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 7); arp (p, "Healing Cascade"); chords (p, "Spell Chord");
            synth (p, "FX Healing Light"); set (p, "bpm", 80); } },
        { "Magic FX - Portal", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 0); arp (p, "Portal Spiral"); chords (p, "Portal Opens");
            synth (p, "FX Portal Swirl"); set (p, "bpm", 90); } },
        { "Magic FX - Level Up", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 0); arp (p, "Level Up"); chords (p, "Spell Chord");
            synth (p, "FX Level Up Chime"); set (p, "bpm", 110); } },
        { "Magic FX - Treasure", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 5); arp (p, "Treasure Chest"); chords (p, "Spell Chord");
            synth (p, "FX Treasure Shimmer"); set (p, "bpm", 100); } },
        { "Magic FX - Ice Shards", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 11); arp (p, "Frost Shards"); chords (p, "Spell Chord");
            set (p, PID::sec (ArpSection, "octave"), 1); synth (p, "FX Ice Shards"); set (p, "bpm", 92); } },
        { "Magic FX - Fireball", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); arp (p, "Fire Burst"); chords (p, "Curse Chord");
            set (p, PID::sec (ArpSection, "octave"), -1); synth (p, "FX Fireball Whoosh"); set (p, "bpm", 96); } },
        { "Magic FX - Thunder", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); arp (p, "Thunder Roll"); chords (p, "Curse Chord");
            set (p, PID::sec (ArpSection, "octave"), -2); synth (p, "FX Thunder Strike"); set (p, "bpm", 70); } },
        { "Magic FX - Curse", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 1); set (p, PID::sec (ArpSection, "enabled"), 0); chords (p, "Curse Chord");
            synth (p, "FX Curse"); set (p, "bpm", 60); } },
        { "Magic FX - Summoning", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); arp (p, "Summon Circle"); chords (p, "Arcane Ritual");
            set (p, PID::sec (ArpSection, "octave"), -1); synth (p, "FX Summoning Rumble"); set (p, "bpm", 84); } },
        // ================= full band (Melody + Arp + Chord + Bass)
        { "Band - Hero's Call", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); mel (p, "Hero's Call"); arp (p, "Lute Fingerpicking"); chords (p, "Hero's Dawn");
            bass (p, "Root & Fifth Halves"); band (p, "Solo Horn Call", "Concert Harp", "String Ensemble", "Cello & Bass Section"); set (p, "bpm", 100); } },
        { "Band - Tavern Night", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 7); mel (p, "Tavern Jig"); arp (p, "Jig"); chords (p, "Tavern Round", "Ostinato Pulse");
            bass (p, "Jig Bass"); band (p, "Bard's Fiddle", "Bard's Mandolin", "Lute", "Contrabass Pizzicato");
            set (p, PID::sec (ChordSection, "velocity"), 0.55f); set (p, "bpm", 132); } },
        { "Band - Elven Grove", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); mel (p, "Elven Air"); arp (p, "Elven Shimmer"); chords (p, "Elven City");
            bass (p, "Floating Fifths"); band (p, "Elven Flute", "Concert Harp", "Elven Pad", "Harp Bass"); set (p, "bpm", 84); } },
        { "Band - Sea Shanty", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 5); mel (p, "Sea Shanty"); arp (p, "Sailing"); chords (p, "Open Sea", "Waltz 1-2-3");
            bass (p, "Folk Bounce"); band (p, "Tin Whistle", "Lute", "Hurdy-Gurdy", "Contrabass Pizzicato"); set (p, "bpm", 110); } },
        { "Band - Wizard's Tower", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 9); mel (p, "Wizard's Tower"); arp (p, "Arcane Tower"); chords (p, "Forbidden Library");
            bass (p, "Dream Bass"); band (p, "Ocarina", "Celesta", "Ethereal Choir", "Sub Drone Bass"); set (p, "bpm", 88); } },
        { "Band - Fallen Hero", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 9); mel (p, "Fallen Hero's Lament"); arp (p, "Lullaby Harp"); chords (p, "Fallen Hero");
            bass (p, "Whole-Note Roots"); band (p, "Solo Cello", "Concert Harp", "Violins Legato", "Low Strings"); set (p, "bpm", 68); } },
        { "Band - Credits Roll", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 0); mel (p, "Credits Theme"); arp (p, "Slow Bloom", 2); chords (p, "Prologue");
            bass (p, "Cutscene Swell"); band (p, "Solo Violin", "Concert Harp", "Cutscene Strings Swell", "Cello & Bass Section"); set (p, "bpm", 76); } },
        // ================= royal court
        { "Royal - Grand Coronation", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 10); mel (p, "Coronation Theme"); arp (p, "Fanfare Triplets"); chords (p, "Grand Coronation");
            bass (p, "Coronation Steps"); band (p, "Royal Trumpets", "Herald Brass Section", "Coronation Organ", "Tuba"); set (p, "bpm", 96); } },
        { "Royal - Herald Trumpets", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 3); mel (p, "Herald Trumpets"); arp (p, "Herald Calls"); chords (p, "Imperial Anthem");
            bass (p, "Herald Bass"); band (p, "Trumpet Herald", "Brass Fanfare", "Court Strings", "Low Brass"); set (p, "bpm", 108); } },
        { "Royal - Palace Ballroom", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 7); mel (p, "Noble Court Dance"); arp (p, "Ballroom Glide"); chords (p, "Palace Ballroom", "Waltz 1-2-3");
            bass (p, "Minuet Steps"); band (p, "Solo Violin", "Court Harpsichord Duo", "Court Strings", "Contrabass Pizzicato"); set (p, "bpm", 120); } },
        { "Royal - King's Procession", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); mel (p, "King's Procession"); arp (p, "Throne Room Cascade"); chords (p, "Queen's Procession");
            drums (p, "Processional Drums", "Medieval Folk Kit"); band (p, "French Horns", "Concert Harp", "Heroic Strings Octaves", "Timpani"); set (p, "bpm", 84); } },
        { "Royal - Throne of Gold", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 5); mel (p, "Royal Entrance"); arp (p, "Crown Jewels"); chords (p, "Throne of Gold");
            bass (p, "Royal March"); band (p, "Royal Trumpets", "Glockenspiel", "String Ensemble", "Cello & Bass Section"); set (p, "bpm", 100); } },
        { "Royal - Courtly Minuet", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 0); mel (p, "Queen's Grace"); arp (p, "Noble Minuet"); chords (p, "King's Banquet");
            bass (p, "Courtly Dance"); band (p, "Flute", "Harpsichord", "Court Strings", "Bassoon"); set (p, "bpm", 112); } },
        // ================= battle
        { "Battle - Call to Arms", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); mel (p, "Call to Arms"); arp (p, "Spear Line"); chords (p, "Battle Hymn");
            bass (p, "Battle Ostinato"); band (p, "War Horns", "Spiccato Strings", "Battle Choir", "Low Strings"); set (p, "bpm", 150); } },
        { "Battle - Cavalry Charge", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); mel (p, "Charge!"); arp (p, "Warhorse Charge"); chords (p, "Cavalry Charge");
            bass (p, "Cavalry"); band (p, "Royal Trumpets", "Spiccato Strings", "Herald Brass Section", "Cello & Bass Section"); set (p, "bpm", 160); } },
        { "Battle - Siege of the Fortress", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 9); mel (p, "Siege March"); set (p, PID::sec (ArpSection, "enabled"), 0); chords (p, "Siege of the Fortress");
            drums (p, "Siege Drums", "Orchestral Battle Kit"); band (p, "War Horns", "War Toms", "Epic Brass Stabs", "Medieval War Drum"); set (p, "bpm", 120); } },
        { "Battle - Clash of Titans", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 1); mel (p, "Clash of Armies"); arp (p, "Clashing Blades"); chords (p, "Clash of Titans");
            set (p, "chordType", (float) CT::EpicFifths); bass (p, "Epic 3-3-2");
            band (p, "Heroic Strings Octaves", "Spiccato Strings", "Battle Choir", "Low Brass"); set (p, "bpm", 156); } },
        { "Battle - Orc Invasion", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); mel (p, "War Horn"); arp (p, "Orc Warband"); chords (p, "Orc Invasion");
            drums (p, "Orc Horde Drums", "Orchestral Battle Kit"); band (p, "War Horns", "Low Brass", "Battle Choir", "Thunder Drum Ensemble"); set (p, "bpm", 138); } },
        { "Battle - Dragon's Fury", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); mel (p, "Dragon's Fury"); arp (p, "Dragon's Breath"); chords (p, "Dragon's Lair");
            drums (p, "Dragon Attack Drums", "Medieval War Drums"); band (p, "Solo Horn Call", "Spiccato Strings", "Epic Brass Stabs", "Medieval War Drum"); set (p, "bpm", 164); } },
        { "Battle - Boss Fight", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); mel (p, "Boss Theme"); arp (p, "Boss Ostinato"); chords (p, "Final Battle");
            set (p, "chordType", (float) CT::EpicFifths); bass (p, "Boss Riff");
            band (p, "Heroic Strings Octaves", "Spiccato Strings", "Battle Choir", "Low Brass"); set (p, "bpm", 168); } },
        { "Battle - Last Line of Defense", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 7); mel (p, "Last Stand"); arp (p, "Shield Bash"); chords (p, "Last Line of Defense");
            bass (p, "Octave Hammer"); band (p, "French Horns", "Spiccato Strings", "String Ensemble", "Low Strings"); set (p, "bpm", 144); } },
        { "Battle - Victory at Last", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 0); mel (p, "Victory Fanfare"); arp (p, "Victory Charge"); chords (p, "Victory at Last");
            drums (p, "Battle March Drums", "Marching Army Kit"); band (p, "Royal Trumpets", "Herald Brass Section", "String Ensemble", "Timpani"); set (p, "bpm", 126); } },
        // ================= battle drums & percussion
        { "Drums - Medieval War Drums", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); set (p, PID::sec (ChordSection, "enabled"), 0); set (p, PID::sec (ArpSection, "enabled"), 0);
            drums (p, "Field Drum Muster", "Medieval War Drums"); synth (p, "War Toms"); set (p, "bpm", 120); } },
        { "Drums - War Drum Charge", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); set (p, PID::sec (ChordSection, "enabled"), 0); set (p, PID::sec (ArpSection, "enabled"), 0);
            drums (p, "Charge Drums", "Marching Army Kit"); synth (p, "Battle Snare"); set (p, "bpm", 150); } },
        { "Drums - Marching Army", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 0); set (p, PID::sec (ChordSection, "enabled"), 0); set (p, PID::sec (ArpSection, "enabled"), 0);
            drums (p, "Battle March Drums", "Marching Army Kit"); synth (p, "Marching Snare"); set (p, "bpm", 112); } },
        { "Drums - Thunder Drums", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 1); set (p, PID::sec (ChordSection, "enabled"), 0); set (p, PID::sec (ArpSection, "enabled"), 0);
            drums (p, "Epic Drum Ensemble", "Orchestral Battle Kit"); synth (p, "Thunder Drum Ensemble"); set (p, "bpm", 132); } },
        { "Drums - Viking Stomp", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); set (p, PID::sec (ChordSection, "enabled"), 0); set (p, PID::sec (ArpSection, "enabled"), 0);
            drums (p, "Viking Stomp", "Orchestral Battle Kit"); synth (p, "Frame Drum"); set (p, "bpm", 96); } },
        { "Drums - Ambush!", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 9); set (p, PID::sec (ChordSection, "enabled"), 0); set (p, PID::sec (ArpSection, "enabled"), 0);
            drums (p, "Ambush Drums", "Orchestral Battle Kit"); synth (p, "War Toms"); set (p, "bpm", 140); } },
        { "Drums - Army Approaches", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); set (p, PID::sec (ArpSection, "enabled"), 0); chords (p, "Dark Army Marches");
            drums (p, "War Drum Roll", "Orchestral Battle Kit"); synth (p, "Battle Snare"); snd (p, ChordSection, "Low Brass");
            set (p, "bpm", 100); } },
        { "Drums - Boss Battle Kit", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); set (p, PID::sec (ArpSection, "enabled"), 0); chords (p, "Hydra Battle"); set (p, "chordType", (float) CT::Power);
            drums (p, "Boss Battle Drums", "Medieval War Drums"); synth (p, "Epic Brass Stabs");
            set (p, "bpm", 160); } },
        { "Percussion - Bodhran Reel", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); mel (p, "Merry Minstrel"); set (p, PID::sec (ArpSection, "enabled"), 0); chords (p, "Tavern Round", "Ostinato Pulse");
            drums (p, "Bodhran Reel", "Medieval Folk Kit"); band (p, "Tin Whistle", "Frame Drum", "Lute", "Bodhran"); set (p, "bpm", 126); } },
        { "Percussion - Anvil Forge", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 9); set (p, PID::sec (ChordSection, "enabled"), 0); set (p, PID::sec (ArpSection, "enabled"), 0);
            drums (p, "Anvil Forge", "Dungeon Percussion"); synth (p, "Anvil Strike"); set (p, "bpm", 104); } },
        { "Percussion - Gong & Timpani", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 0); set (p, PID::sec (ArpSection, "enabled"), 0); chords (p, "Imperial Anthem");
            drums (p, "Timpani Fifths", "Dungeon Percussion"); synth (p, "Tam-Tam Gong"); snd (p, ChordSection, "Coronation Organ");
            set (p, "bpm", 72); } },
        { "Percussion - Desert Castanets", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); set (p, "arpMode", 1); mel (p, "Desert Caravan"); arp (p, "Snake Charmer"); chords (p, "Desert Kingdom");
            drums (p, "Castanet Flourish", "Medieval Folk Kit"); band (p, "Oboe", "Lute", "Hurdy-Gurdy", "Castanets"); set (p, "bpm", 108); } },
        { "Percussion - Tambourine Jig", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 7); mel (p, "Harvest Dance"); set (p, PID::sec (ArpSection, "enabled"), 0); chords (p, "Shire Morning");
            drums (p, "Tambourine Jig", "Medieval Folk Kit"); band (p, "Recorder", "Tambourine", "Bard's Mandolin", "Tambourine"); set (p, "bpm", 128); } },
        { "Percussion - Bell Tower", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 5); arpSteps (p, Rate::Eighth, "0 2 4 3 0 2 4 3"); chords (p, "Requiem");
            bass (p, "Distant Tolling"); synth (p, "Tubular Bells"); snd (p, ChordSection, "Cathedral Choir"); snd (p, BassSection, "Tam-Tam Gong");
            set (p, "bpm", 66); } },
        // ================= dungeon
        { "Dungeon - Crawl", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 9); mel (p, "Dungeon Crawl"); arp (p, "Crypt Crawl"); chords (p, "Endless Corridors");
            bass (p, "Creeping Bass"); band (p, "Oboe", "Pizzicato", "Dungeon Depths", "Contrabass Pizzicato"); set (p, "bpm", 92); } },
        { "Dungeon - Torchlit Corridor", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); mel (p, "Torchlit Corridor"); arp (p, "Torch Flicker"); chords (p, "Echoing Depths");
            bass (p, "Dungeon Heartbeat"); band (p, "Clarinet", "Hammered Dulcimer", "Torchlit Corridor", "Sub Drone Bass"); set (p, "bpm", 80); } },
        { "Dungeon - Dripping Cavern", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); mel (p, "Dripping Cavern"); arp (p, "Echoing Drips"); chords (p, "Underground Lake");
            bass (p, "Dripping Low"); band (p, "Glass Harmonica", "FX Water Drip", "Dripping Cavern", "Sub Drone Bass"); set (p, "bpm", 70); } },
        { "Dungeon - Labyrinth", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 11); mel (p, "Labyrinth"); arp (p, "Distant Chains"); chords (p, "Endless Corridors");
            bass (p, "Labyrinth Walk"); band (p, "Bassoon", "Marimba", "Catacomb Drone", "Contrabass Pizzicato"); set (p, "bpm", 96); } },
        { "Dungeon - Trap Room", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 1); mel (p, "Trap Room"); arp (p, "Spider Legs"); chords (p, "Soul Prison");
            bass (p, "Half-Step Dread"); band (p, "Spiccato Strings", "Tremolo Strings", "Dungeon Depths", "Low Strings"); set (p, "bpm", 132); } },
        { "Dungeon - Sealed Door", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 6); mel (p, "Sealed Door"); arp (p, "Sealed Chamber"); chords (p, "Abyss Gaze");
            bass (p, "Abyss Rumble"); band (p, "Monks' Chant", "Fog Bells", "Ancient Ruins Pad", "Abyssal Rumble"); set (p, "bpm", 60); } },
        { "Dungeon - Forgotten Shrine", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); mel (p, "Rune Glow"); arp (p, "Forgotten Shrine"); chords (p, "Forgotten Shrine");
            bass (p, "Floating Fifths"); band (p, "Boy Soprano", "Celesta", "Forgotten Shrine", "Low Choir Bass"); set (p, "bpm", 66); } },
        { "Dungeon - Crystal Grotto", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 8); mel (p, "Spirit Lights"); arp (p, "Glowing Crystals"); chords (p, "Crystal Grotto");
            bass (p, "Deep Tide"); band (p, "Ocarina", "Crystal Cave", "Underground Lake", "Sub Drone Bass"); set (p, "bpm", 72); } },
        { "Dungeon - Goblin Warrens", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); mel (p, "Goblin Scurry"); arp (p, "Goblin Chatter"); chords (p, "Troll Cave");
            bass (p, "Skeleton Shuffle"); band (p, "Clarinet", "Pizzicato", "Goblin Warrens", "Bassoon"); set (p, "bpm", 140); } },
        { "Dungeon - Deeper Down", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 3); mel (p, "Deeper Down"); arp (p, "Cavern Wind"); chords (p, "Echoing Depths");
            bass (p, "Abyss Rumble"); band (p, "Solo Cello", "Crypt Wind", "Dungeon Depths", "Abyssal Rumble"); set (p, "bpm", 64); } },
        { "Dungeon - Underground River", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 7); set (p, PID::sec (MelodySection, "enabled"), 0); arp (p, "Underground River"); chords (p, "Underground Lake");
            bass (p, "Deep Tide"); band (p, "Elven Flute", "Concert Harp", "Underground Lake", "Sub Drone Bass"); set (p, "bpm", 76); } },
        // ================= undead & haunted
        { "Undead - Skeleton Waltz", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 9); mel (p, "Skeleton Waltz"); arp (p, "Skeleton Xylophone"); chords (p, "Skeleton Dance", "Waltz 1-2-3");
            bass (p, "Vampire Waltz"); band (p, "Marimba", "Marimba", "Pizzicato", "Contrabass Pizzicato"); set (p, "bpm", 138); } },
        { "Undead - Lich King", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 1); mel (p, "Lich King"); arp (p, "Lich Chimes"); chords (p, "Lich's Throne");
            bass (p, "Giant's Footsteps"); band (p, "Undead Choir", "Bone Chimes", "Lich Throne", "Low Choir Bass"); set (p, "bpm", 72); } },
        { "Undead - Necromancer's Ritual", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 6); mel (p, "Necromancer's Chant"); arp (p, "Necro Ritual"); chords (p, "Necromancer's Tower");
            bass (p, "Dungeon Heartbeat"); band (p, "Monks' Chant", "Tubular Bells", "Undead Choir", "Low Choir Bass"); set (p, "bpm", 84); } },
        { "Undead - Graveyard Mist", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); mel (p, "Graveyard Mist"); arp (p, "Ghostly Arpeggio"); chords (p, "Graveyard Mist");
            bass (p, "Ghoul Crawl"); band (p, "Glass Harmonica", "Celesta", "Ghostly Whispers", "Sub Drone Bass"); set (p, "bpm", 66); } },
        { "Undead - Haunted Music Box", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 11); mel (p, "Haunted Music Box"); arp (p, "Cursed Lullaby"); chords (p, "Restless Dead");
            bass (p, "Whole-Note Roots"); band (p, "Music Box", "Music Box", "Haunted Halls", "Low Strings"); set (p, "bpm", 76); } },
        { "Undead - Vampire's Ball", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 7); mel (p, "Vampire's Ball"); arp (p, "Vampire Toccata"); chords (p, "Blood Moon");
            bass (p, "Vampire Waltz"); band (p, "Solo Violin", "Harpsichord", "Vampire Castle Organ", "Low Strings"); set (p, "bpm", 126); } },
        { "Undead - Zombie March", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); mel (p, "Restless Spirits"); arp (p, "Grave Digger"); chords (p, "Undead Legion");
            bass (p, "Zombie March"); band (p, "Bassoon", "Pizzicato", "Catacomb Drone", "Tuba"); set (p, "bpm", 88); } },
        { "Undead - Ghost Ship", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 3); mel (p, "Ghost Ship"); arp (p, "Wraith Swirl"); chords (p, "Ghost Ship");
            bass (p, "Deep Tide"); band (p, "Ethereal Choir", "Glass Harmonica", "Ghostly Whispers", "Abyssal Rumble"); set (p, "bpm", 70); } },
        { "Undead - Tomb of Kings", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 0); mel (p, "Crypt Lullaby"); arp (p, "Tomb Bells"); chords (p, "Tomb of Kings");
            bass (p, "Distant Tolling"); band (p, "Boy Soprano", "Tubular Bells", "Cursed Tomb", "Low Choir Bass"); set (p, "bpm", 62); } },
        { "Undead - Catacomb Echoes", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 5); set (p, PID::sec (MelodySection, "enabled"), 0); arp (p, "Haunted Halls"); chords (p, "Catacomb Echoes");
            bass (p, "Ghoul Crawl"); band (p, "Undead Choir", "Bone Chimes", "Catacomb Drone", "Sub Drone Bass"); set (p, "bpm", 60); } },
        { "Undead - Wraith's Lament", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 8); mel (p, "Ashes"); arp (p, "Wraith Swirl"); chords (p, "Wraith's Lament");
            bass (p, "Whole-Note Roots"); band (p, "Solo Cello", "Glass Harmonica", "Undead Choir", "Low Strings"); set (p, "bpm", 64); } },
        // ================= monster lairs
        { "Monster - Troll Bridge", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); mel (p, "Troll Stomp"); arp (p, "Troll Bridge"); chords (p, "Troll Cave");
            bass (p, "Troll Steps"); band (p, "Tuba", "Bassoon", "Low Brass", "Big Bass Drum"); set (p, "bpm", 92); } },
        { "Monster - Spider Nest", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 1); mel (p, "Spider Nest"); arp (p, "Spider Legs"); chords (p, "Spider Queen");
            bass (p, "Creeping Bass"); band (p, "Tremolo Strings", "Pizzicato", "Spider Den", "Contrabass Pizzicato"); set (p, "bpm", 112); } },
        { "Monster - Beast Approaches", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); mel (p, "Beast Approaches"); arp (p, "Beast Stalking"); chords (p, "Beast Awakens");
            drums (p, "Heartbeat Drum", "Orchestral Battle Kit"); band (p, "War Horns", "Low Strings", "Dungeon Depths", "Medieval War Drum"); set (p, "bpm", 96); } },
        { "Monster - Dragon's Lair", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 9); mel (p, "Dragon Slayer"); arp (p, "Dragon's Breath"); chords (p, "Dragon's Lair");
            bass (p, "Doom Chug"); band (p, "War Horns", "Spiccato Strings", "Dragon Hoard Glimmer", "Low Brass"); set (p, "bpm", 148); } },
        { "Monster - Ogre's Den", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 7); mel (p, "Ogre's Den"); arp (p, "Ogre Stomp"); chords (p, "Ogre Stronghold");
            bass (p, "Giant's Footsteps"); band (p, "Tuba", "War Toms", "Low Brass", "Big Bass Drum"); set (p, "bpm", 84); } },
        { "Monster - Minotaur Maze", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); set (p, "arpMode", 1); mel (p, "Minotaur Maze"); arp (p, "Beast Stalking"); chords (p, "Hydra Battle");
            bass (p, "Labyrinth Walk"); band (p, "Oboe", "Marimba", "Catacomb Drone", "Timpani"); set (p, "bpm", 120); } },
        { "Monster - Wyvern Flight", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); mel (p, "Wyvern Flight"); arp (p, "Wyvern Dive"); chords (p, "Wyvern Peaks");
            bass (p, "Gallop"); band (p, "French Horns", "Spiccato Strings", "Battle Choir", "Cello & Bass Section"); set (p, "bpm", 152); } },
        { "Monster - Kraken Rising", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 3); mel (p, "Deeper Down"); arp (p, "Kraken Rising"); chords (p, "Kraken's Deep");
            bass (p, "Deep Tide"); band (p, "Low Brass", "Low Strings", "Abyssal Rumble", "Sub Drone Bass"); set (p, "bpm", 72); } },
        // ================= treasure
        { "Treasure - Chest Opening", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 5); mel (p, "Treasure Found"); arp (p, "Chest Opening"); chords (p, "Treasure Vault");
            bass (p, "Half-Note Roots"); band (p, "Glockenspiel", "FX Chest Open", "Dragon Hoard Glimmer", "Harp Bass"); set (p, "bpm", 100); } },
        { "Treasure - Golden Hoard", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 7); mel (p, "Gold Hoard"); arp (p, "Golden Hoard"); chords (p, "Golden Hoard");
            bass (p, "Root & Fifth Halves"); band (p, "Celesta", "FX Gold Coins", "Dragon Hoard Glimmer", "Harp Bass"); set (p, "bpm", 96); } },
        { "Treasure - Gem Mine", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 9); mel (p, "Gem Glitter"); arp (p, "Gem Twinkle"); chords (p, "Gem Mine");
            bass (p, "Floating Fifths"); band (p, "Music Box", "FX Gem Sparkle", "Crystal Cave", "Sub Drone Bass"); set (p, "bpm", 90); } },
        { "Treasure - Secret Room", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 0); mel (p, "Treasure Room Door"); arp (p, "Secret Found"); chords (p, "Secret Room");
            bass (p, "Whole-Note Roots"); band (p, "Celesta", "FX Secret Revealed", "Ethereal Choir", "Low Strings"); set (p, "bpm", 92); } },
        { "Treasure - Loot Shop", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); mel (p, "Market Square"); arp (p, "Merchant's Jingle"); chords (p, "Loot Shop");
            bass (p, "Village Oom-pah"); band (p, "Recorder", "Bard's Mandolin", "Hammered Dulcimer", "Tuba"); set (p, "bpm", 118); } },
        { "Treasure - Quest Complete", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 0); mel (p, "Quest Complete"); arp (p, "Rare Drop"); chords (p, "Ancient Relic");
            bass (p, "Royal March"); band (p, "Royal Trumpets", "Glockenspiel", "String Ensemble", "Timpani"); set (p, "bpm", 112); } },
        // ================= more dungeon sound effects (hold a key or press PLAY)
        { "Dungeon FX - Monster Growl", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); arp (p, "Beast Stalking"); set (p, PID::sec (ArpSection, "octave"), -2);
            chords (p, "Curse Chord"); synth (p, "FX Monster Growl"); set (p, "bpm", 70); } },
        { "Dungeon FX - Dragon Roar", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); set (p, PID::sec (ArpSection, "enabled"), 0); chords (p, "Curse Chord");
            set (p, PID::sec (ChordSection, "octave"), -1); synth (p, "FX Dragon Roar"); set (p, "bpm", 60); } },
        { "Dungeon FX - Skeleton Rattle", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 9); arp (p, "Bone Rattle"); chords (p, "Curse Chord"); synth (p, "FX Skeleton Rattle"); set (p, "bpm", 120); } },
        { "Dungeon FX - Ghost Wail", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); arp (p, "Wraith Swirl"); chords (p, "Curse Chord"); synth (p, "FX Ghost Wail"); set (p, "bpm", 64); } },
        { "Dungeon FX - Banshee Shriek", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 1); arp (p, "Wraith Swirl"); set (p, PID::sec (ArpSection, "octave"), 1);
            chords (p, "Curse Chord"); synth (p, "FX Banshee Shriek"); set (p, "bpm", 72); } },
        { "Dungeon FX - Bat Swarm", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 6); arp (p, "Goblin Chatter"); set (p, PID::sec (ArpSection, "octave"), 1);
            chords (p, "Curse Chord"); synth (p, "FX Bat Swarm"); set (p, "bpm", 140); } },
        { "Dungeon FX - Zombie Groan", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); set (p, PID::sec (ArpSection, "enabled"), 0); chords (p, "Curse Chord");
            set (p, PID::sec (ChordSection, "octave"), -1); synth (p, "FX Zombie Groan"); set (p, "bpm", 60); } },
        { "Dungeon FX - Spider Skitter", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 1); arp (p, "Spider Legs"); chords (p, "Curse Chord"); synth (p, "FX Spider Skitter"); set (p, "bpm", 132); } },
        { "Dungeon FX - Troll Stomp", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); arp (p, "Ogre Stomp"); set (p, PID::sec (ArpSection, "octave"), -2);
            chords (p, "Curse Chord"); synth (p, "FX Troll Stomp"); set (p, "bpm", 84); } },
        { "Dungeon FX - Soul Drain", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 6); arp (p, "Soul Drain"); chords (p, "Curse Chord"); synth (p, "FX Soul Drain"); set (p, "bpm", 80); } },
        { "Dungeon FX - Necrotic Blast", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 1); arp (p, "Dark Portal"); chords (p, "Curse Chord"); synth (p, "FX Necrotic Blast"); set (p, "bpm", 96); } },
        { "Dungeon FX - Resurrection", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 7); arp (p, "Resurrection"); chords (p, "Spell Chord"); synth (p, "FX Resurrection"); set (p, "bpm", 80); } },
        { "Dungeon FX - Poison Cloud", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 3); arp (p, "Poison Cloud"); chords (p, "Curse Chord"); synth (p, "FX Poison Cloud"); set (p, "bpm", 76); } },
        { "Dungeon FX - Earthquake", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 0); set (p, PID::sec (ArpSection, "enabled"), 0); chords (p, "Curse Chord");
            set (p, PID::sec (ChordSection, "octave"), -2); synth (p, "FX Earthquake"); set (p, "bpm", 60); } },
        { "Dungeon FX - Gold Coins", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 5); arp (p, "Coin Shower"); set (p, PID::sec (ArpSection, "octave"), 1);
            chords (p, "Spell Chord"); synth (p, "FX Gold Coins"); set (p, "bpm", 110); } },
        { "Dungeon FX - Chest Open", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 5); arp (p, "Chest Opening"); chords (p, "Spell Chord"); synth (p, "FX Chest Open"); set (p, "bpm", 100); } },
        { "Dungeon FX - Gem Sparkle", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 9); arp (p, "Gem Twinkle"); set (p, PID::sec (ArpSection, "octave"), 1);
            chords (p, "Spell Chord"); synth (p, "FX Gem Sparkle"); set (p, "bpm", 96); } },
        { "Dungeon FX - Key Pickup", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 0); arp (p, "Key Pickup"); chords (p, "Spell Chord"); synth (p, "FX Key Pickup"); set (p, "bpm", 120); } },
        { "Dungeon FX - Trap Trigger", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 1); arpSteps (p, Rate::Eighth, "0 . . . 0 . 3 ."); chords (p, "Curse Chord"); synth (p, "FX Trap Trigger"); set (p, "bpm", 100); } },
        { "Dungeon FX - Stone Door", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 0); set (p, PID::sec (ArpSection, "enabled"), 0); chords (p, "Curse Chord");
            set (p, PID::sec (ChordSection, "octave"), -2); synth (p, "FX Stone Door"); set (p, "bpm", 60); } },
        { "Dungeon FX - Lever Clank", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); arpSteps (p, Rate::Eighth, "3 5 3 5 3 5 3 5"); chords (p, "Curse Chord"); synth (p, "FX Lever Clank"); set (p, "bpm", 90); } },
        { "Dungeon FX - Potion Bubble", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); arp (p, "Echoing Drips"); set (p, PID::sec (ArpSection, "octave"), 1);
            chords (p, "Spell Chord"); synth (p, "FX Potion Bubble"); set (p, "bpm", 100); } },
        { "Dungeon FX - Torch Flicker", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); arp (p, "Torch Flicker"); chords (p, "Curse Chord"); synth (p, "FX Torch Flicker"); set (p, "bpm", 80); } },
        { "Dungeon FX - Water Drip", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); arp (p, "Echoing Drips"); chords (p, "Spell Chord"); synth (p, "FX Water Drip"); set (p, "bpm", 70); } },
        { "Dungeon FX - Secret Revealed", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 0); arp (p, "Secret Found"); chords (p, "Spell Chord"); synth (p, "FX Secret Revealed"); set (p, "bpm", 100); } },
        { "Dungeon FX - Mimic Bite", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 1); arp (p, "Shield Bash"); set (p, PID::sec (ArpSection, "octave"), -1);
            chords (p, "Curse Chord"); synth (p, "FX Mimic Bite"); set (p, "bpm", 110); } },
        { "Dungeon FX - Footstep Echo", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); arpSteps (p, Rate::Eighth, "3 5 3 5 3 5 3 5"); set (p, PID::sec (ArpSection, "octave"), -1);
            chords (p, "Curse Chord"); synth (p, "FX Footstep Echo"); set (p, "bpm", 72); } },
        { "Spell FX - Lightning Bolt", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); arp (p, "Lightning Bolt"); chords (p, "Spell Chord"); synth (p, "FX Lightning Bolt"); set (p, "bpm", 100); } },
        { "Spell FX - Arcane Missiles", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 9); arp (p, "Arcane Missiles"); chords (p, "Spell Chord"); synth (p, "FX Arcane Missile"); set (p, "bpm", 120); } },
        { "Spell FX - Shield Up", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 7); arp (p, "Shield Spell"); chords (p, "Spell Chord"); synth (p, "FX Shield Up"); set (p, "bpm", 96); } },
        { "Spell FX - Holy Smite", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 0); arp (p, "Holy Smite"); chords (p, "Spell Chord"); synth (p, "FX Holy Smite"); set (p, "bpm", 90); } },
        { "Spell FX - Dark Portal", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 1); arp (p, "Dark Portal"); chords (p, "Curse Chord"); synth (p, "FX Dark Portal"); set (p, "bpm", 84); } },
        { "Spell FX - Mana Restore", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 5); arp (p, "Mana Surge"); chords (p, "Spell Chord"); synth (p, "FX Mana Restore"); set (p, "bpm", 96); } },
        { "Spell FX - Critical Hit", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); arp (p, "Critical Hit"); chords (p, "Spell Chord"); synth (p, "FX Critical Hit"); set (p, "bpm", 120); } },
        { "Spell FX - Freeze", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 11); arp (p, "Frost Shards"); chords (p, "Spell Chord"); synth (p, "FX Freeze Spell"); set (p, "bpm", 92); } },
        { "Spell FX - Teleport Out", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); arp (p, "Portal Spiral"); chords (p, "Portal Opens"); synth (p, "FX Teleport Out"); set (p, "bpm", 100); } },
        { "Spell FX - Buff Aura", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 7); arp (p, "Healing Cascade"); chords (p, "Spell Chord"); synth (p, "FX Buff Aura"); set (p, "bpm", 90); } },
        { "Spell FX - Sword Slash", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); arp (p, "Clashing Blades"); chords (p, "Curse Chord"); synth (p, "FX Sword Slash"); set (p, "bpm", 130); } },
        { "Spell FX - Fire Roar", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); arp (p, "Fire Burst"); set (p, PID::sec (ArpSection, "octave"), -1);
            chords (p, "Curse Chord"); synth (p, "FX Fire Spell Roar"); set (p, "bpm", 96); } },
        // ================= dungeon ambience (pads; press PLAY and leave it running)
        { "Ambient - Dungeon Depths", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); set (p, PID::sec (ArpSection, "enabled"), 0); chords (p, "Endless Corridors");
            bass (p, "Abyss Rumble"); synth (p, "Dungeon Depths"); snd (p, BassSection, "Abyssal Rumble"); set (p, "bpm", 56); } },
        { "Ambient - Crypt Wind", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 1); arp (p, "Cavern Wind", 2); chords (p, "Catacomb Echoes");
            synth (p, "Crypt Wind"); snd (p, ChordSection, "Catacomb Drone"); set (p, "bpm", 58); } },
        { "Ambient - Haunted Halls", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 6); arp (p, "Haunted Halls", 2); chords (p, "Haunted Halls");
            synth (p, "Bone Chimes"); snd (p, ChordSection, "Haunted Halls"); set (p, "bpm", 60); } },
        { "Ambient - Undead Choir", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); set (p, PID::sec (ArpSection, "enabled"), 0); chords (p, "Restless Dead");
            bass (p, "Whole-Note Roots"); synth (p, "Undead Choir"); snd (p, BassSection, "Low Choir Bass"); set (p, "bpm", 54); } },
        { "Ambient - Lich Throne", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 1); arp (p, "Lich Chimes", 2); chords (p, "Lich's Throne");
            synth (p, "Bone Chimes"); snd (p, ChordSection, "Lich Throne"); set (p, "bpm", 56); } },
        { "Ambient - Ghostly Whispers", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 11); arp (p, "Ghostly Arpeggio", 2); chords (p, "Graveyard Mist");
            synth (p, "Glass Harmonica"); snd (p, ChordSection, "Ghostly Whispers"); set (p, "bpm", 60); } },
        { "Ambient - Cursed Tomb", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 3); set (p, PID::sec (ArpSection, "enabled"), 0); chords (p, "Tomb of Kings");
            bass (p, "Distant Tolling"); synth (p, "Cursed Tomb"); snd (p, BassSection, "Tam-Tam Gong"); set (p, "bpm", 52); } },
        { "Ambient - Spider Den", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 1); arp (p, "Spider Legs"); set (p, PID::sec (ArpSection, "velocity"), 0.5f); chords (p, "Spider Queen");
            synth (p, "FX Spider Skitter"); snd (p, ChordSection, "Spider Den"); set (p, "bpm", 70); } },
        { "Ambient - Dragon Hoard", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 5); arp (p, "Gem Twinkle", 2); chords (p, "Golden Hoard");
            synth (p, "FX Gem Sparkle"); snd (p, ChordSection, "Dragon Hoard Glimmer"); set (p, "bpm", 64); } },
        { "Ambient - Vampire Castle", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 9); set (p, PID::sec (ArpSection, "enabled"), 0); chords (p, "Blood Moon");
            bass (p, "Whole-Note Roots"); synth (p, "Vampire Castle Organ"); snd (p, BassSection, "Low Strings"); set (p, "bpm", 60); } },
        { "Ambient - Underground Lake", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 7); arp (p, "Underground River", 2); chords (p, "Underground Lake");
            synth (p, "FX Water Drip"); snd (p, ChordSection, "Underground Lake"); set (p, "bpm", 62); } },
        { "Ambient - Goblin Warrens", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); arp (p, "Goblin Chatter"); set (p, PID::sec (ArpSection, "velocity"), 0.5f); chords (p, "Troll Cave");
            synth (p, "Goblin Warrens"); set (p, "bpm", 72); } },
        { "Ambient - Forgotten Shrine", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); arp (p, "Forgotten Shrine", 2); chords (p, "Forgotten Shrine");
            synth (p, "Celesta"); snd (p, ChordSection, "Forgotten Shrine"); set (p, "bpm", 58); } },
        { "Ambient - Torchlit Corridor", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); arp (p, "Torch Flicker", 2); chords (p, "Echoing Depths");
            synth (p, "FX Torch Flicker"); snd (p, ChordSection, "Torchlit Corridor"); set (p, "bpm", 60); } },
        { "Ambient - Abyss", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 0); set (p, PID::sec (ArpSection, "enabled"), 0); chords (p, "Abyss Gaze");
            set (p, PID::sec (ChordSection, "octave"), -1); bass (p, "Abyss Rumble"); synth (p, "Abyssal Rumble"); set (p, "bpm", 50); } },
        // ---- v5 factory presets ----
        { "Band - Paladin's Vow", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); mel (p, "Paladin's Vow"); arp (p, "Harp Moonlight"); chords (p, "Oath of the Paladin");
            bass (p, "Royal Steps"); band (p, "Heroic Lead", "Concert Harp", "Hall Strings Soft", "Tuba Section"); set (p, "bpm", 96); } },
        { "Band - Wings of Valor", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 7); mel (p, "Wings of Valor"); arp (p, "Pulsing Eighths"); chords (p, "Sunrise Over the Keep");
            bass (p, "Grand Stairs"); band (p, "Horn Section Warm", "Spiccato Strings", "String Ensemble", "Cello & Bass Section"); set (p, "bpm", 112); } },
        { "Band - The Chosen One", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 9); mel (p, "The Chosen One"); arp (p, "Starlight Weave"); chords (p, "Last Stand Triumph");
            bass (p, "Root Swell"); band (p, "Solo Cello Expressive", "Crystal Chimes", "Hall Strings Soft", "Low Strings"); set (p, "bpm", 84); } },
        { "Band - Inn by the River", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 7); mel (p, "Inn by the River"); arp (p, "Troubadour Picking"); chords (p, "Hearth and Home");
            bass (p, "Folk Two-Step"); band (p, "Bard's Fiddle", "Elven Lute", "Hurdy-Gurdy Drone", "Contrabass Pizzicato"); set (p, "bpm", 104); } },
        { "Band - Barrel Dance", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); mel (p, "Barrel Dance"); arp (p, "Saltarello Hop"); chords (p, "Jester's Round");
            bass (p, "Country Lane"); band (p, "Tin Whistle", "Kantele", "Bard's Mandolin", "Contrabass Pizzicato"); set (p, "bpm", 132); } },
        { "Band - Silverwood", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); mel (p, "Silverwood"); arp (p, "Moonwell"); chords (p, "Silver Leaves");
            bass (p, "Fifth Below Pedal"); band (p, "Elven Flute", "Concert Harp", "Aurora Veil", "Harp Bass"); set (p, "bpm", 76); } },
        { "Band - Sea Shanty Crew", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); mel (p, "Sea Shanty Chorus"); arp (p, "Sails at Dawn"); chords (p, "Sky Pirates");
            bass (p, "Dotted March"); band (p, "Bard's Fiddle", "Lute", "Hurdy-Gurdy", "Tuba"); set (p, "bpm", 116); } },
        { "Royal - Coronation Trumpets", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 10); mel (p, "Coronation Trumpets"); arp (p, "Herald's Call"); chords (p, "Crown Jewels");
            bass (p, "Royal Steps"); band (p, "Victory Brass", "Royal Trumpets", "Coronation Organ", "Tuba Section"); set (p, "bpm", 92); } },
        { "Royal - Throne Room Waltz", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 5); mel (p, "Royal Procession"); arp (p, "Throne Room Waltz"); chords (p, "The Regent's Council");
            bass (p, "Minuet Bass"); band (p, "Violins Legato", "Court Harpsichord Duo", "Court Strings", "Cello & Bass Section"); set (p, "bpm", 120); } },
        { "Royal - Hunting Party", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); mel (p, "Herald of the Crown"); arp (p, "Queen's Garden"); chords (p, "Royal Hunting Party");
            bass (p, "Galliard Leap"); band (p, "Knight's Horn", "Lute", "Court Strings", "Low Strings"); set (p, "bpm", 108); } },
        { "Battle - Rally the Troops", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); mel (p, "Rally the Troops"); arp (p, "Cavalry Charge"); chords (p, "Charge of the Knights");
            bass (p, "Thundering Hooves"); band (p, "Victory Brass", "Spiccato Strings", "Battle Choir", "Low Brass"); set (p, "bpm", 140); } },
        { "Battle - Steel and Thunder", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); mel (p, "Blades Drawn"); arp (p, "Steel Clash Ostinato"); chords (p, "Steel and Thunder");
            bass (p, "Steel Pulse"); band (p, "War Horns", "Spiccato Strings", "Epic Brass Stabs", "Cello & Bass Section"); set (p, "bpm", 150); } },
        { "Battle - Final Boss", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 1); mel (p, "War Cry"); arp (p, "Final Boss Run"); chords (p, "The Dark Lord Rises");
            bass (p, "Boss Phase Two"); band (p, "Heroic Lead", "Tremolo Strings", "Battle Choir", "Tuba Section"); set (p, "bpm", 160); } },
        { "Drums - Legion March", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); set (p, PID::sec (MelodySection, "enabled"), 0); set (p, PID::sec (ArpSection, "enabled"), 0); chords (p, "Siege of the Citadel");
            drums (p, "Doom Drums", "Medieval War Drums"); band (p, "Solo Horn Call", "Frame Drum Deep", "Low Brass", "Medieval War Drum"); set (p, "bpm", 100); } },
        { "Drums - Orc War Band", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 0); set (p, PID::sec (MelodySection, "enabled"), 0); set (p, PID::sec (ArpSection, "enabled"), 0); chords (p, "Ambush in the Pass");
            drums (p, "Ritual War Drums", "Orchestral Battle Kit"); band (p, "War Horns", "War Toms", "Anvil Forge Hit", "Big Bass Drum"); set (p, "bpm", 126); } },
        { "Percussion - Frame Drum Dance", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); mel (p, "Shepherd's Pipe"); set (p, PID::sec (ArpSection, "enabled"), 0); chords (p, "Sultan's Courtyard");
            drums (p, "Hand Drum Groove", "Medieval Folk Kit"); band (p, "Shepherd's Pipe", "Frame Drum Deep", "Tambourine", "Bodhran"); set (p, "bpm", 118); } },
        { "Dungeon - Labyrinth Depths", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); mel (p, "Labyrinth Turn"); arp (p, "Torch-Lit Stair"); chords (p, "Forgotten Catacomb");
            bass (p, "Crawling Dread"); band (p, "Bassoon Reedy", "Pizzicato", "Torchlit Corridors", "Contrabass Pizzicato"); set (p, "bpm", 80); } },
        { "Undead - Lich's Phylactery", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 1); mel (p, "Necromancer's Litany"); arp (p, "Crypt Lantern"); chords (p, "Lich's Phylactery");
            bass (p, "Deep Below"); band (p, "Monks Low Chant", "Bone Chimes", "Undead Choir", "Sub Drone Bass"); set (p, "bpm", 66); } },
        { "Undead - Graveyard Waltz", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 9); mel (p, "Graveyard Waltz"); arp (p, "Rattling Bones"); chords (p, "Skeleton Legion");
            bass (p, "Zombie Shuffle"); band (p, "Glass Harmonica", "Marimba", "Vampire Castle Organ", "Contrabass Pizzicato"); set (p, "bpm", 96); } },
        { "Monster - Spider Queen", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 3); mel (p, "Spider Queen"); arp (p, "Creeping Shadow"); chords (p, "Wyvern Nest");
            bass (p, "Lurking Horror"); band (p, "Solo Violin", "Pizzicato", "Spider Den", "Low Strings"); set (p, "bpm", 88); } },
        { "Monster - Troll Bridge Crossing", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 0); mel (p, "Ogre Stomp"); arp (p, "Beast Awakens"); chords (p, "Troll Bridge");
            bass (p, "Giant's Footfall"); band (p, "Bassoon Reedy", "War Toms", "Low Brass", "Tuba Section"); set (p, "bpm", 84); } },
        { "Treasure - Level Up", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 0); mel (p, "Level Up"); arp (p, "Chest Opens"); chords (p, "Gleaming Hoard");
            bass (p, "Root Swell"); band (p, "Victory Brass", "Crystal Chimes", "String Ensemble", "Cello & Bass Section"); set (p, "bpm", 120); } },
        { "Treasure - Hall of Riches", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 5); mel (p, "Hall of Riches"); arp (p, "Gold Coins"); chords (p, "Secret Vault");
            bass (p, "Octave Drone"); band (p, "Celesta", "Glockenspiel", "Dragon Hoard Glimmer", "Harp Bass"); set (p, "bpm", 100); } },
        { "Cutscene - The Prophecy", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); mel (p, "The Prophecy"); arp (p, "Slow Revelation", 2); chords (p, "Prophecy Revealed");
            bass (p, "Slow Tide"); band (p, "Boy Soprano", "Concert Harp", "Velvet Twilight Pad", "Low Choir Bass"); set (p, "bpm", 64); } },
        { "Cutscene - Farewell at the Docks", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 7); mel (p, "Reunion"); arp (p, "Memories", 2); chords (p, "Farewell at the Docks");
            bass (p, "Heartbeat Bass"); band (p, "Solo Cello Expressive", "Music Box", "Hall Strings Soft", "Low Strings"); set (p, "bpm", 70); } },
        { "Ambient - Echoing Abyss", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 1); set (p, PID::sec (MelodySection, "enabled"), 0); arp (p, "Dripping Cave", 2); chords (p, "Echoing Abyss");
            bass (p, "Distant Thunder"); band (p, "Ghostly Whispers", "FX Water Drip", "Aurora Veil", "Sub Drone Bass"); set (p, "bpm", 56); } },
        { "Magic FX - Healing Glow", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); set (p, PID::sec (MelodySection, "enabled"), 0); arp (p, "Mana Fountain"); chords (p, "Floating Islands");
            set (p, PID::sec (BassSection, "enabled"), 0); synth (p, "FX Healing Glow"); snd (p, ChordSection, "Celestial Choir Pad"); set (p, "bpm", 90); } },
        { "Dungeon FX - Secret Passage", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); set (p, PID::sec (MelodySection, "enabled"), 0); arp (p, "Far-Off Chains", 2); chords (p, "Hidden Rune Door");
            set (p, PID::sec (BassSection, "enabled"), 0); synth (p, "FX Secret Passage"); snd (p, ChordSection, "Catacomb Drone"); set (p, "bpm", 70); } },

        // ---- v6: full orchestra with Pads and Drums, evolving patterns, real-player behaviour
        { "Orchestra - Kingdom Rises", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); mel (p, "Herald of the Crown"); arp (p, "Queen's Garden"); chords (p, "Crown Jewels");
            bass (p, "Royal Steps"); band (p, "Knight's Horn", "Concert Harp", "Court Strings", "Cello & Bass Section");
            counter (p, "Court Cello Line", "Hall Strings Soft"); drums (p, "Royal Snare March", "Marching Army Kit");
            set (p, "thru", 0); evolve (p, MelodySection, 3, true, Behavior::Brass); evolve (p, ArpSection, 2, false);
            evolve (p, CounterSection, 1, false, Behavior::Strings); evolve (p, DrumsSection, 2, true, Behavior::Percussion);
            evolve (p, BassSection, 1, true, Behavior::Strings); set (p, "bpm", 100); } },
        { "Orchestra - Battle at the Gates", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); mel (p, "Blades Drawn"); arp (p, "Steel Clash Ostinato"); chords (p, "Steel and Thunder");
            bass (p, "Steel Pulse"); band (p, "War Horns", "Spiccato Strings", "Epic Brass Stabs", "Cello & Bass Section");
            counter (p, "Charging Cellos", "Battle Choir"); drums (p, "Battle Drive", "Orchestral Battle Kit");
            set (p, "thru", 0); evolve (p, MelodySection, 4, true, Behavior::Brass); evolve (p, ArpSection, 1, true, Behavior::Strings);
            evolve (p, CounterSection, 2, false); evolve (p, DrumsSection, 3, true, Behavior::Percussion); set (p, "bpm", 148); } },
        { "Orchestra - Timpani Siege", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 9); mel (p, "War Cry"); set (p, PID::sec (ArpSection, "enabled"), 0); chords (p, "Siege of the Citadel");
            band (p, "War Horns", "Spiccato Strings", "Low Brass", "Medieval War Drum");
            counter (p, "War Choir Counter", "Battle Choir"); drums (p, "Timpani Thunder", "Medieval War Drums");
            set (p, "thru", 0); evolve (p, MelodySection, 2, true, Behavior::Brass); evolve (p, DrumsSection, 4, false, Behavior::Percussion);
            set (p, "bpm", 120); } },
        { "Orchestra - Tavern Night", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); mel (p, "Barrel Dance"); arp (p, "Saltarello Hop"); chords (p, "Jester's Round");
            bass (p, "Country Lane"); band (p, "Tin Whistle", "Kantele", "Bard's Mandolin", "Contrabass Pizzicato");
            set (p, PID::sec (ChordSection, "enabled"), 0); counter (p, "Fiddle Harmony", "Hurdy-Gurdy"); drums (p, "Bodhran Reel", "Medieval Folk Kit");
            set (p, "thru", (float) (int) Thru::Counter); evolve (p, MelodySection, 2, true, Behavior::Woodwinds);
            evolve (p, DrumsSection, 1, true, Behavior::Percussion); set (p, "bpm", 132); } },
        { "Orchestra - Dungeon Depths", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); mel (p, "Labyrinth Turn"); arp (p, "Torch-Lit Stair"); chords (p, "Forgotten Catacomb");
            bass (p, "Crawling Dread"); band (p, "Bassoon Reedy", "Pizzicato", "Torchlit Corridors", "Contrabass Pizzicato");
            counter (p, "Creeping Cellos", "Catacomb Drone"); drums (p, "Dungeon Heartbeat", "Dungeon Percussion");
            set (p, "thru", 0); evolve (p, MelodySection, 3, true, Behavior::Woodwinds); evolve (p, ArpSection, 2, true, Behavior::Strings);
            evolve (p, DrumsSection, 1, true, Behavior::Percussion); set (p, "bpm", 80); } },
        { "Orchestra - Undead Procession", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 1); mel (p, "Necromancer's Litany"); arp (p, "Crypt Lantern"); chords (p, "Lich's Phylactery");
            bass (p, "Deep Below"); band (p, "Monks Low Chant", "Bone Chimes", "Undead Choir", "Sub Drone Bass");
            counter (p, "Necromancer's Chant", "Undead Choir"); drums (p, "Crypt Ritual", "Dungeon Percussion");
            set (p, "thru", 0); evolve (p, MelodySection, 2, true); evolve (p, DrumsSection, 2, true, Behavior::Percussion); set (p, "bpm", 66); } },
        { "Orchestra - Airship Voyage", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); mel (p, "Sea Shanty Chorus"); arp (p, "Sails at Dawn"); chords (p, "Sky Pirates");
            bass (p, "Dotted March"); band (p, "Bard's Fiddle", "Lute", "Hurdy-Gurdy", "Tuba");
            counter (p, "Sky Ship Descant", "String Ensemble"); drums (p, "Airship Deck", "Medieval Folk Kit");
            set (p, "thru", 0); evolve (p, MelodySection, 4, false, Behavior::Strings); evolve (p, ArpSection, 1, true);
            evolve (p, BassSection, 2, false, Behavior::Brass); evolve (p, DrumsSection, 2, true, Behavior::Percussion); set (p, "bpm", 116); } },
        { "Orchestra - Final Boss", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 1); mel (p, "War Cry"); arp (p, "Final Boss Run"); chords (p, "The Dark Lord Rises");
            bass (p, "Boss Phase Two"); band (p, "Heroic Lead", "Tremolo Strings", "Battle Choir", "Tuba Section");
            counter (p, "Horns Against", "Low Brass"); drums (p, "Boss Battle", "Orchestral Battle Kit");
            set (p, "thru", 0); evolve (p, MelodySection, 4, true, Behavior::Brass); evolve (p, ArpSection, 3, false, Behavior::Strings);
            evolve (p, CounterSection, 1, false, Behavior::Brass); evolve (p, DrumsSection, 4, true, Behavior::Percussion); set (p, "bpm", 160); } },
        { "Orchestra - Prophecy Cutscene", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); mel (p, "The Prophecy"); arp (p, "Slow Revelation", 2); chords (p, "Prophecy Revealed");
            bass (p, "Slow Tide"); band (p, "Boy Soprano", "Concert Harp", "Velvet Twilight Pad", "Low Choir Bass");
            counter (p, "Slow Answer", "Celestial Choir Pad"); drums (p, "Cinematic Build", "Medieval War Drums");
            set (p, "thru", 0); evolve (p, MelodySection, 2, true, Behavior::Strings); evolve (p, CounterSection, 1, true, Behavior::Strings);
            evolve (p, DrumsSection, 1, false, Behavior::Percussion); set (p, "bpm", 64); } },
        { "Orchestra - Overworld Journey", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 7); mel (p, "Silverwood"); arp (p, "Overworld"); chords (p, "World Map");
            bass (p, "Folk Two-Step"); band (p, "Elven Flute", "Elven Lute", "String Ensemble", "Contrabass Pizzicato");
            counter (p, "Overworld Answer", "Hall Strings Soft"); drums (p, "Overworld Groove", "Orchestral Battle Kit");
            set (p, "thru", 0); evolve (p, MelodySection, 4, true, Behavior::Woodwinds); evolve (p, ArpSection, 2, true);
            evolve (p, CounterSection, 1, false, Behavior::Strings); evolve (p, DrumsSection, 2, true, Behavior::Percussion); set (p, "bpm", 108); } },
        { "Orchestra - Chords Thru Everything", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 5); mel (p, "Royal Procession"); arp (p, "Throne Room Waltz"); chords (p, "The Regent's Council");
            bass (p, "Minuet Bass"); band (p, "Violins Legato", "Court Harpsichord Duo", "Court Strings", "Cello & Bass Section");
            counter (p, "Queen's Viola", "Hall Strings Soft"); drums (p, "Coronation Timpani", "Marching Army Kit");
            set (p, "thru", (float) (int) Thru::All); evolve (p, MelodySection, 2, true, Behavior::Strings);
            evolve (p, BassSection, 1, false, Behavior::Strings); evolve (p, DrumsSection, 1, true, Behavior::Percussion); set (p, "bpm", 120); } },
        { "Orchestra - Follow the Drums", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 0); set (p, PID::sec (MelodySection, "enabled"), 0); set (p, PID::sec (ArpSection, "enabled"), 0); chords (p, "Ambush in the Pass");
            band (p, "War Horns", "Spiccato Strings", "Epic Brass Stabs", "Low Brass");
            counter (p, "Low Strings Ostinato", "Battle Choir"); drums (p, "Orc War Band", "Medieval War Drums");
            set (p, "thru", 0); set (p, "followSrc", 6); set (p, "followMode", (float) (int) FollowMode::Rhythm);
            evolve (p, DrumsSection, 2, true, Behavior::Percussion); set (p, "bpm", 126); } },
        { "Orchestra - Follow the Melody", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 9); mel (p, "Graveyard Waltz"); arp (p, "Rattling Bones"); chords (p, "Skeleton Legion");
            bass (p, "Zombie Shuffle"); band (p, "Glass Harmonica", "Marimba", "Vampire Castle Organ", "Contrabass Pizzicato");
            counter (p, "Chromatic Shadow", "Vampire Castle Organ"); drums (p, "Skeleton Clatter", "Dungeon Percussion");
            set (p, "thru", 0); set (p, "followSrc", 1); set (p, "followMode", (float) (int) FollowMode::Both);
            evolve (p, MelodySection, 3, true); set (p, "bpm", 96); } },
        // ================= v7: Counter melodies, chord styles, Thru / Follow between any sections, octave
        { "Ensemble - Hero's Duet", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); mel (p, "Hero's Call"); arp (p, "Lute Fingerpicking"); chords (p, "Hero's Dawn");
            bass (p, "Root & Fifth Halves"); band (p, "Royal Trumpets", "Concert Harp", "String Ensemble", "Cello & Bass Section");
            counter (p, "Rising Answer", "French Horns"); drums (p, "Overworld Groove", "Orchestral Battle Kit");
            set (p, "thru", 0); set (p, "chordStyle", (float) (int) ChordStyle::Pad);
            evolve (p, MelodySection, 2, true, Behavior::Brass); evolve (p, CounterSection, 2, true, Behavior::Brass);
            evolve (p, BassSection, 1, false, Behavior::Bass); evolve (p, DrumsSection, 1, true, Behavior::Percussion); set (p, "bpm", 104); } },
        { "Ensemble - Knight's Descant", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 7); mel (p, "Knight's Oath"); arp (p, "Overworld"); chords (p, "Imperial Anthem");
            bass (p, "Dotted March"); band (p, "Violins Legato", "Pizzicato", "Court Strings", "Tuba Section");
            counter (p, "Knightly Descant", "Elven Flute"); drums (p, "Royal Snare March", "Marching Army Kit");
            set (p, "thru", 0); set (p, "chordStyle", (float) (int) ChordStyle::Pad);
            evolve (p, MelodySection, 3, true, Behavior::Strings); evolve (p, CounterSection, 3, true, Behavior::Woodwinds);
            evolve (p, DrumsSection, 2, true, Behavior::Percussion); set (p, "bpm", 112); } },
        { "Ensemble - Melody Thru Arp", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 9); mel (p, "Starfall Song"); arp (p, "Harp Glissando Up"); chords (p, "Prophecy Revealed");
            bass (p, "Slow Tide"); band (p, "Elven Flute", "Concert Harp", "Velvet Twilight Pad", "Low Choir Bass");
            set (p, "thruSrc", 1); set (p, "thru", (float) (int) Thru::Arp); set (p, "chordStyle", (float) (int) ChordStyle::Pad);
            evolve (p, ArpSection, 1, true); set (p, "bpm", 84); } },
        { "Ensemble - Chords Harmonize the Melody", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 0); mel (p, "Royal Entrance"); arp (p, "Throne Room Waltz"); chords (p, "Hero's Dawn");
            bass (p, "Minuet Bass"); band (p, "Herald Brass Section", "Court Harpsichord Duo", "Court Strings", "Cello & Bass Section");
            counter (p, "Court Cello Line", "Hall Strings Soft");
            set (p, "thruSrc", 1); set (p, "thru", (float) (int) Thru::Chord); set (p, PID::sec (MelodySection, "enabled"), 1);
            set (p, "thruSrc", 1); evolve (p, ChordSection, 1, true); set (p, "bpm", 96); } },
        { "Ensemble - Counter Thru Bass", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); mel (p, "Dragon Slayer"); arp (p, "Warhorse Charge"); chords (p, "Cavalry Charge");
            bass (p, "Battle Ostinato"); band (p, "Heroic Strings Octaves", "Spiccato Strings", "Battle Choir", "Low Brass");
            counter (p, "Charging Cellos", "Low Strings"); drums (p, "Battle Drive", "Orchestral Battle Kit");
            set (p, "thruSrc", 4); set (p, "thru", (float) (int) Thru::Bass);
            evolve (p, BassSection, 2, true, Behavior::Bass); evolve (p, DrumsSection, 2, true, Behavior::Percussion); set (p, "bpm", 150); } },
        { "Ensemble - Melody Follows the Chords", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 5); mel (p, "Legend Begins"); arp (p, "Lute Fingerpicking"); chords (p, "World Map");
            bass (p, "Folk Two-Step"); band (p, "Solo Horn Call", "Elven Lute", "String Ensemble", "Contrabass Pizzicato");
            counter (p, "Glade Echo", "Elven Flute");
            set (p, "thru", 0); set (p, "followTgt", 1); set (p, "followSrc", 3); set (p, "followMode", (float) (int) FollowMode::Both);
            evolve (p, CounterSection, 1, true, Behavior::Woodwinds); set (p, "bpm", 100); } },
        { "Ensemble - Bass Follows the Drums", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); mel (p, "War Horn"); arp (p, "Final Boss Run"); chords (p, "Siege of the Fortress");
            bass (p, "Octave Hammer"); band (p, "War Horns", "Spiccato Strings", "Epic Brass Stabs", "Tuba Section");
            drums (p, "Field Drum Muster", "Medieval War Drums");
            set (p, "thru", 0); set (p, "followTgt", 4); set (p, "followSrc", 6); set (p, "followMode", (float) (int) FollowMode::Rhythm);
            set (p, "chordStyle", (float) (int) ChordStyle::Power);
            evolve (p, BassSection, 1, false, Behavior::Bass); evolve (p, DrumsSection, 3, true, Behavior::Percussion); set (p, "bpm", 132); } },
        { "Ensemble - Low Octave Siege", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 1); mel (p, "Boss Theme"); arp (p, "Boss Ostinato"); chords (p, "Final Battle");
            bass (p, "Boss Riff"); band (p, "Heroic Lead", "Tremolo Strings", "Battle Choir", "Low Brass");
            counter (p, "Horn Stabs Against", "French Horns"); drums (p, "Charge Drums", "Marching Army Kit");
            set (p, "thru", 0); set (p, "gOctave", -1); set (p, "chordStyle", (float) (int) ChordStyle::Power);
            evolve (p, MelodySection, 4, true, Behavior::Brass); evolve (p, CounterSection, 2, true, Behavior::Brass);
            evolve (p, BassSection, 2, false, Behavior::Bass); evolve (p, DrumsSection, 4, true, Behavior::Percussion); set (p, "bpm", 156); } },
        { "Ensemble - High Fairy Court", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); mel (p, "Moonlit Grove Song"); arp (p, "Overworld"); chords (p, "Shire Morning");
            band (p, "Elven Flute", "Glass Harmonica", "Celestial Choir Pad", "Contrabass Pizzicato");
            counter (p, "Silver Flute Answer", "Concert Harp");
            set (p, "thru", 0); set (p, "gOctave", 1); set (p, "chordStyle", (float) (int) ChordStyle::TopNote);
            evolve (p, MelodySection, 2, true, Behavior::Woodwinds); evolve (p, CounterSection, 2, true); set (p, "bpm", 92); } },
        { "Ensemble - Tavern Fiddles", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 7); mel (p, "Barrel Dance"); arp (p, "Jig"); chords (p, "Tavern Round", "Ostinato Pulse");
            bass (p, "Folk Two-Step"); band (p, "Bard's Fiddle", "Lute", "Hurdy-Gurdy", "Contrabass Pizzicato");
            counter (p, "Fiddle Harmony", "Bard's Fiddle"); drums (p, "Tambourine Jig", "Medieval Folk Kit");
            set (p, "thru", 0); set (p, "chordStyle", (float) (int) ChordStyle::Root);
            evolve (p, MelodySection, 2, true); evolve (p, CounterSection, 2, true, Behavior::Strings);
            evolve (p, DrumsSection, 1, true, Behavior::Percussion); set (p, "bpm", 140); } },
        { "Ensemble - Crypt Canon", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 1); mel (p, "Necromancer's Litany"); arp (p, "Crypt Lantern"); chords (p, "Lich's Phylactery");
            bass (p, "Deep Below"); band (p, "Monks Low Chant", "Bone Chimes", "Undead Choir", "Sub Drone Bass");
            counter (p, "Creeping Cellos", "Low Strings"); drums (p, "Dungeon Heartbeat", "Dungeon Percussion");
            set (p, "thru", 0); set (p, "chordStyle", (float) (int) ChordStyle::Fifth);
            evolve (p, MelodySection, 3, true); evolve (p, CounterSection, 3, true, Behavior::Strings);
            evolve (p, DrumsSection, 1, true, Behavior::Percussion); set (p, "bpm", 70); } },
        { "Ensemble - All Thru the Arp", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 9); mel (p, "Silverwood"); arp (p, "Sails at Dawn"); chords (p, "Sky Pirates");
            bass (p, "Dotted March"); band (p, "Bard's Fiddle", "Concert Harp", "Hurdy-Gurdy", "Tuba");
            counter (p, "Sky Ship Descant", "String Ensemble"); drums (p, "Airship Deck", "Medieval Folk Kit");
            set (p, "thruSrc", 5); set (p, "thru", (float) (int) Thru::Arp);
            evolve (p, ArpSection, 2, true, Behavior::Strings); evolve (p, DrumsSection, 2, true, Behavior::Percussion); set (p, "bpm", 116); } },
        { "Ensemble - Requiem Pads", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 5); set (p, PID::sec (ArpSection, "enabled"), 0); mel (p, "Starfall Song"); chords (p, "Requiem");
            bass (p, "Slow Tide"); band (p, "Boy Soprano", "Concert Harp", "Cathedral Choir", "Low Choir Bass");
            counter (p, "Weeping Viola", "Hall Strings Soft");
            set (p, "thru", 0); set (p, "chordStyle", (float) (int) ChordStyle::Pad);
            evolve (p, MelodySection, 2, true, Behavior::Strings); evolve (p, CounterSection, 1, true, Behavior::Strings);
            evolve (p, BassSection, 1, false, Behavior::Bass); set (p, "bpm", 60); } },
        { "Ensemble - Cavalry Variations", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); mel (p, "Charge!"); arp (p, "Warhorse Charge"); chords (p, "Cavalry Charge");
            bass (p, "Cavalry"); band (p, "Royal Trumpets", "Spiccato Strings", "Herald Brass Section", "Cello & Bass Section");
            counter (p, "Brass Countertheme", "French Horns"); drums (p, "Battle March Drums", "Marching Army Kit");
            set (p, "thru", 0);
            for (int s : { (int) MelodySection, (int) ArpSection, (int) ChordSection, (int) BassSection, (int) CounterSection, (int) DrumsSection })
                evolve (p, s, 4, true, s == MelodySection || s == CounterSection ? Behavior::Brass : s == BassSection ? Behavior::Bass
                                     : s == DrumsSection ? Behavior::Percussion : Behavior::Strings);
            set (p, "bpm", 160); } },
        { "Ensemble - Victory Power Chords", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 0); mel (p, "Victory Fanfare"); arp (p, "Victory Charge"); chords (p, "Victory at Last");
            bass (p, "Octave Hammer"); band (p, "Royal Trumpets", "Herald Brass Section", "Epic Brass Stabs", "Timpani");
            counter (p, "Victory Descant", "Heroic Strings Octaves"); drums (p, "Battle March Drums", "Orchestral Battle Kit");
            set (p, "thru", 0); set (p, "chordStyle", (float) (int) ChordStyle::Power);
            evolve (p, MelodySection, 2, true, Behavior::Brass); evolve (p, BassSection, 1, true, Behavior::Bass);
            evolve (p, DrumsSection, 2, true, Behavior::Percussion); set (p, "bpm", 126); } },
        { "Ensemble - Desert Answer", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); set (p, "arpMode", 1); mel (p, "Desert Caravan"); arp (p, "Snake Charmer"); chords (p, "Desert Kingdom");
            bass (p, "Folk Two-Step"); band (p, "Oboe", "Lute", "Hurdy-Gurdy", "Contrabass Pizzicato");
            counter (p, "Lute Countersong", "Bassoon Reedy"); drums (p, "Castanet Flourish", "Medieval Folk Kit");
            set (p, "thru", 0); set (p, "chordStyle", (float) (int) ChordStyle::Third);
            evolve (p, MelodySection, 2, true, Behavior::Woodwinds); evolve (p, CounterSection, 2, false, Behavior::Woodwinds);
            evolve (p, DrumsSection, 1, true, Behavior::Percussion); set (p, "bpm", 108); } },
        { "Ensemble - Everyone Follows the Bass", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 9); mel (p, "Graveyard Waltz"); arp (p, "Rattling Bones"); chords (p, "Skeleton Legion");
            bass (p, "Zombie Shuffle"); band (p, "Glass Harmonica", "Marimba", "Vampire Castle Organ", "Contrabass Pizzicato");
            counter (p, "Chromatic Shadow", "Bassoon Reedy"); drums (p, "Skeleton Clatter", "Dungeon Percussion");
            set (p, "thru", 0); set (p, "followTgt", 0); set (p, "followSrc", 4); set (p, "followMode", (float) (int) FollowMode::Harmony);
            evolve (p, BassSection, 2, true, Behavior::Bass); set (p, "bpm", 96); } },
        { "Ensemble - Cello Bass Behavior", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); mel (p, "Legend Begins"); set (p, PID::sec (ArpSection, "enabled"), 0); chords (p, "Hero's Dawn");
            band (p, "Violins Legato", "Concert Harp", "Court Strings", "Cello & Bass Section");
            counter (p, "Low Strings Ostinato", "Cello & Bass Section");
            set (p, "thru", 0); set (p, "chordStyle", (float) (int) ChordStyle::Pad);
            evolve (p, CounterSection, 2, true, Behavior::Bass); evolve (p, MelodySection, 2, true, Behavior::Strings); set (p, "bpm", 120); } },
        // ===================================================================== v9
        // ---- Rest, respite & fountains: a pad with a simple arpeggio floating above it
        { "Respite - Healing Fountain", [] (ChordpeggioProcessor& p)
          { padArp (p, 7, "Fountain Ripples", "Healing Fountain", "Moon Harp", "Fountain Mist Pad", 72); } },
        { "Respite - Inn at Twilight", [] (ChordpeggioProcessor& p)
          { padArp (p, 2, "Quiet Hearth", "Inn at Twilight", "Elven Lute", "Warm Analog Pad", 76); } },
        { "Respite - Save Crystal", [] (ChordpeggioProcessor& p)
          { padArp (p, 0, "Save Point Glow", "Save Crystal", "Crystal Lyre", "Glass Choir Pad", 70); } },
        { "Respite - Peaceful Weapon Shop", [] (ChordpeggioProcessor& p)
          { padArp (p, 5, "Peaceful Weapon Shop", "Quiet Weapon Shop", "Bard's Lute Bright", "Soft Square Pad", 84);
            bass (p, "Resting Roots"); snd (p, BassSection, "Harp Bass"); } },
        { "Respite - Sanctuary", [] (ChordpeggioProcessor& p)
          { padArp (p, 9, "Sanctuary Steps", "Sanctuary", "Spirit Bells", "Elysian Fields Pad", 66); } },
        { "Respite - Moonlit Campfire", [] (ChordpeggioProcessor& p)
          { padArp (p, 2, "Resting Campfire", "Moonlit Campfire", "Kantele", "Moonlit Saw Pad", 74); } },
        { "Respite - Starlit Rest", [] (ChordpeggioProcessor& p)
          { padArp (p, 4, "Starlit Respite", "Respite in the Glade", "Celesta", "Starfall Pad", 68); } },
        { "Respite - Temple Garden", [] (ChordpeggioProcessor& p)
          { padArp (p, 7, "Healing Spring", "Temple Garden", "Rune Kalimba", "Dreamweaver Pad", 64); } },
        { "Respite - Moonlit Pond", [] (ChordpeggioProcessor& p)
          { padArp (p, 11, "Moonlit Pond", "Moon Elf Sanctum", "Moon Harp", "PWM Dusk Pad", 70); } },
        { "Respite - Wishing Well", [] (ChordpeggioProcessor& p)
          { padArp (p, 3, "Wishing Well", "Healing Fountain", "Spirit Bells", "Shimmer Pad", 72);
            counter (p, "Fountain Echo", "Faerie Ocarina"); set (p, "thru", 0); } },
        { "Respite - Gentle Waters", [] (ChordpeggioProcessor& p)
          { padArp (p, 5, "Gentle Waters", "Inn at Twilight", "Fairy Dulcimer", "Sunbeam Pad", 78);
            mel (p, "Fountain of Renewal"); snd (p, MelodySection, "Elven Alto Flute"); set (p, "thru", 0);
            evolve (p, ArpSection, 2, true); order (p, ArpSection, "1 1 2 1"); } },
        { "Respite - Innkeeper's Lullaby", [] (ChordpeggioProcessor& p)
          { padArp (p, 7, "Quiet Hearth", "Inn at Twilight", "Concert Harp", "Hall Strings Soft", 70);
            mel (p, "Innkeeper's Lullaby"); snd (p, MelodySection, "Faerie Ocarina"); bass (p, "Soft Root Fifth"); snd (p, BassSection, "Harp Bass");
            set (p, "thru", 0); } },
        // ---- Monster intros
        { "Monster Intro - Lizardmen Ambush", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); mel (p, "Lizardman Warcry"); arp (p, "Lizardmen Ambush"); chords (p, "Lizardmen Swamp");
            bass (p, "Swamp Creep"); band (p, "Dwarven Horn", "Spiccato Strings", "Low Strings Ominous", "Cello & Bass Section");
            drums (p, "Lizardmen Drums", "Medieval War Drums"); set (p, "thru", 0);
            evolve (p, MelodySection, 2, true, Behavior::Brass); order (p, MelodySection, "1 2 1 2"); set (p, "bpm", 138); } },
        { "Monster Intro - Golem Awakens", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 9); mel (p, "The Golem Rises"); arp (p, "Golem Awakens", 2); chords (p, "Stone Golem");
            bass (p, "Golem Steps"); band (p, "Imperial Trombones", "Titan Hammer Harp", "Dark Matter Pad", "Tuba Section");
            drums (p, "Golem Footfalls", "Dungeon Percussion"); set (p, "thru", 0); set (p, "chordStyle", (float) (int) ChordStyle::Power);
            set (p, "bpm", 84); } },
        { "Monster Intro - Werewolf Moonrise", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); mel (p, "Howl at the Moon"); arp (p, "Werewolf Moonrise"); chords (p, "Werewolf Hunt");
            bass (p, "Werewolf Chase Bass"); band (p, "Wyrm Cello", "Spiccato Strings", "Tremolo Strings", "Cello & Bass Section");
            drums (p, "Werewolf Pounce", "Orchestral Battle Kit"); set (p, "thru", 0);
            evolve (p, ArpSection, 2, true, Behavior::Strings); order (p, ArpSection, "1 2 1 3"); set (p, "bpm", 150); } },
        { "Monster Intro - Cyclops Rampage", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 7); mel (p, "Cyclops Charge"); arp (p, "Cyclops Stomp"); chords (p, "Cyclops Cave");
            bass (p, "Golem Steps"); band (p, "War Horns", "Low Brass", "Epic Brass Stabs", "Tuba");
            drums (p, "Cyclops Rampage", "Medieval War Drums"); set (p, "thru", 0); set (p, "chordStyle", (float) (int) ChordStyle::Power);
            evolve (p, DrumsSection, 2, true, Behavior::Percussion); set (p, "bpm", 120); } },
        { "Monster Intro - Troll Bridge", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 5); arp (p, "Troll Toll Crossing"); chords (p, "Ogre Warlord"); bass (p, "Golem Steps");
            band (p, "Bassoon Reedy", "Bassoon", "Low Strings Ominous", "Tuba"); counter (p, "Monster Approaches", "Imperial Trombones");
            drums (p, "Golem Footfalls", "Dungeon Percussion"); set (p, "thru", 0); set (p, "bpm", 100); } },
        { "Monster Intro - Harpy Nest", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 1); arp (p, "Harpy Swoop"); chords (p, "Basilisk Den"); bass (p, "Werewolf Chase Bass");
            band (p, "FX Sirens Singing", "Tremolo Strings", "Tremolo Strings", "Cello & Bass Section");
            drums (p, "Werewolf Pounce", "Orchestral Battle Kit"); set (p, "thru", 0); set (p, "bpm", 144); } },
        { "Monster Intro - Ogre Warlord", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 0); mel (p, "Cyclops Charge"); arp (p, "Ogre Lumber"); chords (p, "Ogre Warlord");
            bass (p, "Low Strings Resolve"); band (p, "Dwarven Horn", "Cello Ostinato Marcato", "Brass Swell", "Tuba Section");
            drums (p, "Gathering Armies", "Marching Army Kit"); set (p, "thru", 0); set (p, "bpm", 112); } },
        { "Monster Intro - Basilisk Gaze", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); arp (p, "Basilisk Gaze"); chords (p, "Basilisk Den"); bass (p, "Swamp Creep");
            band (p, "Oboe", "Glass Harmonica", "Sorcerer's Haze", "Sub Drone Bass"); counter (p, "Monster Approaches", "Wyrm Cello");
            set (p, "thru", 0); set (p, "bpm", 96); } },
        // ---- Spooky undead
        { "Spooky - Ghoul Feast", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 9); mel (p, "Ghoul's Dance"); arp (p, "Ghoul Crawl"); chords (p, "Ghoul Banquet", "Waltz 1-2-3");
            bass (p, "Skeleton Shuffle"); band (p, "Glass Harmonica", "Pizzicato", "Vampire Castle Organ", "Contrabass Pizzicato");
            drums (p, "Ghoul Heartbeat", "Dungeon Percussion"); set (p, "thru", 0); set (p, "bpm", 104); } },
        { "Spooky - Ghast Hollow", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 1); arp (p, "Ghast Lullaby"); chords (p, "Ghast Hollow"); set (p, "chordStyle", (float) (int) ChordStyle::Pad);
            synth (p, "Music Box"); snd (p, ChordSection, "Dark Matter Pad");
            counter (p, "Monster Approaches", "FX Ghoul Moan"); set (p, "thru", 0); set (p, "bpm", 70); } },
        { "Spooky - Wight Barrow", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 11); mel (p, "Wight's Lament"); arp (p, "Wight Procession", 2); chords (p, "Wight Barrow");
            bass (p, "Crypt Pedal"); band (p, "Sirens Choir", "Tubular Bells", "Undead Choir", "Low Choir Bass");
            drums (p, "Wight Funeral Toll", "Dungeon Percussion"); set (p, "thru", 0); set (p, "bpm", 60); } },
        { "Spooky - Skeleton Warriors", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); mel (p, "Bones Rise Again"); arp (p, "Skeleton Warrior March"); chords (p, "Skeleton Warriors");
            bass (p, "Skeleton Shuffle"); band (p, "Marimba", "Pizzicato", "Low Strings Ominous", "Contrabass Pizzicato");
            drums (p, "Skeleton Warrior Drums", "Dungeon Percussion"); set (p, "thru", 0);
            evolve (p, MelodySection, 2, true); order (p, MelodySection, "1 1 2 1"); set (p, "bpm", 126); } },
        { "Spooky - Phantom Ballroom", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); set (p, "tsNum", 3); arp (p, "Crypt Music Box"); chords (p, "Phantom Ballroom", "Waltz 1-2-3");
            mel (p, "Ghoul's Dance"); band (p, "Solo Violin", "Music Box", "Vampire Castle Organ", "Cello & Bass Section");
            set (p, "thru", 0); set (p, "bpm", 92); } },
        { "Spooky - Banshee Spiral", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 6); arp (p, "Banshee Spiral"); chords (p, "Ghast Hollow"); bass (p, "Crypt Pedal");
            band (p, "FX Wight Whisper", "Glass Harmonica", "Ghostly Whispers", "Sub Drone Bass"); set (p, "thru", 0); set (p, "bpm", 80); } },
        { "Spooky - Necromancer's Clock", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 8); arp (p, "Necromancer's Clock"); chords (p, "Wight Barrow"); bass (p, "Crypt Pedal");
            band (p, "Bone Chimes", "Celesta", "Catacomb Drone", "Low Choir Bass"); counter (p, "Pad Breath", "Monks Low Chant");
            drums (p, "Ghoul Heartbeat", "Dungeon Percussion"); set (p, "thru", 0); set (p, "bpm", 76); } },
        // ---- Royal fanfares (brass heavy)
        { "Fanfare - Throne Room", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 10); mel (p, "Throne Room Herald"); arp (p, "Throne Room Entrance"); chords (p, "Throne Room Fanfare");
            bass (p, "Royal Steps"); band (p, "Fanfare Trumpets Bright", "Royal Brass Ensemble", "Brass Swell", "Tuba Section");
            counter (p, "Trombone Countertheme", "Imperial Trombones"); drums (p, "Fanfare Snare Roll", "Marching Army Kit");
            set (p, "thru", 0); evolve (p, MelodySection, 2, true, Behavior::Brass); set (p, "bpm", 104); } },
        { "Fanfare - For the Crown", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 3); mel (p, "Fanfare for the Crown"); arp (p, "Royal Proclamation"); chords (p, "King's Arrival");
            bass (p, "Coronation Steps"); band (p, "Royal Trumpets", "Herald Brass Section", "Royal Brass Ensemble", "Tuba");
            counter (p, "Horn Echo Fanfare", "French Horns"); drums (p, "Throne Room Timpani", "Marching Army Kit");
            set (p, "thru", 0); set (p, "bpm", 112); } },
        { "Fanfare - Banners of Gold", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 7); mel (p, "Herald of the Crown"); arp (p, "Banner Raising"); chords (p, "Banners of Gold");
            bass (p, "Royal Steps"); band (p, "Fanfare Trumpets Bright", "Imperial Trombones", "Royal Brass Ensemble", "Tuba Section");
            drums (p, "Royal Snare March", "Marching Army Kit"); set (p, "thru", 0); set (p, "chordStyle", (float) (int) ChordStyle::Power);
            set (p, "bpm", 120); } },
        { "Fanfare - Royal Tournament", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); mel (p, "Coronation Trumpets"); arp (p, "Brass Triplet Salute"); chords (p, "Royal Tournament");
            bass (p, "Grand Stairs"); band (p, "Trumpet Herald", "Royal Brass Ensemble", "French Horns", "Low Brass");
            counter (p, "Trombone Countertheme", "Imperial Trombones"); drums (p, "Fanfare Snare Roll", "Marching Army Kit");
            set (p, "thru", 0); evolve (p, MelodySection, 3, true, Behavior::Brass); order (p, MelodySection, "1 2 1 3"); set (p, "bpm", 126); } },
        { "Fanfare - King's Arrival", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 5); arp (p, "Herald's Call"); chords (p, "King's Arrival"); bass (p, "Coronation Steps");
            band (p, "Royal Trumpets", "Fanfare Trumpets Bright", "Brass Swell", "Tuba Section"); counter (p, "Horn Echo Fanfare", "Horn Section Warm");
            drums (p, "Throne Room Timpani", "Orchestral Battle Kit"); set (p, "thru", 0); set (p, "bpm", 96); } },
        // ---- Tavern
        { "Tavern - Brewer's Reel", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); mel (p, "Brewer's Reel"); arp (p, "Ale House Reel"); chords (p, "Ale and Song");
            bass (p, "Barrel Roll Bass"); band (p, "Tavern Fiddle", "Bard's Lute Bright", "Tavern Accordion", "Contrabass Pizzicato");
            drums (p, "Mead Hall Thump", "Medieval Folk Kit"); set (p, "thru", 0); evolve (p, MelodySection, 2, true, Behavior::Strings);
            set (p, "bpm", 138); } },
        { "Tavern - One More Round", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 7); mel (p, "One More Round"); arp (p, "Tankard Strum"); chords (p, "Mead Hall Chorus");
            bass (p, "Oompah Tavern"); band (p, "Tavern Accordion", "Bard's Mandolin", "Hurdy-Gurdy", "Tuba");
            counter (p, "Squeezebox Answer", "Goblin Squeezebox"); drums (p, "Tavern Stomp & Clap", "Medieval Folk Kit");
            set (p, "thru", 0); set (p, "bpm", 120); } },
        { "Tavern - Barmaid's Waltz", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 0); set (p, "tsNum", 3); mel (p, "Inn by the River"); arp (p, "Hearthside Waltz"); chords (p, "Barmaid's Waltz", "Waltz 1-2-3");
            bass (p, "Oompah Tavern"); band (p, "Tavern Fiddle", "Lute", "Tavern Accordion", "Contrabass Pizzicato");
            set (p, "thru", 0); set (p, "bpm", 108); } },
        { "Tavern - Dancing on the Tables", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 9); mel (p, "Barrel Dance"); arp (p, "Bard on the Barrel"); chords (p, "Dancing on the Tables");
            bass (p, "Barrel Roll Bass"); band (p, "Tin Whistle", "Bard's Mandolin", "Tavern Accordion", "Contrabass Pizzicato");
            drums (p, "Jig Tambourine", "Medieval Folk Kit"); set (p, "thru", 0); set (p, "bpm", 144); } },
        { "Tavern - Rogue's Corner", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); arp (p, "Last Call Shuffle"); chords (p, "Rogue's Corner"); bass (p, "Skeleton Shuffle");
            band (p, "Clarinet", "Lute", "Goblin Squeezebox", "Contrabass Pizzicato"); counter (p, "Squeezebox Answer", "Bassoon Reedy");
            drums (p, "Hearth Brushes", "Medieval Folk Kit"); set (p, "thru", 0); set (p, "bpm", 100); } },
        { "Tavern - Drinking Song", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 5); mel (p, "Tavern Jig"); arp (p, "Drinking Song Bounce"); chords (p, "Ale and Song");
            bass (p, "Oompah Tavern"); band (p, "Bard's Fiddle", "Lute", "Tavern Accordion", "Tuba");
            drums (p, "Tavern Stomp & Clap", "Medieval Folk Kit"); set (p, "thru", 0);
            evolve (p, MelodySection, 2, false); order (p, MelodySection, "1 1 2 1"); set (p, "bpm", 132); } },
        // ---- Before the battle: low strings
        { "Pre-Battle - The Armies Gather", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); arp (p, "Pre-Battle Cellos"); chords (p, "The Armies Gather"); bass (p, "Pre-Battle Pulse");
            set (p, PID::sec (ArpSection, "octave"), -1); band (p, "War Horns", "Cello Ostinato Marcato", "Low Strings Ominous", "Cello & Bass Section");
            counter (p, "Low Strings Brace", "Low Strings"); drums (p, "Low Toms Before Battle", "Medieval War Drums");
            set (p, "thru", 0); evolve (p, ArpSection, 2, true, Behavior::Strings); order (p, ArpSection, "1 1 2 1"); set (p, "bpm", 132); } },
        { "Pre-Battle - Steel Resolve", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 9); arp (p, "Sharpening Blades"); chords (p, "Steel Resolve"); bass (p, "Low Strings Resolve");
            set (p, PID::sec (ArpSection, "octave"), -1); band (p, "Brass Swell", "Cello Ostinato Marcato", "Low Strings Ominous", "Low Strings");
            drums (p, "Gathering Armies", "Orchestral Battle Kit"); set (p, "thru", 0); set (p, "bpm", 120); } },
        { "Pre-Battle - War Council", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); mel (p, "Rally the Troops"); arp (p, "War Council"); chords (p, "Before the Battle");
            bass (p, "Marching Cellos"); band (p, "Horn Section Warm", "Cello Ostinato Marcato", "Low Strings Ominous", "Cello & Bass Section");
            counter (p, "Low Strings Brace", "Wyrm Cello"); drums (p, "Low Toms Before Battle", "Medieval War Drums");
            set (p, "thru", 0); set (p, "bpm", 108); } },
        { "Pre-Battle - Gathering Storm", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 0); arp (p, "Gathering Storm"); chords (p, "Before the Battle"); bass (p, "Pre-Battle Pulse");
            set (p, PID::sec (ArpSection, "octave"), -1); band (p, "Low Brass", "Spiccato Strings", "Tremolo Strings", "Cello & Bass Section");
            drums (p, "Suspense Pulse", "Medieval War Drums"); set (p, "thru", 0); set (p, "bpm", 140); } },
        { "Pre-Battle - March to the Front", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 7); mel (p, "Blades Drawn"); arp (p, "March to the Front"); chords (p, "Steel Resolve");
            bass (p, "Marching Cellos"); band (p, "War Horns", "Cello Ostinato Marcato", "Royal Brass Ensemble", "Low Strings");
            drums (p, "War March", "Marching Army Kit"); set (p, "thru", 0); evolve (p, MelodySection, 2, true, Behavior::Brass);
            set (p, "bpm", 116); } },
        // ---- Elven forest: flutes over pads or strings
        { "Elven - Elvenwood Flute", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); mel (p, "Elvenwood Flute"); arp (p, "Silverleaf Harp"); chords (p, "Elven Woodland");
            set (p, "chordStyle", (float) (int) ChordStyle::Pad); band (p, "Elven Alto Flute", "Moon Harp", "Elysian Fields Pad", "Harp Bass");
            counter (p, "Forest Strings Answer", "Hall Strings Soft"); set (p, "thru", 0); set (p, "bpm", 80); } },
        { "Elven - Leaves on the Wind", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 9); mel (p, "Leaves on the Wind"); arp (p, "Forest Canopy Light"); chords (p, "Silvan Sunrise");
            band (p, "Forest Piccolo", "Elven Zither", "Hall Strings Soft", "Harp Bass"); set (p, "thru", 0); set (p, "bpm", 92); } },
        { "Elven - Moonlit Clearing", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); mel (p, "Moonlit Clearing"); arp (p, "Treetop Lanterns"); chords (p, "Moon Elf Sanctum");
            set (p, "chordStyle", (float) (int) ChordStyle::Pad); band (p, "Elven Flute", "Crystal Lyre", "Moonlit Saw Pad", "Sub Drone Bass");
            set (p, "thru", 0); set (p, "bpm", 70); } },
        { "Elven - Silverbirch Song", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 7); mel (p, "Silverbirch Song"); arp (p, "Silverleaf Harp"); chords (p, "Whispering Willows");
            band (p, "Sylvan Panpipes", "Concert Harp", "Court Strings", "Harp Bass"); counter (p, "Flute Descant Weave", "Forest Piccolo");
            set (p, "thru", 0); evolve (p, MelodySection, 2, true, Behavior::Woodwinds); set (p, "bpm", 86); } },
        { "Elven - Elder Grove", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); arp (p, "Elder Grove Hymn", 2); chords (p, "Elven Woodland"); set (p, "chordStyle", (float) (int) ChordStyle::Pad);
            synth (p, "Elven Voices"); snd (p, ChordSection, "Glass Choir Pad"); mel (p, "Elven Air"); snd (p, MelodySection, "Elven Alto Flute");
            set (p, "thru", 0); set (p, "bpm", 64); } },
        { "Elven - Treetop Village", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 0); mel (p, "Elvenwood Flute"); arp (p, "Treetop Lanterns"); chords (p, "Silvan Sunrise");
            bass (p, "Floating Fifths"); band (p, "Faerie Ocarina", "Fairy Dulcimer", "Elven Pad", "Harp Bass");
            drums (p, "Soft Fountain Chimes", "Medieval Folk Kit"); set (p, "thru", 0); set (p, "bpm", 96); } },
        // ---- Baroque
        { "Baroque - Harpsichord Prelude", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 0); arp (p, "Harpsichord Prelude", 2); chords (p, "Circle of Fifths Prelude");
            set (p, PID::sec (ChordSection, "enabled"), 1); synth (p, "Baroque Harpsichord"); snd (p, ChordSection, "Chamber Organ");
            set (p, PID::sec (ChordSection, "velocity"), 0.45f); bass (p, "Walking Continuo"); snd (p, BassSection, "Cello & Bass Section");
            set (p, "thru", 0); set (p, "bpm", 92); } },
        { "Baroque - Court Gavotte", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 7); mel (p, "Court Gavotte"); arp (p, "Alberti Court"); chords (p, "Pachelbel's Court");
            bass (p, "Walking Continuo"); band (p, "Baroque Recorder", "Baroque Harpsichord", "Baroque Strings", "Cello & Bass Section");
            counter (p, "Continuo Answer", "Bassoon Reedy"); set (p, "thru", 0); set (p, "bpm", 100); } },
        { "Baroque - Passacaglia", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); set (p, "tsNum", 3); mel (p, "Harpsichord Air"); arp (p, "Broken Chord Etude"); chords (p, "Lament Bass Passacaglia", "Waltz 1-2-3");
            bass (p, "Ground Bass"); band (p, "Solo Violin", "Baroque Harpsichord", "Baroque Strings", "Cello & Bass Section");
            set (p, "thru", 0); set (p, "bpm", 84); } },
        { "Baroque - Little Fugue", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 9); mel (p, "Little Fugue"); arp (p, "Fugue Subject", 2); chords (p, "Folia of the Knights");
            bass (p, "Ground Bass"); band (p, "Chamber Organ", "Baroque Harpsichord", "Chamber Organ", "Low Strings");
            counter (p, "Imitation at the Fifth", "Pipe Organ"); set (p, "thru", 0); set (p, "bpm", 96); } },
        { "Baroque - Royal Chapel", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 10); mel (p, "Royal Procession"); arp (p, "Toccata Run"); chords (p, "Royal Chapel Chorale");
            bass (p, "Harpsichord Octaves"); band (p, "Trumpet Herald", "Baroque Harpsichord", "Pipe Organ", "Cello & Bass Section");
            drums (p, "Baroque Timpani Cadence", "Marching Army Kit"); set (p, "thru", 0); set (p, "bpm", 88); } },
        { "Baroque - Minuet in the Gardens", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 5); set (p, "tsNum", 3); arp (p, "Courtly Minuet"); chords (p, "Minuet in the Gardens", "Waltz 1-2-3");
            mel (p, "Court Gavotte"); band (p, "Baroque Recorder", "Baroque Harpsichord", "Baroque Strings", "Cello & Bass Section");
            set (p, "thru", 0); set (p, "bpm", 112); } },
        // ---- Item & weapon shops
        { "Shop - Item Shop", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 0); mel (p, "Welcome, Traveler!"); arp (p, "Item Shop Bounce"); chords (p, "Item Shop");
            bass (p, "Shopkeeper Stroll"); band (p, "Faerie Ocarina", "Merchant's Music Box", "Soft Square Pad", "Contrabass Pizzicato");
            drums (p, "Shop Bell Shuffle", "Medieval Folk Kit"); set (p, "thru", 0); set (p, "bpm", 112); } },
        { "Shop - Potion Seller", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); mel (p, "Potions and Charms"); arp (p, "Potion Shelf"); chords (p, "Potion Seller");
            bass (p, "Shopkeeper Stroll"); band (p, "Clarinet", "Starglass Marimba", "Wisp Lantern Glass", "Contrabass Pizzicato");
            set (p, "thru", 0); set (p, "bpm", 104); } },
        { "Shop - Weapon Smithy", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 7); arp (p, "Blacksmith's Rhythm"); chords (p, "Weapon Smithy"); bass (p, "Barrel Roll Bass");
            band (p, "Dwarven Horn", "Bard's Lute Bright", "Hurdy-Gurdy Drone", "Contrabass Pizzicato");
            drums (p, "Anvil Forge", "Medieval Folk Kit"); set (p, "thru", 0); set (p, "bpm", 100); } },
        { "Shop - Magic Emporium", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); set (p, "tsNum", 3); arp (p, "Magic Shop Twinkle"); chords (p, "Magic Emporium", "Waltz 1-2-3");
            band (p, "Celesta", "Rune Kalimba", "Shimmer Pad", "Harp Bass"); counter (p, "Fountain Echo", "Spirit Bells");
            set (p, "thru", 0); set (p, "bpm", 96); } },
        { "Shop - Traveling Merchant", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 9); mel (p, "Haggling Tune"); arp (p, "Counting Coins"); chords (p, "Traveling Merchant");
            bass (p, "Shopkeeper Stroll"); band (p, "Goblin Squeezebox", "Bard's Mandolin", "Tavern Accordion", "Contrabass Pizzicato");
            drums (p, "Jig Tambourine", "Medieval Folk Kit"); set (p, "thru", 0); evolve (p, MelodySection, 2, true); order (p, MelodySection, "1 2 1 1"); set (p, "bpm", 120); } },
        { "Shop - Desert Bazaar", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); arp (p, "Bazaar Haggle"); chords (p, "Desert Bazaar"); bass (p, "Swamp Creep");
            band (p, "Oboe", "Lute", "Hurdy-Gurdy Drone", "Contrabass Pizzicato"); drums (p, "Castanet Flourish", "Medieval Folk Kit");
            set (p, "thru", 0); set (p, "bpm", 108); } },
        { "Shop - Armorer", [] (ChordpeggioProcessor& p)
          { padArp (p, 2, "Armorer's Polish", "Weapon Smithy", "Bard's Lute Bright", "Warm Analog Pad", 96);
            bass (p, "Shopkeeper Stroll"); snd (p, BassSection, "Contrabass Pizzicato"); drums (p, "Anvil Forge", "Medieval Folk Kit"); } },
        // ---- Synth pads
        { "Synth Pad - Moonlit Saw", [] (ChordpeggioProcessor& p)
          { padArp (p, 9, "Slow Bloom", "Moon Elf Sanctum", "Crystal Chimes", "Moonlit Saw Pad", 70); } },
        { "Synth Pad - Dreamweaver", [] (ChordpeggioProcessor& p)
          { padArp (p, 4, "Starlit Respite", "Elven Woodland", "Wisp Lantern Glass", "Dreamweaver Pad", 64); } },
        { "Synth Pad - Dark Matter", [] (ChordpeggioProcessor& p)
          { padArp (p, 1, "Creeping Shadow", "Ghast Hollow", "Glass Harmonica", "Dark Matter Pad", 60); } },
        { "Synth Pad - Sunbeam", [] (ChordpeggioProcessor& p)
          { padArp (p, 7, "Healing Spring", "Silvan Sunrise", "Celesta", "Sunbeam Pad", 76); } },
        { "Synth Pad - Sorcerer's Haze", [] (ChordpeggioProcessor& p)
          { padArp (p, 6, "Moonwell", "Basilisk Den", "Spirit Bells", "Sorcerer's Haze", 66); } },
        { "Synth Pad - Frost Bloom", [] (ChordpeggioProcessor& p)
          { padArp (p, 11, "Frozen Lake Shimmer", "Frozen Peaks", "Crystal Lyre", "Frost Bloom Pad", 72); } },
        { "Synth Pad - Crystal Cavern", [] (ChordpeggioProcessor& p)
          { padArp (p, 8, "Glowing Crystals", "Healing Fountain", "Starglass Marimba", "Crystal Cavern Pad", 68); } },
        { "Synth Pad - PWM Dusk", [] (ChordpeggioProcessor& p)
          { padArp (p, 3, "Quiet Hearth", "Whispering Willows", "Moon Harp", "PWM Dusk Pad", 74); } },
        // ---- Fantasy instruments showcase
        { "Fantasy Instrument - Dragonbone Flute", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); mel (p, "Moonlit Clearing"); set (p, PID::sec (ArpSection, "enabled"), 0); chords (p, "Moon Elf Sanctum");
            set (p, "chordStyle", (float) (int) ChordStyle::Pad); band (p, "Dragonbone Flute", "Moon Harp", "Elysian Fields Pad", "Sub Drone Bass");
            set (p, "thru", 0); set (p, "bpm", 66); } },
        { "Fantasy Instrument - Wyrm Cello", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 9); mel (p, "Wight's Lament"); arp (p, "Lullaby Harp"); chords (p, "Fallen Hero");
            band (p, "Wyrm Cello", "Moon Harp", "Hall Strings Soft", "Low Strings"); set (p, "thru", 0); set (p, "bpm", 70); } },
        { "Fantasy Instrument - Fairy Dulcimer", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); arp (p, "Silverleaf Harp"); chords (p, "Silvan Sunrise"); synth (p, "Fairy Dulcimer");
            snd (p, ChordSection, "Elven Pad"); set (p, "chordStyle", (float) (int) ChordStyle::Pad); set (p, "bpm", 90); } },
        { "Fantasy Instrument - Titan Hammer Harp", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 0); arp (p, "Golem Awakens", 2); chords (p, "Stone Golem"); synth (p, "Titan Hammer Harp");
            snd (p, ChordSection, "Dark Matter Pad"); set (p, "chordStyle", (float) (int) ChordStyle::Pad); set (p, "bpm", 80); } },
        { "Fantasy Instrument - Rune Kalimba", [] (ChordpeggioProcessor& p)
          { padArp (p, 5, "Item Shop Bounce", "Magic Emporium", "Rune Kalimba", "Soft Square Pad", 100); } },
        { "Fantasy Instrument - Sylvan Panpipes", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 7); mel (p, "Silverbirch Song"); arp (p, "Forest Canopy Light"); chords (p, "Whispering Willows");
            band (p, "Sylvan Panpipes", "Elven Zither", "Glass Choir Pad", "Harp Bass"); set (p, "thru", 0); set (p, "bpm", 88); } },
        // ---- more magic & dungeon effects (hold a key or press PLAY)
        { "Magic FX - Magical Aura", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); set (p, PID::sec (ArpSection, "enabled"), 0); chords (p, "Healing Fountain");
            synth (p, "FX Magical Aura"); set (p, "bpm", 60); } },
        { "Magic FX - Mysterious Light", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 1); arp (p, "Treetop Lanterns"); chords (p, "Moon Elf Sanctum"); synth (p, "FX Mysterious Light");
            set (p, "bpm", 70); } },
        { "Magic FX - Sirens Singing", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 9); mel (p, "Moonlit Clearing"); set (p, PID::sec (ArpSection, "enabled"), 0); chords (p, "Moon Elf Sanctum");
            set (p, "chordStyle", (float) (int) ChordStyle::Pad); band (p, "FX Sirens Singing", "Concert Harp", "Sirens Choir", "Sub Drone Bass");
            set (p, PID::sec (BassSection, "enabled"), 0); set (p, "thru", 0); set (p, "bpm", 64); } },
        { "Magic FX - Fountain Sparkle", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 7); arp (p, "Fountain Ripples"); chords (p, "Healing Fountain"); synth (p, "FX Fountain Sparkle");
            snd (p, ChordSection, "Fountain Mist Pad"); set (p, "chordStyle", (float) (int) ChordStyle::Pad); set (p, "bpm", 90); } },
        { "Magic FX - Enchantment", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); arp (p, "Spell Glissando Up"); chords (p, "Spell Chord"); synth (p, "FX Enchantment");
            set (p, "bpm", 84); } },
        { "Magic FX - Fairy Dust Trail", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 5); arp (p, "Magic Shop Twinkle"); chords (p, "Spell Chord"); set (p, PID::sec (ArpSection, "octave"), 1);
            synth (p, "FX Fairy Dust Trail"); set (p, "bpm", 100); } },
        { "Magic FX - Rune Glow", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 0); set (p, PID::sec (ArpSection, "enabled"), 0); chords (p, "Wight Barrow");
            synth (p, "FX Rune Glow"); set (p, "bpm", 60); } },
        { "Magic FX - Wishing Well", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 3); arp (p, "Wishing Well"); chords (p, "Healing Fountain"); synth (p, "FX Wishing Well");
            set (p, "bpm", 72); } },
        { "Dungeon FX - Bubbling Creek", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 7); arpSteps (p, Rate::Sixteenth, "4 . 6 9 . 5 . 8 . . 3 7 . 5 9 .", 1); chords (p, "Healing Fountain");
            synth (p, "Bubbling Creek"); snd (p, ChordSection, "Underground Waterfall"); set (p, PID::sec (ChordSection, "velocity"), 0.45f);
            set (p, PID::sec (ArpSection, "density"), 1.3f); set (p, "bpm", 96); } },
        { "Dungeon FX - Underground Waterfall", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); set (p, PID::sec (ArpSection, "enabled"), 0); chords (p, "Tonic Drone");
            synth (p, "Underground Waterfall"); set (p, "bpm", 60); } },
        { "Dungeon FX - Steam Vents", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 0); arpSteps (p, Rate::Eighth, "0 - - . . . . . . . 1 - . . . .", 2); set (p, PID::sec (ChordSection, "enabled"), 0);
            synth (p, "Steam Vents"); set (p, "bpm", 80); } },
        { "Dungeon FX - Cavern Wind", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 5); set (p, PID::sec (ArpSection, "enabled"), 0); chords (p, "Two-Chord Pendulum");
            synth (p, "Echoing Cavern Wind"); set (p, "bpm", 56); } },
        { "Dungeon FX - Glowing Moss Grotto", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 9); arp (p, "Glowing Crystals"); chords (p, "Moon Elf Sanctum"); synth (p, "Spirit Bells");
            snd (p, ChordSection, "Glowing Moss Grotto"); set (p, "chordStyle", (float) (int) ChordStyle::Pad); set (p, "bpm", 64); } },
        { "Monster FX - Lizardman Hiss", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); arpSteps (p, Rate::Eighth, "0 - . . . . 1 - . . . . . . . .", 2); set (p, PID::sec (ChordSection, "enabled"), 0);
            synth (p, "FX Lizardman Hiss"); set (p, "bpm", 90); } },
        { "Monster FX - Golem Footsteps", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 0); arpSteps (p, Rate::Quarter, "0 . 0 . 0 . 0 .", 2); set (p, PID::sec (ArpSection, "octave"), -2);
            set (p, PID::sec (ChordSection, "enabled"), 0); synth (p, "FX Golem Footsteps"); set (p, "bpm", 70); } },
        { "Monster FX - Werewolf Howl", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); arpSteps (p, Rate::Quarter, "0 - - - . . . . 2 - - - . . . .", 2); set (p, PID::sec (ChordSection, "enabled"), 0);
            synth (p, "FX Werewolf Howl"); set (p, "bpm", 72); } },
        { "Monster FX - Cyclops Roar", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 7); arpSteps (p, Rate::Quarter, "0 - - . . . . .", 2); set (p, PID::sec (ArpSection, "octave"), -1);
            set (p, PID::sec (ChordSection, "enabled"), 0); synth (p, "FX Cyclops Roar"); set (p, "bpm", 80); } },
        { "Monster FX - Ghoul Moan", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 1); arpSteps (p, Rate::Quarter, "0 - - - . . 1 - - . . . . . . .", 2); set (p, PID::sec (ChordSection, "enabled"), 0);
            synth (p, "FX Ghoul Moan"); set (p, "bpm", 70); } },
        { "Monster FX - Ghast Shriek", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 6); arpSteps (p, Rate::Eighth, "2 - . . . . . . . . . . . . . .", 2); set (p, PID::sec (ChordSection, "enabled"), 0);
            synth (p, "FX Ghast Shriek"); set (p, "bpm", 90); } },
        { "Monster FX - Wight Whisper", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 11); arpSteps (p, Rate::Eighth, "0 - - . 2 - - . . . 1 - - - . .", 2); set (p, PID::sec (ChordSection, "enabled"), 0);
            synth (p, "FX Wight Whisper"); set (p, "bpm", 80); } },
        { "Monster FX - Skeleton March", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); arpSteps (p, Rate::Sixteenth, "0 . 2 . 1 . . 3 0 . 2 . 4 . . .", 1); set (p, PID::sec (ChordSection, "enabled"), 0);
            synth (p, "FX Bone March Rattle"); set (p, "bpm", 110); } },
    };

    // v10: every preset plays real instruments from the SoundFont (harps, strings, brass, winds, choir,
    // drums...) with a matching FX rack; synth pads, fantasy instruments and FX keep the built-in synth.
    // The "SoundFont + FX" scenes then dial in their own FX on top of a preset above.
    struct V10 { const char* name; const char* from; std::function<void (ChordpeggioProcessor&)> post; };
    auto fx = [] (ChordpeggioProcessor& p, int s, const char* preset) { if (auto* f = findFxPreset (preset)) p.setFx (s, *f); };
    auto uni = [] (ChordpeggioProcessor& p, int s, int voices, float cents, float mix)
    {
        auto f = p.getFx (s); f.unisonVoices = voices; f.unisonCents = cents; f.unisonMix = mix; p.setFx (s, f);
    };
    const std::vector<V10> extra = {
        { "SoundFont + FX - Harp by the Fountain", "Respite - Healing Fountain", [=] (ChordpeggioProcessor& p)
          { p.setSectionSource (ArpSection, true, 46); fx (p, ArpSection, "Soft Harp & Bells"); fx (p, ChordSection, "Huge Unison Pad"); } },
        { "SoundFont + FX - Elvenwood Flute & Strings", "Elven - Elvenwood Flute", [=] (ChordpeggioProcessor& p)
          { p.setSectionSource (MelodySection, true, 73); fx (p, MelodySection, "Elven Shimmer"); fx (p, ChordSection, "Warm Strings"); } },
        { "SoundFont + FX - Silverbirch Glade", "Elven - Silverbirch Song", [=] (ChordpeggioProcessor& p)
          { fx (p, MelodySection, "Elven Shimmer"); fx (p, ArpSection, "Soft Harp & Bells"); uni (p, ChordSection, 3, 10.0f, 0.5f); } },
        { "SoundFont + FX - Royal Brass Hall", "Fanfare - Throne Room", [=] (ChordpeggioProcessor& p)
          { for (int s : { (int) MelodySection, (int) ArpSection, (int) ChordSection, (int) BassSection }) fx (p, s, "Royal Brass Hall");
            fx (p, DrumsSection, "Battle Drums"); } },
        { "SoundFont + FX - For the Crown", "Fanfare - For the Crown", [=] (ChordpeggioProcessor& p)
          { fx (p, MelodySection, "Royal Brass Hall"); fx (p, ChordSection, "Royal Brass Hall"); fx (p, DrumsSection, "Battle Drums"); } },
        { "SoundFont + FX - Tavern Night Live", "Tavern - Brewer's Reel", [=] (ChordpeggioProcessor& p)
          { for (int s = 0; s < NumSections; ++s) fx (p, s, "Tavern Room"); } },
        { "SoundFont + FX - Drinking Song", "Tavern - Drinking Song", [=] (ChordpeggioProcessor& p)
          { for (int s = 0; s < NumSections; ++s) fx (p, s, "Tavern Room"); } },
        { "SoundFont + FX - Medieval War Drums", "Drums - Medieval War Drums", [=] (ChordpeggioProcessor& p)
          { p.setSectionSource (DrumsSection, true, 48); fx (p, DrumsSection, "Battle Drums"); } },
        { "SoundFont + FX - Timpani Siege", "Orchestra - Timpani Siege", [=] (ChordpeggioProcessor& p)
          { p.setSectionSource (DrumsSection, true, 48); fx (p, DrumsSection, "Battle Drums"); fx (p, BassSection, "Low Strings Weight"); } },
        { "SoundFont + FX - Armies Gather (Low Strings)", "Pre-Battle - The Armies Gather", [=] (ChordpeggioProcessor& p)
          { for (int s : { (int) ArpSection, (int) ChordSection, (int) BassSection, (int) CounterSection }) fx (p, s, "Low Strings Weight");
            fx (p, DrumsSection, "Battle Drums"); } },
        { "SoundFont + FX - War Council", "Pre-Battle - War Council", [=] (ChordpeggioProcessor& p)
          { fx (p, BassSection, "Low Strings Weight"); fx (p, ChordSection, "Low Strings Weight"); fx (p, DrumsSection, "Battle Drums"); } },
        { "SoundFont + FX - Harpsichord in the Chapel", "Baroque - Harpsichord Prelude", [=] (ChordpeggioProcessor& p)
          { p.setSectionSource (ArpSection, true, 6); fx (p, ArpSection, "Concert Hall"); fx (p, ChordSection, "Concert Hall"); } },
        { "SoundFont + FX - Court Gavotte", "Baroque - Court Gavotte", [=] (ChordpeggioProcessor& p)
          { for (int s = 0; s < NumSections; ++s) fx (p, s, "Small Room"); } },
        { "SoundFont + FX - Item Shop Music Box", "Shop - Item Shop", [=] (ChordpeggioProcessor& p)
          { p.setSectionSource (ArpSection, true, 10); fx (p, ArpSection, "Lo-Fi Music Box"); fx (p, ChordSection, "Small Room"); } },
        { "SoundFont + FX - Potion Seller", "Shop - Potion Seller", [=] (ChordpeggioProcessor& p)
          { fx (p, ArpSection, "Dreamy Delay"); fx (p, MelodySection, "Small Room"); } },
        { "SoundFont + FX - Cathedral Choir", "Orchestra - Prophecy Cutscene", [=] (ChordpeggioProcessor& p)
          { p.setSectionSource (ChordSection, true, 52); fx (p, ChordSection, "Cathedral"); fx (p, MelodySection, "Cathedral"); } },
        { "SoundFont + FX - Dungeon Echo Harp", "Ambient - Dungeon Depths", [=] (ChordpeggioProcessor& p)
          { p.setSectionSource (ArpSection, true, 46); fx (p, ArpSection, "Dungeon Echo"); } },
        { "SoundFont + FX - Ghostly Unison", "Spooky - Ghast Hollow", [=] (ChordpeggioProcessor& p)
          { fx (p, ArpSection, "Ghostly"); fx (p, ChordSection, "Ghostly"); } },
        { "SoundFont + FX - Wight Barrow Echoes", "Spooky - Wight Barrow", [=] (ChordpeggioProcessor& p)
          { fx (p, ArpSection, "Dungeon Echo"); fx (p, ChordSection, "Ghostly"); } },
        { "SoundFont + FX - Wide Unison Synth Pad", "Respite - Starlit Rest", [=] (ChordpeggioProcessor& p)
          { fx (p, ChordSection, "Huge Unison Pad"); fx (p, ArpSection, "Dreamy Delay"); } },
        { "SoundFont + FX - Moonlit Pond Delay", "Respite - Moonlit Pond", [=] (ChordpeggioProcessor& p)
          { fx (p, ArpSection, "Dreamy Delay"); fx (p, ChordSection, "Wide Unison"); } },
        { "SoundFont + FX - Kingdom Rises", "Orchestra - Kingdom Rises", [=] (ChordpeggioProcessor& p)
          { fx (p, MelodySection, "Royal Brass Hall"); fx (p, ChordSection, "Warm Strings"); fx (p, DrumsSection, "Battle Drums"); } },
        { "SoundFont + FX - Final Boss", "Orchestra - Final Boss", [=] (ChordpeggioProcessor& p)
          { fx (p, BassSection, "Low Strings Weight"); fx (p, DrumsSection, "Battle Drums"); fx (p, ArpSection, "Concert Hall"); } },
        { "SoundFont + FX - Sea Shanty Deck", "Band - Sea Shanty Crew", [=] (ChordpeggioProcessor& p)
          { for (int s = 0; s < NumSections; ++s) fx (p, s, "Tavern Room"); } },
        { "SoundFont + FX - Werewolf Moonrise", "Monster Intro - Werewolf Moonrise", [=] (ChordpeggioProcessor& p)
          { fx (p, BassSection, "Low Strings Weight"); fx (p, DrumsSection, "Battle Drums"); fx (p, ArpSection, "Dungeon Echo"); } },
    };

    // v11: themed scenes, relaxing pad ambients and Rhythm / Harmony showcases. Each is built, gets the
    // usual Auto sources and FX, then `post` sets its Rhythm / Harmony buttons, FX and Enhancer.
    auto rhythm = [] (ChordpeggioProcessor& p, int s, const char* type)
    {
        auto names = rhythmTypeNames();
        for (size_t i = 0; i < names.size(); ++i)
            if (names[i] == type) { set (p, PID::sec (s, "rhy"), 1); set (p, PID::sec (s, "rhyType"), (float) i); return; }
        jassertfalse;
    };
    auto harmony = [] (ChordpeggioProcessor& p, int s, HarmonyType t)
    {
        set (p, PID::sec (s, "harm"), 1); set (p, PID::sec (s, "harmType"), (float) (int) t);
    };
    auto enh = [] (ChordpeggioProcessor& p, const char* preset, float amount)
    {
        auto names = enhancerPresetNames();
        for (size_t i = 0; i < names.size(); ++i) if (names[i] == preset) set (p, "mEnhPreset", (float) i);
        set (p, "mEnhOn", 1); set (p, "mEnhAmt", amount);
    };
    struct V11 { const char* name; const char* from; std::function<void (ChordpeggioProcessor&)> build, post; };
    auto scene = [] (ChordpeggioProcessor& p, int key, const char* m, const char* a, int arpBars, const char* c, const char* b,
                     const char* ms, const char* as, const char* cs, const char* bs, double bpm)
    {
        resetToDefaults (p); set (p, "key", (float) key);
        if (m != nullptr) mel (p, m);
        arp (p, a, arpBars); chords (p, c);
        if (b != nullptr) bass (p, b);
        band (p, ms, as, cs, bs);
        set (p, "thru", 0); set (p, "bpm", (float) bpm);
    };
    const std::vector<V11> v11 = {
        // ---- Spooky & cursed
        { "Spooky - Mummy's Tomb", nullptr, [=] (ChordpeggioProcessor& p)
          { scene (p, 4, "Mummy's Curse", "Mummy Sandstorm", 1, "Mummy's Tomb", "Mummy Sand Pulse", "Oboe", "Spiccato Strings", "Desert Tomb Pad", "Cello & Bass Section", 96);
            set (p, "chordStyle", (float) (int) ChordStyle::Pad); counter (p, "Graveyard Toll Answer", "FX Mummy Sand Wind");
            drums (p, "Mummy Procession", "Dungeon Percussion"); evolve (p, MelodySection, 2, true, Behavior::Woodwinds); },
          [=] (ChordpeggioProcessor& p) { harmony (p, MelodySection, HarmonyType::SixthBelow); enh (p, "Dungeon Depth", 0.5f); } },
        { "Spooky - Witch's Hut", nullptr, [=] (ChordpeggioProcessor& p)
          { scene (p, 9, "Witch's Brew", "Witch's Cauldron", 1, "Witch's Hut", "Cauldron Bubble Bass", "Glass Harmonica", "Celesta", "Witchlight Pad", "Contrabass Pizzicato", 100);
            counter (p, "Witch's Cackle Answer", "Bassoon"); drums (p, "Witch's Hut Knocks", "Dungeon Percussion"); },
          [=] (ChordpeggioProcessor& p) { harmony (p, ArpSection, HarmonyType::OctaveDown); enh (p, "Vintage Tape", 0.45f); } },
        { "Spooky - Graveyard at Midnight", nullptr, [=] (ChordpeggioProcessor& p)
          { scene (p, 2, "Graveyard Lament", "Graveyard Bells", 2, "Graveyard at Dusk", "Graveyard Pedal", "Sirens Choir", "Tubular Bells", "Undead Choir", "Low Choir Bass", 64);
            set (p, "chordStyle", (float) (int) ChordStyle::Pad); counter (p, "Graveyard Toll Answer", "Cello & Bass Section");
            drums (p, "Graveyard Toll", "Dungeon Percussion"); },
          [=] (ChordpeggioProcessor& p) { fx (p, MelodySection, "Cathedral"); fx (p, ArpSection, "Dungeon Echo"); enh (p, "Dungeon Depth", 0.45f); } },
        { "Spooky - Haunted Forest", nullptr, [=] (ChordpeggioProcessor& p)
          { scene (p, 11, "Whispering Branches", "Haunted Forest Branches", 1, "Haunted Forest", "Haunted Root Creep", "Elven Alto Flute", "Glass Harmonica", "Ghostly Whispers", "Sub Drone Bass", 80);
            drums (p, "Haunted Forest Steps", "Medieval Folk Kit"); },
          [=] (ChordpeggioProcessor& p) { harmony (p, MelodySection, HarmonyType::ThirdBelow); fx (p, ArpSection, "Ghostly"); enh (p, "Dungeon Depth", 0.4f); } },
        { "Spooky - Headless Horseman Chase", nullptr, [=] (ChordpeggioProcessor& p)
          { scene (p, 7, "Midnight Ride", "Headless Horseman Ride", 1, "Headless Horseman", "Horseman Gallop Bass", "Solo Violin", "Spiccato Strings", "Tremolo Strings", "Cello & Bass Section", 156);
            drums (p, "Horseman Gallop", "Orchestral Battle Kit"); counter (p, "Witch's Cackle Answer", "FX Galloping Horse");
            evolve (p, ArpSection, 2, true, Behavior::Strings); order (p, ArpSection, "1 1 2 1"); },
          [=] (ChordpeggioProcessor& p) { rhythm (p, ChordSection, "Gallop"); enh (p, "Punchy", 0.5f); } },
        // ---- Monster intros
        { "Monster Intro - Swamp Creature", nullptr, [=] (ChordpeggioProcessor& p)
          { scene (p, 1, "Bog Lurker", "Swamp Bubbles", 1, "Swamp Creature", "Swamp Slither Bass", "Bassoon Reedy", "Marimba", "Swamp Mist Pad", "Contrabass Pizzicato", 88);
            drums (p, "Swamp Thump", "Dungeon Percussion"); },
          [=] (ChordpeggioProcessor& p) { harmony (p, MelodySection, HarmonyType::OctaveDown); enh (p, "Dungeon Depth", 0.55f); } },
        { "Monster Intro - Oaken Treant", nullptr, [=] (ChordpeggioProcessor& p)
          { scene (p, 5, "Treant's Slow Song", "Treant Awakening", 2, "Oaken Treant", "Treant Roots", "Wyrm Cello", "Kantele", "Ancient Oak Pad", "Cello & Bass Section", 72);
            set (p, "chordStyle", (float) (int) ChordStyle::Pad); drums (p, "Treant Footsteps", "Medieval War Drums"); },
          [=] (ChordpeggioProcessor& p) { harmony (p, MelodySection, HarmonyType::OctaveDown); fx (p, DrumsSection, "Timpani & Toms Thunder"); enh (p, "Wide Cinematic", 0.5f); } },
        { "Monster Intro - Scary Gorgon", nullptr, [=] (ChordpeggioProcessor& p)
          { scene (p, 4, "Gorgon's Stare", "Gorgon Serpents", 1, "Gorgon's Lair", "Gorgon Coil Bass", "Oboe", "Glass Harmonica", "Dark Matter Pad", "Sub Drone Bass", 112);
            counter (p, "Graveyard Toll Answer", "FX Gorgon Hiss"); drums (p, "Gorgon Rattle", "Dungeon Percussion"); },
          [=] (ChordpeggioProcessor& p) { rhythm (p, ChordSection, "Tresillo 3+3+2"); enh (p, "Dungeon Depth", 0.5f); } },
        // ---- Heroes & battle
        { "Battle - Trumpeting Charge", nullptr, [=] (ChordpeggioProcessor& p)
          { scene (p, 2, "Sound the Charge", "Trumpeting Charge", 1, "Trumpeting Charge", "Charge Gallop Bass", "Fanfare Trumpets Bright", "Royal Brass Ensemble", "Brass Swell", "Tuba Section", 150);
            counter (p, "Knight's Horn Answer", "French Horns"); drums (p, "Charge Gallop", "Marching Army Kit");
            evolve (p, MelodySection, 2, true, Behavior::Brass); },
          [=] (ChordpeggioProcessor& p) { harmony (p, MelodySection, HarmonyType::ThirdAbove); fx (p, MelodySection, "Brass Fanfare Bright"); enh (p, "Epic Loud", 0.5f); } },
        { "Battle - Barbarian Battle", nullptr, [=] (ChordpeggioProcessor& p)
          { scene (p, 9, "Barbarian Warcry", "Barbarian Stomp", 1, "Barbarian Battle", "Barbarian Pound", "War Horns", "Low Brass", "Epic Brass Stabs", "Tuba", 132);
            set (p, "chordStyle", (float) (int) ChordStyle::Power); drums (p, "Barbarian War Drums", "Medieval War Drums");
            evolve (p, DrumsSection, 2, true, Behavior::Percussion); },
          [=] (ChordpeggioProcessor& p) { harmony (p, MelodySection, HarmonyType::FifthAbove); rhythm (p, ChordSection, "Battle Charge");
                                          fx (p, DrumsSection, "Timpani & Toms Thunder"); enh (p, "Epic Loud", 0.6f); } },
        { "Royal - Noble Knight", nullptr, [=] (ChordpeggioProcessor& p)
          { scene (p, 10, "Oath of the Knight", "Knight's Valor", 1, "Noble Knight", "Knight's March Bass", "French Horns", "String Ensemble", "Royal Brass Ensemble", "Cello & Bass Section", 108);
            counter (p, "Knight's Horn Answer", "Imperial Trombones"); drums (p, "Knight's Tournament", "Marching Army Kit");
            evolve (p, MelodySection, 2, true, Behavior::Brass); },
          [=] (ChordpeggioProcessor& p) { harmony (p, MelodySection, HarmonyType::ThirdAbove); rhythm (p, ChordSection, "March"); enh (p, "Wide Cinematic", 0.5f); } },
        // ---- Cozy & magical
        { "Elven - Faerie Forest", nullptr, [=] (ChordpeggioProcessor& p)
          { scene (p, 7, "Faerie Ring Dance", "Faerie Glimmer", 1, "Faerie Forest", "Faerie Skip Bass", "Faerie Ocarina", "Celesta", "Faerie Glow Pad", "Harp Bass", 116);
            counter (p, "Faerie Echo", "Elven Alto Flute"); drums (p, "Faerie Tambourine", "Medieval Folk Kit"); },
          [=] (ChordpeggioProcessor& p) { fx (p, ArpSection, "Elven Shimmer"); fx (p, ChordSection, "Huge Unison Pad"); enh (p, "Crystal Shimmer", 0.45f); } },
        { "Cozy - Wizard's Cottage", nullptr, [=] (ChordpeggioProcessor& p)
          { scene (p, 5, "Wizard's Kettle", "Wizard's Hearth", 1, "Wizard's Cottage", "Cottage Walking Bass", "Elven Flute", "Bard's Lute Bright", "Hearthfire Pad", "Harp Bass", 92);
            counter (p, "Library Whisper", "Bassoon"); drums (p, "Library Clock", "Medieval Folk Kit"); },
          [=] (ChordpeggioProcessor& p) { fx (p, ArpSection, "Small Room"); enh (p, "Warm & Full", 0.5f); } },
        { "Cozy - Magical Library", nullptr, [=] (ChordpeggioProcessor& p)
          { scene (p, 3, "Tomes and Candlelight", "Magical Library Pages", 1, "Magical Library", "Library Steps Bass", "Celesta", "Music Box", "Library Dust Pad", "Harp Bass", 84);
            set (p, "chordStyle", (float) (int) ChordStyle::Pad); counter (p, "Library Whisper", "Hall Strings Soft"); drums (p, "Library Clock", "Dungeon Percussion"); },
          [=] (ChordpeggioProcessor& p) { fx (p, ArpSection, "Dreamy Delay"); enh (p, "Soft Ambient", 0.5f); } },
        // ---- Relaxing ambient: pads with a slow figure floating above
        { "Ambient - Calm Horizon", nullptr, [=] (ChordpeggioProcessor& p) { padArp (p, 0, "Ambient Drift", "Calm Horizon", "Concert Harp", "Calm Horizon Pad", 64); },
          [=] (ChordpeggioProcessor& p) { fx (p, ChordSection, "Wide Unison"); enh (p, "Soft Ambient", 0.5f); } },
        { "Ambient - Floating Isles", nullptr, [=] (ChordpeggioProcessor& p)
          { padArp (p, 7, "Floating Lanterns", "Floating Isles", "Crystal Lyre", "Faerie Glow Pad", 60); mel (p, "Drifting Clouds"); snd (p, MelodySection, "Elven Alto Flute"); set (p, "thru", 0); },
          [=] (ChordpeggioProcessor& p) { fx (p, ArpSection, "Dreamy Delay"); fx (p, MelodySection, "Woodwinds Pastoral"); enh (p, "Soft Ambient", 0.5f); } },
        { "Ambient - Mist over the Lake", nullptr, [=] (ChordpeggioProcessor& p) { padArp (p, 2, "Calm Tide", "Mist over the Lake", "Kantele", "PWM Dusk Pad", 66); },
          [=] (ChordpeggioProcessor& p) { fx (p, ChordSection, "Huge Unison Pad"); enh (p, "Soft Ambient", 0.45f); } },
        { "Ambient - Evening Bells", nullptr, [=] (ChordpeggioProcessor& p) { padArp (p, 9, "Starlight Drift", "Evening Bells", "Spirit Bells", "Hearthfire Pad", 62); },
          [=] (ChordpeggioProcessor& p) { fx (p, ArpSection, "Soft Harp & Bells"); enh (p, "Soft Ambient", 0.4f); } },
        { "Ambient - Sleepy Meadow", nullptr, [=] (ChordpeggioProcessor& p)
          { padArp (p, 4, "Mossy Stones", "Sleepy Meadow", "Fairy Dulcimer", "Sunbeam Pad", 70); counter (p, "Soft Swell Answer", "Hall Strings Soft"); set (p, "thru", 0); },
          [=] (ChordpeggioProcessor& p) { fx (p, CounterSection, "Strings Lush"); enh (p, "Soft Ambient", 0.45f); } },
        { "Ambient - Moonbeam Drift", nullptr, [=] (ChordpeggioProcessor& p) { padArp (p, 11, "Cloud Harbor", "Moonbeam Drift", "Moon Harp", "Witchlight Pad", 58); },
          [=] (ChordpeggioProcessor& p) { fx (p, ArpSection, "Elven Shimmer"); enh (p, "Soft Ambient", 0.5f); } },
        { "Ambient - Lantern Festival", nullptr, [=] (ChordpeggioProcessor& p)
          { padArp (p, 5, "Ambient Drift", "Calm Horizon", "Celesta", "Library Dust Pad", 68); mel (p, "Lantern Glow"); snd (p, MelodySection, "Faerie Ocarina"); set (p, "thru", 0); },
          [=] (ChordpeggioProcessor& p) { harmony (p, MelodySection, HarmonyType::ThirdBelow); enh (p, "Crystal Shimmer", 0.4f); } },
        { "Ambient - Ancient Grove", nullptr, [=] (ChordpeggioProcessor& p)
          { padArp (p, 2, "Mossy Stones", "Oaken Treant", "Kantele", "Ancient Oak Pad", 60); bass (p, "Ambient Root Swell"); snd (p, BassSection, "Sub Drone Bass"); },
          [=] (ChordpeggioProcessor& p) { fx (p, ArpSection, "Elven Shimmer"); enh (p, "Soft Ambient", 0.5f); } },
        { "Ambient - Shimmering Shallows", nullptr, [=] (ChordpeggioProcessor& p) { padArp (p, 7, "Calm Tide", "Floating Isles", "Rune Kalimba", "Shimmer Pad", 66); },
          [=] (ChordpeggioProcessor& p) { fx (p, ArpSection, "Dreamy Delay"); rhythm (p, ChordSection, "Half-Note Swells"); enh (p, "Crystal Shimmer", 0.4f); } },
        // ---- Rhythm and Harmony showcases on earlier scenes
        { "Rhythm - Gallop Low Strings", "Pre-Battle - The Armies Gather", nullptr,
          [=] (ChordpeggioProcessor& p) { rhythm (p, ChordSection, "Gallop"); enh (p, "Punchy", 0.5f); } },
        { "Rhythm - Cinematic Ostinato Pad", "Respite - Starlit Rest", nullptr,
          [=] (ChordpeggioProcessor& p) { rhythm (p, ChordSection, "Cinematic Ostinato"); enh (p, "Wide Cinematic", 0.5f); } },
        { "Rhythm - Tavern Jig Chords", "Tavern - Brewer's Reel", nullptr,
          [=] (ChordpeggioProcessor& p) { rhythm (p, ChordSection, "Jig 6/8"); enh (p, "Warm & Full", 0.45f); } },
        { "Rhythm - Heartbeat Dread", "Spooky - Ghast Hollow", nullptr,
          [=] (ChordpeggioProcessor& p) { rhythm (p, ChordSection, "Heartbeat"); enh (p, "Dungeon Depth", 0.5f); } },
        { "Harmony - Twin Flutes in 3rds", "Elven - Elvenwood Flute", nullptr,
          [=] (ChordpeggioProcessor& p) { harmony (p, MelodySection, HarmonyType::ThirdAbove); enh (p, "Crystal Shimmer", 0.4f); } },
        { "Harmony - Choir of 3rds and 6ths", "Orchestra - Prophecy Cutscene", nullptr,
          [=] (ChordpeggioProcessor& p) { harmony (p, MelodySection, HarmonyType::Choir); enh (p, "Wide Cinematic", 0.45f); } },
        { "Harmony - Power Fifths Brass", "Fanfare - Throne Room", nullptr,
          [=] (ChordpeggioProcessor& p) { harmony (p, MelodySection, HarmonyType::FifthAbove); harmony (p, CounterSection, HarmonyType::OctaveDown); enh (p, "Epic Loud", 0.5f); } },
        { "Harmony - Chord Tone Arp", "Respite - Healing Fountain", nullptr,
          [=] (ChordpeggioProcessor& p) { harmony (p, ArpSection, HarmonyType::ChordToneAbove); enh (p, "Soft Ambient", 0.5f); } },
    };

    // ---- v12: the struck (modal) and granular synth, and songs that build up and wind down
    auto onSynth = [] (ChordpeggioProcessor& p, int section, const char* sound) { snd (p, section, sound); p.setSectionSource (section, false); };
    auto songForm = [] (ChordpeggioProcessor& p, int arrangement)
    {
        // intro 1, verse 2, chorus 3, verse 2, chorus 3, ending 4
        for (int s : { (int) ArpSection, (int) ChordSection, (int) MelodySection, (int) BassSection, (int) CounterSection, (int) DrumsSection })
        {
            set (p, PID::sec (s, "patterns"), 4);
            order (p, s, "1 2 3 2 3 4");
        }
        applyArrangement (p, arrangement);
    };
    const std::vector<V11> v12 = {
        { "Modal - Bell Tower", nullptr, [=] (ChordpeggioProcessor& p) { padArp (p, 9, "Starlight Drift", "Evening Bells", "Modal Church Bell", "Granular Aurora Pad", 62); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Wide Cinematic", 0.4f); } },
        { "Modal - Marimba Village", nullptr, [=] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 7); arp (p, "Overworld"); chords (p, "World Map"); synth (p, "Modal Marimba"); set (p, "bpm", 112); },
          [=] (ChordpeggioProcessor& p) { onSynth (p, ChordSection, "Modal Rosewood Xylophone"); enh (p, "Warm & Full", 0.4f); } },
        { "Modal - Music Box Lullaby", nullptr, [=] (ChordpeggioProcessor& p)
          { resetToDefaults (p); arp (p, "Lute Fingerpicking"); chords (p, "Hero's Dawn"); synth (p, "Modal Music Box");
            snd (p, ChordSection, "Granular Elven Breath"); set (p, "thru", 0); set (p, "chordStyle", (float) (int) ChordStyle::Pad);
            set (p, PID::sec (ChordSection, "velocity"), 0.7f); set (p, "bpm", 80); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Soft Ambient", 0.5f); } },
        { "Modal - Temple of the Gong", nullptr, [=] (ChordpeggioProcessor& p) { padArp (p, 2, "Cloud Harbor", "Mist over the Lake", "Modal Singing Bowl", "Granular Dark Nebula", 56); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Dungeon Depth", 0.4f); } },
        { "Modal - Kalimba Glade", nullptr, [=] (ChordpeggioProcessor& p) { padArp (p, 4, "Elven Shimmer", "Elven City", "Modal Kalimba", "Granular Frozen Choir", 84); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Crystal Shimmer", 0.4f); } },
        { "Modal - Timpani Charge", "Battle - Trumpeting Charge", nullptr,
          [=] (ChordpeggioProcessor& p) { onSynth (p, BassSection, "Modal Concert Timpani"); } },
        { "Granular - Aurora", nullptr, [=] (ChordpeggioProcessor& p) { padArp (p, 0, "Ambient Drift", "Calm Horizon", "Modal Crystal Chimes", "Granular Aurora Pad", 64); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Soft Ambient", 0.5f); } },
        { "Granular - Frozen Time", nullptr, [=] (ChordpeggioProcessor& p) { padArp (p, 11, "Cloud Harbor", "Moonbeam Drift", "Modal Glass Bowl", "Granular Time Stop", 58); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Wide Cinematic", 0.5f); } },
        { "Granular - Spirit Swarm", nullptr, [=] (ChordpeggioProcessor& p) { padArp (p, 1, "Floating Lanterns", "Mist over the Lake", "Granular Glass Rain", "Granular Spirit Swarm", 60); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Dungeon Depth", 0.4f); } },
        { "Granular - Frozen Choir", nullptr, [=] (ChordpeggioProcessor& p) { padArp (p, 9, "Calm Tide", "Evening Bells", "Modal Handbell Choir", "Granular Frozen Choir", 60); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Soft Ambient", 0.5f); } },
        { "Granular - Ghost Whispers", "Spooky - Witch's Hut", nullptr,
          [=] (ChordpeggioProcessor& p) { onSynth (p, ChordSection, "Granular Ghost Whispers"); onSynth (p, ArpSection, "Modal Glass Bowl"); } },
        { "Granular - Shimmer Faerie Forest", "Elven - Faerie Forest", nullptr,
          [=] (ChordpeggioProcessor& p) { onSynth (p, ChordSection, "Granular Shimmer Cloud"); onSynth (p, ArpSection, "Modal Celesta"); } },
        // ---- songs: tracks come in and drop out on certain patterns
        { "Song - Noble Knight (intro to ending)", "Royal - Noble Knight", nullptr, [=] (ChordpeggioProcessor& p) { songForm (p, 1); } },
        { "Song - Faerie Forest Build-up", "Elven - Faerie Forest", nullptr, [=] (ChordpeggioProcessor& p) { songForm (p, 2); } },
        { "Song - Barbarian Battle Breakdown", "Battle - Barbarian Battle", nullptr, [=] (ChordpeggioProcessor& p) { songForm (p, 4); } },
        { "Song - Wizard's Cottage, Melody from 2", "Cozy - Wizard's Cottage", nullptr, [=] (ChordpeggioProcessor& p) { songForm (p, 7); } },
        { "Song - Mummy's Tomb, Arp in 2 and 4", "Spooky - Mummy's Tomb", nullptr, [=] (ChordpeggioProcessor& p) { songForm (p, 6); } },
        { "Song - Trumpeting Charge Fade Out", "Battle - Trumpeting Charge", nullptr, [=] (ChordpeggioProcessor& p) { songForm (p, 8); } },
        { "Song - Witch's Hut Call and Answer", "Spooky - Witch's Hut", nullptr, [=] (ChordpeggioProcessor& p) { songForm (p, 5); } },
        { "Song - Magical Library, Quiet Intro", "Cozy - Magical Library", nullptr, [=] (ChordpeggioProcessor& p) { songForm (p, 3); } },
    };


    // ---- v13: themes for every dice style (monsters, dungeon FX, undead, royal, battle, ambient...), built on the
    // modal bells and plucks, granular pads and song arrangements (tracks come in and drop out)
    struct ThemeDef
    {
        int key, bpm;
        const char *mel, *arp, *prog, *bass, *cnt, *cntSnd, *drm, *kit, *melSnd, *arpSnd, *padSnd, *bassSnd;
        int arrangement;   // -1 = plays straight through
        bool pad;
    };
    auto buildTheme = [=] (ChordpeggioProcessor& p, const ThemeDef& t)
    {
        scene (p, t.key, t.mel, t.arp, 1, t.prog, t.bass, t.melSnd, t.arpSnd, t.padSnd, t.bassSnd, (double) t.bpm);
        if (t.cnt != nullptr) counter (p, t.cnt, t.cntSnd);
        if (t.drm != nullptr) drums (p, t.drm, t.kit);
        if (t.pad) set (p, "chordStyle", (float) (int) ChordStyle::Pad);
        if (t.arrangement >= 0) songForm (p, t.arrangement);
    };
    const std::vector<V11> v13 = {
        { "Undead - Lich King's Crypt", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 2, 84, "Lich King", "Lich Chimes", "Lich's Throne", "Crypt Pedal", "Necromancer's Chant", "Monks Low Chant", "Crypt Ritual", "Dungeon Percussion", "Monks' Chant", "Modal Church Bell", "Undead Choir", "Low Choir Bass", 2, true }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Dungeon Depth", 0.55f); } },
        { "Undead - Dancing Skeletons", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 9, 132, "Skeleton Waltz", "Skeleton Xylophone", "Skeleton Dance", "Skeleton Shuffle", nullptr, nullptr, "Skeleton Clatter", "Dungeon Percussion", "Bassoon Reedy", "Modal Rosewood Xylophone", "Haunted Halls", "Modal Contrabass Pizzicato", 1, false }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Vintage Tape", 0.5f); } },
        { "Undead - Vampire's Masquerade", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 4, 108, "Vampire's Ball", "Vampire Toccata", "Vampire Castle", "Vampire Waltz", "Weeping Viola", "Solo Cello Expressive", nullptr, nullptr, "Solo Violin", "Modal Harpsichord", "Vampire Castle Organ", "Cello & Bass Section", 7, false }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Wide Cinematic", 0.5f); harmony (p, MelodySection, HarmonyType::SixthBelow); } },
        { "Undead - Phantom Ship", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 7, 92, "Ghost Ship", "Wraith Swirl", "Ghost Ship", "Deep Tide", nullptr, nullptr, "Wight Funeral Toll", "Dungeon Percussion", "Sirens Choir", "Modal Fog Bells", "Granular Ghost Whispers", "Sub Drone Bass", 3, true }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Dungeon Depth", 0.5f); } },
        { "Dungeon FX - Dripping Cavern", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 1, 70, "Dripping Cavern", "Echoing Drips", "Echoing Depths", "Dripping Low", nullptr, nullptr, nullptr, nullptr, "FX Water Drip", "Modal Crystal Cave", "Dripping Cavern", "Sub Drone Bass", 2, true }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Dungeon Depth", 0.5f); } },
        { "Dungeon FX - Treasure Vault", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 5, 88, "Treasure Room Door", "Coin Shower", "Treasure Vault", "Labyrinth Walk", "Treasure Shimmer", "FX Gem Sparkle", "Chains & Anvils", "Dungeon Percussion", "Modal Glass Bowl", "FX Gold Coins", "Dragon Hoard Glimmer", "Modal Contrabass Pizzicato", 1, false }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Crystal Shimmer", 0.45f); } },
        { "Dungeon FX - Trap Room", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 10, 112, "Trap Room", "Distant Chains", "Iron Maiden Hall", "Iron Chains", "Chromatic Shadow", "Low Strings Ominous", "Monster Approach", "Dungeon Percussion", "FX Trap Trigger", "Modal Anvil", "Torchlit Corridor", "Cello & Bass Section", 4, false }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Punchy", 0.45f); } },
        { "Dungeon FX - Hidden Rune Door", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 8, 76, "Sealed Door", "Secret Found", "Hidden Rune Door", "Deep Below", nullptr, nullptr, nullptr, nullptr, "FX Secret Passage", "Modal Rune Kalimba", "Glowing Moss Grotto", "Low Choir Bass", 7, true }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Dungeon Depth", 0.45f); } },
        { "Dungeon FX - Torchlit Labyrinth", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 0, 96, "Labyrinth", "Torch Flicker", "Endless Corridors", "Labyrinth Walk", "Creeping Cellos", "Low Strings Ominous", "Dungeon Heartbeat", "Dungeon Percussion", "Oboe", "FX Torch Flicker", "Torchlit Corridors", "Modal Contrabass Pizzicato", 1, false }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Vintage Tape", 0.45f); } },
        { "Monster - Troll Toll Bridge", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 2, 104, "Troll Stomp", "Troll Bridge", "Troll Bridge", "Troll Steps", "Monster Approaches", "Low Strings", "Monster Approach", "Medieval War Drums", "Bassoon Reedy", "Modal Marimba", "Goblin Warrens", "Tuba Section", 1, false }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Punchy", 0.5f); } },
        { "Monster - Spider Queen's Nest", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 3, 120, "Spider Queen", "Spider Legs", "Spider Queen", "Creeping Bass", "Chromatic Shadow", "Tremolo Strings", "Ghoul Heartbeat", "Dungeon Percussion", "Solo Violin", "Modal Harpsichord", "Spider Den", "Modal Contrabass Pizzicato", 7, false }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Dungeon Depth", 0.5f); } },
        { "Monster - Ogre Warlord", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 9, 96, "Ogre's Den", "Ogre Lumber", "Ogre Warlord", "Giant's Footsteps", "Horns Against", "Imperial Trombones", "Cyclops Rampage", "Medieval War Drums", "Low Brass", "Cello Ostinato Marcato", "Battle Choir", "Modal Concert Timpani", 4, false }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Epic Loud", 0.5f); } },
        { "Monster - Wyvern Peaks", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 7, 138, "Wyvern Flight", "Wyvern Dive", "Wyvern Peaks", "Thundering Hooves", "Charging Cellos", "Low Strings", "Battle Drive", "Orchestral Battle Kit", "French Horns", "Spiccato Strings", "Heroic Strings Octaves", "Cello & Bass Section", 2, false }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Wide Cinematic", 0.5f); } },
        { "Monster - Minotaur's Maze", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 11, 108, "Minotaur Maze", "Beast Stalking", "Catacombs", "Labyrinth Walk", "Monster Approaches", "Low Strings Ominous", "Siege Pound", "Medieval War Drums", "War Horns", "Modal Anvil", "Abyssal Rumble", "Tuba Section", 1, false }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Punchy", 0.5f); } },
        { "Monster - Hydra Battle", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 2, 148, "Hydra Heads", "Dragon's Breath", "Hydra Battle", "Boss Riff", "War Choir Counter", "Battle Choir", "Boss Battle", "Orchestral Battle Kit", "Heroic Lead", "Spiccato Strings", "Battle Choir", "Low Brass", 4, false }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Epic Loud", 0.6f); harmony (p, MelodySection, HarmonyType::FifthAbove); } },
        { "Monster - Kraken from the Deep", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 5, 90, "Beast Approaches", "Kraken Rising", "Kraken's Deep", "Abyss Rumble", nullptr, nullptr, "Epic Toms", "Orchestral Battle Kit", "Wyrm Cello", "Modal Temple Gong", "Granular Dark Nebula", "Sub Drone Bass", 2, true }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Dungeon Depth", 0.55f); } },
        { "Monster - Golem Awakens", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 4, 92, "The Golem Rises", "Golem Awakens", "Stone Golem", "Golem Steps", nullptr, nullptr, "Golem Footfalls", "Medieval War Drums", "Low Brass", "Modal Steel Plate Clang", "Ancient Drone", "Modal Concert Timpani", 2, false }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Epic Loud", 0.45f); } },
        { "Monster - Werewolf Moonrise", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 9, 126, "Howl at the Moon", "Werewolf Moonrise", "Werewolf Hunt", "Werewolf Chase Bass", "Creeping Cellos", "Low Strings Ominous", "Werewolf Pounce", "Orchestral Battle Kit", "Solo Cello", "Spiccato Strings", "Witchlight Pad", "Cello & Bass Section", 7, false }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Punchy", 0.5f); } },
        { "Monster - Lizardmen Ambush", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 6, 118, "Lizardman Warcry", "Lizardmen Ambush", "Lizardmen Swamp", "Swamp Slither Bass", nullptr, nullptr, "Lizardmen Drums", "Medieval Folk Kit", "Bassoon Reedy", "Modal Marimba", "Swamp Mist Pad", "Modal Contrabass Pizzicato", 6, false }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Vintage Tape", 0.5f); } },
        { "Monster - Cyclops Cave", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 0, 100, "Cyclops Charge", "Cyclops Stomp", "Cyclops Cave", "Giant's Footfall", "Horns Against", "Imperial Trombones", "Cyclops Rampage", "Medieval War Drums", "Low Brass", "Low Strings", "Abyssal Rumble", "Modal Concert Timpani", 4, false }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Epic Loud", 0.5f); } },
        { "Monster - Gorgon's Lair", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 3, 96, "Gorgon's Stare", "Gorgon Serpents", "Gorgon's Lair", "Gorgon Coil Bass", nullptr, nullptr, "Gorgon Rattle", "Dungeon Percussion", "Oboe", "Modal Glass Bowl", "Dark Matter Pad", "Cello & Bass Section", 7, false }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Dungeon Depth", 0.5f); } },
        { "Monster - Treant Awakening", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 7, 76, "Treant's Slow Song", "Treant Awakening", "Oaken Treant", "Treant Roots", nullptr, nullptr, "Treant Footsteps", "Medieval War Drums", "Wyrm Cello", "Modal Kantele", "Ancient Oak Pad", "Low Choir Bass", 2, false }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Wide Cinematic", 0.5f); } },
        { "Monster - Dragon's Hoard Fury", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 2, 144, "Dragon's Fury", "Dragon Fire", "Dragon's Lair", "Siege Hammer", "War Choir Counter", "Battle Choir", "Boss Battle", "Orchestral Battle Kit", "War Horns", "Spiccato Strings", "Battle Choir", "Tuba Section", 1, false }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Epic Loud", 0.6f); } },
        { "Monster - Swamp Bog Lurker", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 5, 88, "Bog Lurker", "Swamp Bubbles", "Swamp Creature", "Swamp Creep", nullptr, nullptr, "Swamp Thump", "Dungeon Percussion", "Bassoon", "FX Potion Bubble", "Swamp Mist Pad", "Sub Drone Bass", 7, false }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Vintage Tape", 0.5f); } },
        { "Royal - Coronation Day", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 2, 100, "Coronation Theme", "Coronation", "Grand Coronation", "Coronation Steps", "Herald's Answer", "French Horns", "Coronation Timpani", "Marching Army Kit", "Royal Trumpets", "Modal Tubular Bells", "Coronation Organ", "Tuba", 2, false }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Wide Cinematic", 0.5f); harmony (p, MelodySection, HarmonyType::ThirdAbove); } },
        { "Royal - Midnight Ballroom", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 7, 112, "Noble Court Dance", "Ballroom Glide", "Palace Ballroom", "Minuet Bass", "Queen's Viola", "Violins Legato", nullptr, nullptr, "Solo Violin", "Modal Harpsichord", "Court Strings", "Modal Contrabass Pizzicato", 7, false }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Bright & Clear", 0.45f); } },
        { "Royal - Queen's Garden Party", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 5, 92, "Queen's Grace", "Queen's Garden", "Queen's Garden", "Stately Walk", "Processional Bassoon", "Bassoon", nullptr, nullptr, "Flute", "Modal Concert Harp", "Court Strings", "Cello & Bass Section", 1, false }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Polish", 0.45f); } },
        { "Royal - Knight's Tournament Day", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 10, 126, "Herald of the Crown", "Herald Calls", "Royal Tournament", "Royal March", "Horn Echo Fanfare", "French Horns", "Knight's Tournament", "Marching Army Kit", "Fanfare Trumpets Bright", "Spiccato Strings", "Royal Brass Ensemble", "Tuba Section", 1, false }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Epic Loud", 0.45f); harmony (p, MelodySection, HarmonyType::FifthAbove); } },
        { "Battle - Siege of the Citadel", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 9, 140, "Siege March", "Siege Engine", "Siege of the Citadel", "Siege Hammer", "Low Strings Brace", "Low Strings", "Siege Pound", "Medieval War Drums", "War Horns", "Cello Ostinato Marcato", "Battle Choir", "Modal Concert Timpani", 2, false }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Epic Loud", 0.55f); } },
        { "Battle - Lancers at Full Gallop", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 2, 156, "Charge!", "Cavalry Charge", "Cavalry Charge", "Cavalry", "Horn Stabs Against", "French Horns", "Cavalry Gallop", "Orchestral Battle Kit", "Fanfare Trumpets Bright", "Spiccato Strings", "Heroic Strings Octaves", "Cello & Bass Section", 4, false }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Punchy", 0.55f); rhythm (p, ChordSection, "Gallop"); } },
        { "Boss - The Dark Lord Rises", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 1, 150, "Boss Theme", "Demon Lord", "The Dark Lord Rises", "Boss Phase Two", "War Choir Counter", "Imperial Trombones", "Boss Battle", "Orchestral Battle Kit", "Battle Choir", "Pipe Organ", "Dark Cathedral", "Low Brass", 1, false }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Epic Loud", 0.6f); } },
        { "Heroic - Legend Begins", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 0, 112, "Legend Begins", "Journey Begins", "Legend Reborn", "Running Bass", "Rising Answer", "Violins Legato", "Heroic Halftime", "Orchestral Battle Kit", "French Horns", "Modal Concert Harp", "String Ensemble", "Cello & Bass Section", 2, false }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Wide Cinematic", 0.5f); } },
        { "Tavern - Mead Hall Night", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 7, 138, "One More Round", "Tankard Strum", "Mead Hall Chorus", "Oompah Tavern", "Squeezebox Answer", "Goblin Squeezebox", "Mead Hall Thump", "Medieval Folk Kit", "Tavern Fiddle", "Modal Lute Bright", "Tavern Accordion", "Modal Contrabass Pizzicato", 2, false }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Warm & Full", 0.5f); } },
        { "Village - Harvest Festival", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 2, 120, "Harvest Dance", "Maypole Dance", "Harvest Festival", "Folk Bounce", "Second Recorder", "Recorder", "Market Day", "Medieval Folk Kit", "Tin Whistle", "Modal Hammered Dulcimer", "Hurdy-Gurdy Drone", "Modal Harp Bass", 1, false }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Warm & Full", 0.45f); } },
        { "Elven - Moon Elf Sanctum", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 4, 84, "Moonlit Grove Song", "Moonwell", "Moon Elf Sanctum", "Floating Fifths", "Moonlight Descant", "Elven Voices", "Faerie Tambourine", "Medieval Folk Kit", "Elven Alto Flute", "Modal Moon Harp", "Granular Elven Breath", "Modal Harp Bass", 2, false }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Crystal Shimmer", 0.5f); } },
        { "Magic - Wizard's Tower", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 9, 100, "Wizard's Tower", "Arcane Tower", "Wizard's Tower", "Library Steps Bass", "Treasure Shimmer", "Modal Glockenspiel", "Library Clock", "Medieval Folk Kit", "Clarinet", "Modal Celesta", "Sorcerer's Haze", "Modal Contrabass Pizzicato", 7, false }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Crystal Shimmer", 0.5f); } },
        { "Magic - Spell Duel", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 11, 132, "Arcane Theme", "Arcane Missiles", "Arcane Ritual", "Driving Eighths", "Chromatic Shadow", "Tremolo Strings", "Trailer Hits", "Orchestral Battle Kit", "Ethereal Choir", "FX Arcane Missile", "Granular Shimmer Cloud", "Low Brass", 4, false }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Wide Cinematic", 0.5f); } },
        { "Cutscene - Prophecy Revealed", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 2, 76, "The Prophecy", "Slow Revelation", "Prophecy Revealed", "Cutscene Swell", "Memory Theme", "Violins Legato", "Cinematic Build", "Orchestral Battle Kit", "Boy Soprano", "Modal Celesta", "Celestial Choir Pad", "Low Choir Bass", 2, true }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Wide Cinematic", 0.55f); } },
        { "Ambient - Crystal Grotto", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 4, 64, nullptr, "Glowing Crystals", "Crystal Grotto", "Slow Tide", nullptr, nullptr, nullptr, nullptr, "Elven Alto Flute", "Modal Crystal Chimes", "Granular Aurora Pad", "Sub Drone Bass", -1, true }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Crystal Shimmer", 0.45f); } },
        { "Ambient - Starlit Camp", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 9, 62, "Drifting Clouds", "Starlight Drift", "Starlit Camp", "Ambient Root Swell", nullptr, nullptr, nullptr, nullptr, "Elven Alto Flute", "Modal Kalimba", "Granular Frozen Choir", "Modal Harp Bass", -1, true }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Soft Ambient", 0.5f); } },
        { "Ambient - Temple Garden Rain", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 7, 66, nullptr, "Fountain Ripples", "Temple Garden", "Soft Root Fifth", nullptr, nullptr, "Ambient Mallet Pulse", "Medieval Folk Kit", "Flute", "Modal Glass Bowl", "Granular Time Stop", "Sub Drone Bass", -1, true }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Soft Ambient", 0.5f); } },
        { "Ambient - Frozen Peaks", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 11, 60, "Frozen Path", "Ice Palace", "Frozen Peaks", "Deep Tide", nullptr, nullptr, nullptr, nullptr, "Shepherd's Pipe", "Modal Glockenspiel", "Frost Bloom Pad", "Low Choir Bass", -1, true }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Crystal Shimmer", 0.5f); } },
        { "Ambient - Ancient Ruins Dusk", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 2, 58, nullptr, "Ancient Pulse", "Misty Ruins", "Distant Tolling", nullptr, nullptr, nullptr, nullptr, "Flute", "Modal Singing Bowl", "Ancient Ruins Pad", "Sub Drone Bass", -1, true }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Soft Ambient", 0.5f); } },
        { "Cozy - Potion Shop", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 0, 96, "Potion Brewing", "Merchant's Jingle", "Loot Shop", "Shopkeeper Stroll", "Library Whisper", "Bassoon", "Shop Bell Shuffle", "Medieval Folk Kit", "Clarinet", "Modal Music Box", "Library Dust Pad", "Modal Contrabass Pizzicato", 1, false }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Warm & Full", 0.5f); } },
        { "Treasure - Quest Complete Fanfare", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 7, 120, "Quest Complete", "Golden Hoard", "Triumphant Return", "Royal Steps", "Victory Descant", "French Horns", "Fanfare Snare Roll", "Marching Army Kit", "Victory Brass", "Modal Glockenspiel", "Royal Brass Ensemble", "Tuba", 2, false }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Bright & Clear", 0.5f); } },
        { "Sea - Sails at Dawn", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 2, 110, "Sea Shanty", "Sails at Dawn", "Open Sea", "Jig Bass", "Sky Ship Descant", "Flute", "Airship Deck", "Medieval Folk Kit", "Bard's Fiddle", "Modal Kantele", "Ocean of Stars", "Cello & Bass Section", 1, false }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Wide Cinematic", 0.45f); } },
        { "Sorrow - Fallen Comrade", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 9, 66, "Fallen Hero's Lament", "Lullaby Harp", "Fallen Comrade", "Root Swell", "Requiem Line", "Violins Legato", nullptr, nullptr, "Solo Cello", "Modal Concert Harp", "Hall Strings Soft", "Cello & Bass Section", -1, false }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Soft Ambient", 0.5f); } },
        { "Baroque - Fugue for the Court", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 2, 104, "Little Fugue", "Toccata Run", "Circle of Fifths Prelude", "Walking Continuo", "Imitation at the Fifth", "Violins Legato", nullptr, nullptr, "Baroque Recorder", "Modal Harpsichord", "Chamber Organ", "Cello & Bass Section", 7, false }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Bright & Clear", 0.45f); } },
        { "Desert - Silk Road Caravan", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 4, 104, "Desert Caravan", "Silk Road Caravan", "Sultan's Palace", "Lute Bass", nullptr, nullptr, "Folk Dance", "Medieval Folk Kit", "Oboe", "Modal Hammered Dulcimer", "Desert Tomb Pad", "Modal Contrabass Pizzicato", 1, false }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Warm & Full", 0.5f); } },
        { "Spooky - Witch's Cauldron Night", nullptr, [=] (ChordpeggioProcessor& p) { buildTheme (p, { 9, 100, "Witch's Brew", "Witch's Cauldron", "Witch's Hut", "Cauldron Bubble Bass", "Witch's Cackle Answer", "Bassoon", "Witch's Hut Knocks", "Dungeon Percussion", "Glass Harmonica", "Modal Celesta", "Witchlight Pad", "Modal Contrabass Pizzicato", 2, false }); },
          [=] (ChordpeggioProcessor& p) { enh (p, "Vintage Tape", 0.5f); } },
    };

    static const std::vector<FactoryPreset> all = [&]
    {
        std::vector<FactoryPreset> v;
        for (auto& f : presets)
        {
            auto base = f.apply;
            v.push_back ({ f.name, [base] (ChordpeggioProcessor& p) { base (p); p.applyAutoSoundSources(); } });
        }
        for (auto& e : extra)
        {
            std::function<void (ChordpeggioProcessor&)> base;
            for (auto& f : v) if (f.name == e.from) base = f.apply;
            jassert (base != nullptr);
            if (base == nullptr) continue;
            auto post = e.post;
            v.push_back ({ e.name, [base, post] (ChordpeggioProcessor& p) { base (p); post (p); } });
        }
        for (auto* list : { &v11, &v12, &v13 })
        for (auto& e : *list)
        {
            std::function<void (ChordpeggioProcessor&)> base;
            if (e.from != nullptr) { for (auto& f : v) if (f.name == e.from) base = f.apply; }
            else { auto b = e.build; base = [b] (ChordpeggioProcessor& p) { b (p); p.applyAutoSoundSources(); }; }
            jassert (base != nullptr);
            if (base == nullptr) continue;
            auto post = e.post;
            v.push_back ({ e.name, [base, post] (ChordpeggioProcessor& p) { base (p); post (p); } });
        }
        return v;
    }();
    return all;
}

// ============================================================================ dice
namespace
{
template <typename T> const T& pick (const std::vector<T>& v, std::mt19937& rng)
{
    return v[std::uniform_int_distribution<size_t> (0, v.size() - 1) (rng)];
}
float frand (std::mt19937& rng, float lo, float hi) { return std::uniform_real_distribution<float> (lo, hi) (rng); }
int irand (std::mt19937& rng, int lo, int hi) { return std::uniform_int_distribution<int> (lo, hi) (rng); }
bool chance (std::mt19937& rng, float p) { return frand (rng, 0.0f, 1.0f) < p; }

juce::String randomSound (ChordpeggioProcessor& p, int section, std::initializer_list<const char*> cats, std::mt19937& rng)
{
    std::vector<const SynthPreset*> pool;
    for (auto& sp : synthPresets())
        for (auto* c : cats)
            if (juce::String (sp.category) == c) pool.push_back (&sp);
    if (pool.empty()) return {};
    // a VST plays this section (its own or the shared one): the dice leave the instrument alone
    if (p.sectionUsesVst (section)) return "keeps " + p.sectionSoundLabel (section);
    auto* sp = pool[(size_t) irand (rng, 0, (int) pool.size() - 1)];
    p.setSectionSynthByName (section, sp->name);   // v13: bells and plucks on the modal synth
    return p.getSectionSynthName (section);
}

void randomKnobs (ChordpeggioProcessor& p, int section, std::mt19937& rng)
{
    auto id = [section] (const char* n) { return PID::sec (section, n); };
    set (p, id ("enabled"), 1);
    set (p, id ("octave"), (float) (chance (rng, 0.7f) ? 0 : irand (rng, -1, 1)));
    set (p, id ("velocity"), section == ChordSection ? frand (rng, 0.6f, 0.85f) : frand (rng, 0.75f, 1.05f));
    set (p, id ("gate"), section == ChordSection ? frand (rng, 0.85f, 1.05f) : frand (rng, 0.55f, 1.0f));
    set (p, id ("density"), chance (rng, 0.5f) ? 1.0f : frand (rng, 0.75f, 1.35f));
    set (p, id ("noteLen"), chance (rng, 0.75f) ? 0.0f : (float) irand (rng, 1, (int) NoteLength::Random));
    set (p, id ("rests"), chance (rng, 0.55f) ? 0.0f : frand (rng, 0.05f, 0.3f));
    set (p, id ("accents"), chance (rng, 0.4f) ? 0.0f : frand (rng, 0.1f, 0.5f));
    set (p, id ("range"), (float) (chance (rng, 0.65f) ? 0 : irand (rng, -1, 1)));
    set (p, id ("seed"), (float) irand (rng, 1, 9999));
    if (section == ChordSection) set (p, id ("rests"), 0.0f);   // chord rests are rarely wanted
}

bool inCat (const char* cat, std::initializer_list<const char*> cats)
{
    for (auto* c : cats) if (juce::String (cat) == c) return true;
    return false;
}

// ---- v13: dice styles. Each style says which categories each track's patterns come from, which sounds
// play them ('|' separated: a synth category or a sound name), the tempo range and the enhancer flavour.
struct DiceStyle
{
    const char* name;
    const char *mel, *cnt, *arp, *prog, *bass, *drums;          // pattern categories
    const char *melSnd, *arpSnd, *padSnd, *bassSnd, *cntSnd;    // sounds
    const char* kits;                                           // drum kits ("" = no drums)
    int bpmLo, bpmHi;
    const char* enh;
    float pMel, pCnt, pBass, pDrums, pPad;                      // chance each track plays; chance of a held pad
};

const std::vector<DiceStyle>& diceStyles()
{
    static const std::vector<DiceStyle> s = {
        { "Random (any style)", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, 66, 156, nullptr, 1, 1, 1, 1, 0 },
        { "Undead & Haunted",
          "Undead & Haunted|Spooky & Cursed", "Dungeon & Dark|Spooky & Cursed|Sorrow & Lament", "Dungeon & Undead|Spooky & Undead|Choir & Chant",
          "Dungeon & Undead|Spooky & Undead", "Undead & Haunted|Undead & Monsters|Sustained & Pedal", "Dungeon & Undead|Spooky & Undead",
          "Monks' Chant|Sirens Choir|Oboe|Solo Cello|Glass Harmonica|Bassoon Reedy",
          "Modal Fog Bells|Modal Bone Chimes|Modal Church Bell|Modal Glass Bowl|Modal Harpsichord|Modal Music Box|Tremolo Strings",
          "Undead Choir|Crypt Wind|Haunted Halls|Lich Throne|Catacomb Drone|Granular Ghost Whispers|Granular Dark Nebula",
          "Low Choir Bass|Sub Drone Bass|Cello & Bass Section|Modal Contrabass Pizzicato",
          "Solo Cello Expressive|Low Strings Ominous|Bassoon|FX Ghoul Moan|FX Wight Whisper",
          "Dungeon Percussion", 60, 96, "Dungeon Depth|Vintage Tape", 0.85f, 0.5f, 0.8f, 0.55f, 0.5f },
        { "Dungeon FX",
          "Dungeon Motifs|Treasure & Victory", "Dungeon & Dark", "Dungeon Ambience|Dark & Dungeon|Treasure & Loot",
          "Dungeon Ambience|Dark & Dungeon|Drones", "Dungeon & Dark|Sustained & Pedal", "Dungeon & Undead",
          "Treasure & Dungeon FX|Modal Glass Bowl|Modal Crystal Chimes|Oboe",
          "Treasure & Dungeon FX|Modal Crystal Cave|Modal Bone Chimes|Modal Rune Kalimba|Modal Kalimba",
          "Dungeon Depths|Dripping Cavern|Torchlit Corridor|Echoing Cavern Wind|Glowing Moss Grotto|Underground Lake|Granular Dust Motes|Granular Glass Rain",
          "Sub Drone Bass|Low Choir Bass|Modal Contrabass Pizzicato",
          "Treasure & Dungeon FX|Low Strings Ominous",
          "Dungeon Percussion", 56, 92, "Dungeon Depth|Crystal Shimmer", 0.6f, 0.5f, 0.6f, 0.4f, 0.7f },
        { "Monster Lair",
          "Monster Lair|Monster Intros", "Dungeon & Dark|Battle Counterlines", "Monster Lair|Monster Intros|Battle & Boss",
          "Monster Lair|Monster Intros|Boss", "Monster Lair|Undead & Monsters|Battle Ostinato", "Monster Intros|Battle & War",
          "Low Brass|War Horns|Wyrm Cello|Bassoon Reedy|Monster & Undead FX",
          "Spiccato Strings|Cello Ostinato Marcato|Modal Anvil|Modal Temple Gong|Low Strings Ominous|Monster & Undead FX",
          "Abyssal Rumble|Spider Den|Goblin Warrens|Dark Matter Pad|Swamp Mist Pad|Granular Dark Nebula|Battle Choir",
          "Tuba Section|Cello & Bass Section|Sub Drone Bass|Modal Concert Timpani",
          "Imperial Trombones|Low Strings|Monster & Undead FX",
          "Medieval War Drums|Orchestral Battle Kit|Dungeon Percussion", 84, 140, "Punchy|Epic Loud|Dungeon Depth", 0.9f, 0.5f, 0.9f, 0.85f, 0.3f },
        { "Spooky & Cursed",
          "Spooky & Cursed|Undead & Haunted", "Spooky & Cursed|Sorrow & Lament", "Spooky & Cursed|Spooky & Undead|Celesta & Music Box",
          "Spooky & Cursed|Spooky & Undead|Magic & Mystery", "Spooky & Cursed|Undead & Haunted", "Spooky & Cursed|Spooky & Undead",
          "Glass Harmonica|Solo Violin|Oboe|Sirens Choir|FX Witch Cauldron",
          "Modal Music Box|Modal Celesta|Modal Glockenspiel|Modal Harpsichord|Modal Spirit Bells|Wisp Lantern Glass",
          "Witchlight Pad|Swamp Mist Pad|Haunted Halls|Ghostly Whispers|Granular Ghost Whispers|Sorcerer's Haze",
          "Modal Contrabass Pizzicato|Sub Drone Bass|Cello & Bass Section",
          "Bassoon|Solo Cello Expressive|Tremolo Strings",
          "Dungeon Percussion", 72, 120, "Vintage Tape|Dungeon Depth", 0.9f, 0.5f, 0.8f, 0.6f, 0.3f },
        { "Royal Court",
          "Royal Fanfares|Baroque", "Royal & Noble|Heroic Counterlines", "Royal Court|Brass & Fanfare|Baroque",
          "Kingdom & Royal|Royal Pageantry", "Marching & Royal|Courtly Dances", "Marching & Royal|Royal & Ceremonial",
          "Royal Trumpets|Trumpet Herald|French Horns|Solo Violin|Knight's Horn",
          "Modal Harpsichord|Court Strings|Modal Concert Harp|Spiccato Strings|Modal Tubular Bells",
          "Court Strings|Coronation Organ|String Ensemble|Royal Brass Ensemble|Cathedral Choir",
          "Cello & Bass Section|Tuba|Modal Contrabass Pizzicato",
          "French Horns|Imperial Trombones|Horn Section Warm|Violins Legato",
          "Marching Army Kit", 84, 120, "Wide Cinematic|Bright & Clear|Polish", 0.95f, 0.6f, 0.85f, 0.75f, 0.2f },
        { "Battle & War",
          "Battle Calls|Heroes & Battle|Heroic Themes", "Battle Counterlines", "Battle Rhythms|Battle & Boss|Strings Ostinato",
          "War & Battle|Battle", "Battle Ostinato|Gallop & Chase", "Battle & War|Battle Drums",
          "War Horns|Fanfare Trumpets Bright|Heroic Lead|French Horns|Battle Choir",
          "Spiccato Strings|Cello Ostinato Marcato|Epic Brass Stabs|Modal Anvil|Low Strings",
          "Battle Choir|Heroic Strings Octaves|Royal Brass Ensemble|Brass Swell|String Ensemble",
          "Tuba Section|Cello & Bass Section|Modal Concert Timpani|Low Brass",
          "Imperial Trombones|French Horns|Low Strings",
          "Orchestral Battle Kit|Medieval War Drums", 120, 160, "Epic Loud|Punchy", 0.95f, 0.6f, 0.95f, 0.95f, 0.1f },
        { "Boss Fight",
          "Monster Intros|Battle Calls", "Battle Counterlines|Dungeon & Dark", "Battle & Boss",
          "Boss", "Battle Ostinato|Undead & Monsters", "Battle Drums|Monster Intros",
          "Battle Choir|War Horns|Low Brass|Pipe Organ|Solo Violin",
          "Spiccato Strings|Tremolo Strings|Modal Anvil|Pipe Organ|Epic Brass Stabs",
          "Dark Cathedral|Vampire Castle Organ|Battle Choir|Lich Throne|Granular Dark Nebula",
          "Tuba Section|Sub Drone Bass|Modal Concert Timpani",
          "Imperial Trombones|Low Strings Ominous",
          "Orchestral Battle Kit|Medieval War Drums", 130, 170, "Epic Loud|Dungeon Depth", 0.95f, 0.6f, 0.95f, 0.95f, 0.1f },
        { "Heroic Adventure",
          "Heroic Themes|Cutscene Themes", "Heroic Counterlines|Wonder & Adventure", "Overworld & Adventure|Strings Ostinato|Harp & Lyre",
          "Adventure & Overworld|Heroic", "Walking & Folk|Marching & Royal|Gallop & Chase", "Adventure|Cinematic",
          "Heroic Lead|French Horns|Solo Horn Call|Violins Legato|Elven Flute",
          "Modal Concert Harp|Modal Pizzicato|Spiccato Strings|Modal Marimba|Modal Celesta",
          "String Ensemble|Heroic Strings Octaves|Sunrise Over the Kingdom|Cutscene Strings Swell|Horn Section Warm",
          "Cello & Bass Section|Modal Contrabass Pizzicato|Tuba",
          "French Horns|Violins Legato|Flute|Clarinet",
          "Orchestral Battle Kit|Marching Army Kit", 96, 140, "Wide Cinematic|Bright & Clear|Polish", 0.95f, 0.6f, 0.9f, 0.8f, 0.2f },
        { "Tavern & Village",
          "Tavern & Village|Shops & Merchants", "Tavern & Village", "Tavern|Lute & Bard|Medieval Dances|Town & Village",
          "Tavern|Peaceful & Village|Medieval & Modal", "Walking & Folk|Tavern & Village|Courtly Dances", "Tavern|Tavern & Folk",
          "Tavern Fiddle|Bard's Fiddle|Tin Whistle|Recorder|Shepherd's Pipe|Tavern Accordion",
          "Modal Lute|Modal Lute Bright|Modal Mandolin|Modal Hammered Dulcimer|Modal Kantele",
          "Tavern Accordion|Hurdy-Gurdy Drone|Fireside Piano|Hearthfire Pad|Bagpipe Drone",
          "Modal Contrabass Pizzicato|Cello & Bass Section|Modal Harp Bass",
          "Tavern Fiddle|Recorder|Bassoon|Goblin Squeezebox",
          "Medieval Folk Kit", 100, 150, "Warm & Full|Vintage Tape", 0.95f, 0.55f, 0.85f, 0.85f, 0.1f },
        { "Elven & Mystic",
          "Elven & Mystic|Elven Forest", "Elven & Mystic", "Elven & Mystic|Harp & Lyre|Sea, Sky & Ice",
          "Mystic & Elven|Wonder & Magic", "Sustained & Pedal|Ambient & Cutscene", "Rest & Respite|Adventure",
          "Elven Flute|Elven Alto Flute|Elven Voices|Sylvan Panpipes|Faerie Ocarina",
          "Modal Moon Harp|Modal Elven Lute|Modal Crystal Lyre|Modal Elven Zither|Modal Fairy Dulcimer|Modal Celesta",
          "Elven Pad|Faerie Glow Pad|Elysian Fields Pad|Ancient Oak Pad|Granular Elven Breath|Granular Aurora Pad|Elven Voices",
          "Modal Harp Bass|Cello & Bass Section|Sub Drone Bass",
          "Elven Alto Flute|Hall Strings Soft|Clarinet",
          "Medieval Folk Kit", 72, 110, "Crystal Shimmer|Wide Cinematic|Soft Ambient", 0.9f, 0.5f, 0.6f, 0.35f, 0.5f },
        { "Magic & Spells",
          "Magic & Spells|Elven & Mystic", "Wonder & Adventure|Elven & Mystic", "Magic FX|Celesta & Music Box",
          "Magic & Mystery|Wonder & Magic", "Sustained & Pedal|Ambient & Cutscene", "Cinematic|Rest & Respite",
          "Magic Sound Effects|Modal Crystal Chimes|Elven Voices|Wisp Lantern Glass",
          "Magic Sound Effects|Spells & Combat FX|Modal Glockenspiel|Modal Crystal Cave|Modal Spirit Bells",
          "Sorcerer's Haze|Shimmer Pad|Dreamweaver Pad|Granular Shimmer Cloud|Granular Time Stop|Starfall Pad",
          "Sub Drone Bass|Modal Harp Bass|Low Choir Bass",
          "Ethereal Choir|Elven Alto Flute|FX Magical Aura",
          "Dungeon Percussion", 70, 120, "Crystal Shimmer|Wide Cinematic", 0.8f, 0.5f, 0.6f, 0.4f, 0.5f },
        { "Cutscene & Cinematic",
          "Cutscene Themes|Laments & Lullabies", "Ambient & Cutscene|Wonder & Adventure", "Ambient & Cutscene|Strings Ostinato",
          "Cutscene & Ambient", "Ambient & Cutscene|Sustained & Pedal", "Cinematic",
          "Solo Cello|Solo Violin|Boy Soprano|Solo Horn Call|Ethereal Choir",
          "Modal Concert Harp|Modal Celesta|Spiccato Strings|Modal Moon Harp",
          "Cutscene Strings Swell|Memory Flashback|Dream Sequence|Celestial Choir Pad|Ocean of Stars|Granular Aurora Pad",
          "Cello & Bass Section|Low Choir Bass|Sub Drone Bass",
          "Violins Legato|French Horns|Ethereal Choir",
          "Orchestral Battle Kit", 64, 100, "Wide Cinematic|Soft Ambient", 0.9f, 0.55f, 0.75f, 0.4f, 0.5f },
        { "Relaxing Ambient",
          "Relaxing Ambient|Rest & Respite|Laments & Lullabies", "Relaxing Ambient|Rest & Respite|Ambient & Cutscene",
          "Relaxing Ambient|Ambient & Cutscene|Rest & Respite", "Relaxing Ambient|Rest & Respite|Cutscene & Ambient",
          "Relaxing Ambient|Ambient & Cutscene|Sustained & Pedal", "",
          "Elven Alto Flute|Flute|Hall Strings Soft|Ethereal Choir",
          "Modal Kalimba|Modal Concert Harp|Modal Music Box|Modal Glass Bowl|Modal Crystal Chimes|Modal Kantele",
          "Calm Horizon Pad|Granular Aurora Pad|Granular Frozen Choir|Granular Time Stop|Elysian Fields Pad|Sunbeam Pad|Fountain Mist Pad|Warm Analog Pad",
          "Sub Drone Bass|Modal Harp Bass",
          "Elven Alto Flute|Hall Strings Soft",
          "", 56, 80, "Soft Ambient|Crystal Shimmer", 0.55f, 0.3f, 0.4f, 0.0f, 0.9f },
        { "Cozy & Magical",
          "Cozy & Magical|Shops & Merchants|Laments & Lullabies", "Cozy & Magical|Rest & Respite", "Cozy & Magical|Celesta & Music Box|Town & Village",
          "Cozy & Magical|Peaceful & Village|Rest & Respite", "Cozy & Magical|Walking & Folk", "Rest & Respite|Tavern & Folk",
          "Elven Flute|Clarinet|Bassoon|Faerie Ocarina|Recorder",
          "Modal Celesta|Modal Music Box|Modal Kalimba|Modal Marimba|Modal Glockenspiel|Modal Lute",
          "Hearthfire Pad|Library Dust Pad|Fireside Piano|Warm Analog Pad|Granular Elven Breath",
          "Modal Contrabass Pizzicato|Modal Harp Bass",
          "Bassoon|Clarinet|Hall Strings Soft",
          "Medieval Folk Kit", 80, 112, "Warm & Full|Soft Ambient", 0.9f, 0.5f, 0.8f, 0.5f, 0.3f },
        { "Treasure & Victory",
          "Treasure & Victory|Royal Fanfares", "Heroic Counterlines|Royal & Noble", "Treasure & Loot|Brass & Fanfare|Celesta & Music Box",
          "Treasure & Loot|Heroic", "Marching & Royal", "Royal & Ceremonial|Marching & Royal",
          "Victory Brass|Royal Trumpets|Fanfare Trumpets Bright|Modal Glockenspiel",
          "Modal Glockenspiel|Modal Celesta|FX Gold Coins|FX Gem Sparkle|Modal Crystal Chimes|Modal Concert Harp",
          "Royal Brass Ensemble|String Ensemble|Celestial Choir Pad|Brass Swell",
          "Tuba|Cello & Bass Section",
          "French Horns|Imperial Trombones",
          "Marching Army Kit|Orchestral Battle Kit", 100, 140, "Bright & Clear|Epic Loud", 0.95f, 0.5f, 0.85f, 0.8f, 0.2f },
        { "Sea, Sky & Travel",
          "Sea & Travel|Heroic Themes", "Wonder & Adventure", "Sea, Sky & Ice|Overworld & Adventure",
          "Sea, Sky & Ice|Adventure & Overworld", "Walking & Folk|Sustained & Pedal", "Adventure",
          "Tin Whistle|Bard's Fiddle|Solo Horn Call|Flute|Shepherd's Pipe",
          "Modal Concert Harp|Modal Kantele|Modal Hammered Dulcimer|Modal Pizzicato",
          "Ocean of Stars|Frozen Wastes|Frost Bloom Pad|Misty Vale|String Ensemble",
          "Cello & Bass Section|Modal Contrabass Pizzicato",
          "French Horns|Clarinet|Violins Legato",
          "Medieval Folk Kit|Orchestral Battle Kit", 88, 126, "Wide Cinematic|Bright & Clear", 0.95f, 0.5f, 0.8f, 0.6f, 0.3f },
        { "Sorrow & Lament",
          "Laments & Lullabies", "Sorrow & Lament", "Rest & Respite|Ambient & Cutscene|Harp & Lyre",
          "Sorrow & Lament", "Sustained & Pedal", "",
          "Solo Cello|Solo Violin|Boy Soprano|Oboe|Elven Alto Flute",
          "Modal Concert Harp|Modal Music Box|Modal Moon Harp|Modal Glass Bowl",
          "Sorrowful Wind|Hall Strings Soft|Memory Flashback|Velvet Twilight Pad|Granular Frozen Choir",
          "Cello & Bass Section|Low Choir Bass",
          "Solo Cello Expressive|Violins Legato|Clarinet",
          "", 56, 84, "Soft Ambient|Wide Cinematic", 0.95f, 0.6f, 0.6f, 0.0f, 0.5f },
        { "Baroque & Court Dance",
          "Baroque", "Baroque", "Baroque|Medieval Dances",
          "Baroque|Medieval & Modal", "Baroque|Courtly Dances", "Baroque|Tavern & Folk",
          "Baroque Recorder|Solo Violin|Oboe|Baroque Strings",
          "Modal Harpsichord|Baroque Strings|Modal Lute",
          "Baroque Strings|Chamber Organ|Court Strings",
          "Cello & Bass Section|Modal Contrabass Pizzicato",
          "Bassoon|Baroque Recorder|Violins Legato",
          "Medieval Folk Kit", 90, 128, "Bright & Clear|Polish", 0.95f, 0.7f, 0.9f, 0.3f, 0.1f },
        { "Distant Lands & Desert",
          "Sea & Travel|Elven & Mystic|Cutscene Themes", "Wonder & Adventure", "Distant Lands",
          "Distant Lands|Medieval & Modal", "Walking & Folk|Sustained & Pedal", "Percussion|Adventure",
          "Oboe|Shepherd's Pipe|Dragonbone Flute|Sirens Choir|Solo Violin",
          "Modal Hammered Dulcimer|Modal Kantele|Modal Kalimba|Modal Marimba|Modal Elven Zither",
          "Desert Tomb Pad|Ancient Ruins Pad|Ancient Drone|Hurdy-Gurdy Drone|Granular Dust Motes",
          "Cello & Bass Section|Sub Drone Bass|Modal Contrabass Pizzicato",
          "Clarinet|Oboe|FX Mummy Sand Wind",
          "Medieval Folk Kit|Medieval War Drums", 84, 124, "Warm & Full|Wide Cinematic", 0.95f, 0.5f, 0.85f, 0.8f, 0.3f },
    };
    return s;
}

juce::StringArray splitTokens (const char* list)
{
    juce::StringArray t;
    if (list != nullptr) t.addTokens (list, "|", "");
    t.removeEmptyStrings();
    return t;
}

/** Sound names a style's token list stands for (a synth category stands for all its sounds). */
juce::StringArray styleSoundNames (const char* list)
{
    juce::StringArray out;
    for (auto& tok : splitTokens (list))
    {
        bool cat = false;
        for (auto& sp : synthPresets()) if (tok == sp.category) { out.addIfNotAlreadyThere (sp.name); cat = true; }
        if (! cat && findSynthPreset (tok.toStdString()) != nullptr) out.addIfNotAlreadyThere (tok);
    }
    return out;
}

/** A random entry whose category is in the list (any entry if none match). */
template <typename T> const T& pickIn (const std::vector<T>& v, const char* cats, std::mt19937& rng)
{
    auto toks = splitTokens (cats);
    std::vector<const T*> pool;
    for (auto& x : v) if (toks.contains (x.category)) pool.push_back (&x);
    if (pool.empty()) return pick (v, rng);
    return *pool[std::uniform_int_distribution<size_t> (0, pool.size() - 1) (rng)];
}

juce::String styleSound (ChordpeggioProcessor& p, int section, const char* list, std::mt19937& rng)
{
    auto names = styleSoundNames (list);
    if (names.isEmpty()) return {};
    if (p.sectionUsesVst (section)) return "keeps " + p.sectionSoundLabel (section);
    p.setSectionSynthByName (section, names[irand (rng, 0, names.size() - 1)]);
    return p.getSectionSynthName (section);
}

const DiceStyle* currentStyle (ChordpeggioProcessor& p)
{
    auto* v = p.apvts.getRawParameterValue ("diceStyle");
    const int i = v != nullptr ? juce::roundToInt (v->load()) : 0;
    if (i <= 0 || i >= (int) diceStyles().size()) return nullptr;
    return &diceStyles()[(size_t) i];
}
} // namespace

juce::StringArray diceStyleSounds (int style, int section)
{
    if (style <= 0 || style >= (int) diceStyles().size()) return {};
    auto& d = diceStyles()[(size_t) style];
    const char* list = section == MelodySection ? d.melSnd : section == ArpSection ? d.arpSnd : section == ChordSection ? d.padSnd
                     : section == BassSection ? d.bassSnd : section == CounterSection ? d.cntSnd : nullptr;
    return styleSoundNames (list);
}

juce::StringArray diceStyleProblems()
{
    juce::StringArray bad;
    auto cats = [] (auto& v) { juce::StringArray c; for (auto& x : v) c.addIfNotAlreadyThere (x.category); return c; };
    const auto mel = cats (melodyPresets()), cnt = cats (counterPresets()), arpC = cats (arpPresets()), prog = cats (chordProgressions()),
               bas = cats (bassPresets()), drm = cats (drumPresets());
    juce::StringArray synCats; for (auto& sp : synthPresets()) synCats.addIfNotAlreadyThere (sp.category);
    juce::StringArray kits; for (auto& k : drumKits()) kits.add (k.name);
    for (size_t i = 1; i < diceStyles().size(); ++i)
    {
        auto& d = diceStyles()[i];
        auto need = [&] (const char* list, const juce::StringArray& have, const char* what)
        {
            for (auto& t : splitTokens (list)) if (! have.contains (t)) bad.add (juce::String (d.name) + ": " + what + " " + t);
        };
        need (d.mel, mel, "melody category"); need (d.cnt, cnt, "counter category"); need (d.arp, arpC, "arp category");
        need (d.prog, prog, "progression category"); need (d.bass, bas, "bass category"); need (d.drums, drm, "drum category");
        need (d.kits, kits, "kit");
        for (const char* l : { d.melSnd, d.arpSnd, d.padSnd, d.bassSnd, d.cntSnd })
            for (auto& t : splitTokens (l))
                if (! synCats.contains (t) && findSynthPreset (t.toStdString()) == nullptr) bad.add (juce::String (d.name) + ": sound " + t);
        auto enhNames = enhancerPresetNames();
        for (auto& t : splitTokens (d.enh))
            if (std::find (enhNames.begin(), enhNames.end(), t.toStdString()) == enhNames.end()) bad.add (juce::String (d.name) + ": enhancer " + t);
    }
    return bad;
}

juce::StringArray diceStyleNames()
{
    juce::StringArray n;
    for (auto& d : diceStyles()) n.add (d.name);
    return n;
}

juce::String randomizeSection (ChordpeggioProcessor& p, int section, std::mt19937& rng)
{
    const DiceStyle* st = currentStyle (p);   // v13: the dice's style (null = any)
    juce::String pat, sound;
    switch (section)
    {
        case MelodySection:
        {
            auto& lp = st ? pickIn (melodyPresets(), st->mel, rng) : pick (melodyPresets(), rng);
            line (p, MelodySection, lp, 0);
            pat = lp.name;
            set (p, "melMode", (float) (chance (rng, 0.6f) ? (int) MelodyMode::ChordSnap : irand (rng, 0, 3)));
            sound = st ? styleSound (p, MelodySection, st->melSnd, rng)
                       : randomSound (p, MelodySection, { "Melody Leads", "Woodwinds", "Brass", "Strings", "Royal & Battle", "Voices & Choir" }, rng);
            break;
        }
        case ArpSection:
        {
            auto& ap = st ? pickIn (arpPresets(), st->arp, rng) : pick (arpPresets(), rng);
            arp (p, ap.name, chance (rng, 0.3f) ? 2 : 1);
            pat = ap.name;
            set (p, "arpMode", (float) (chance (rng, 0.8f) ? 0 : 1));
            if (st != nullptr)
                sound = styleSound (p, ArpSection, st->arpSnd, rng);
            else if (inCat (ap.category, { "Battle Drums", "Percussion" }))
                sound = randomSound (p, ArpSection, { "Percussion & Battle Drums" }, rng);
            else if (inCat (ap.category, { "Magic FX" }))
                sound = randomSound (p, ArpSection, { "Magic Sound Effects", "Spells & Combat FX" }, rng);
            else if (inCat (ap.category, { "Dungeon & Undead", "Monster Lair", "Dungeon Ambience" }))
                sound = randomSound (p, ArpSection, { "Plucked", "Mallets & Bells", "Strings", "Monster & Undead FX", "Treasure & Dungeon FX" }, rng);
            else if (inCat (ap.category, { "Treasure & Loot" }))
                sound = randomSound (p, ArpSection, { "Mallets & Bells", "Treasure & Dungeon FX" }, rng);
            else
                sound = randomSound (p, ArpSection, { "Plucked", "Mallets & Bells", "Strings", "Keys, Organ & Folk" }, rng);
            break;
        }
        case ChordSection:
        {
            auto& cp = st ? pickIn (chordProgressions(), st->prog, rng) : pick (chordProgressions(), rng);
            chords (p, cp.name, chance (rng, 0.3f) ? pick (chordRhythms(), rng).name : nullptr);
            pat = cp.name;
            set (p, "chordType", chance (rng, 0.7f) ? 0.0f : (float) irand (rng, 0, 6));
            set (p, "chordStyle", chance (rng, 0.65f) ? 0.0f : (float) irand (rng, 1, 6));
            if (st != nullptr && chance (rng, st->pPad)) set (p, "chordStyle", (float) (int) ChordStyle::Pad);
            if (st != nullptr)
                sound = styleSound (p, ChordSection, st->padSnd, rng);
            else if (inCat (cp.category, { "Dungeon & Undead", "Dungeon Ambience", "Monster Lair" }))
                sound = randomSound (p, ChordSection, { "Dungeon Ambience", "Pads & Atmospheres", "Voices & Choir", "Strings" }, rng);
            else if (inCat (cp.category, { "Royal Pageantry", "War & Battle", "Kingdom & Royal", "Heroic" }))
                sound = randomSound (p, ChordSection, { "Strings", "Brass", "Royal & Battle", "Voices & Choir" }, rng);
            else
                sound = randomSound (p, ChordSection, { "Strings", "Pads & Atmospheres", "Voices & Choir", "Ambient & Cutscene", "Keys, Organ & Folk" }, rng);
            break;
        }
        case BassSection:
        {
            auto& bp = st ? pickIn (bassPresets(), st->bass, rng) : pick (bassPresets(), rng);
            line (p, BassSection, bp, 0);
            pat = bp.name;
            set (p, "bassMode", (float) (chance (rng, 0.8f) ? 0 : irand (rng, 1, 2)));
            set (p, "bassDouble", (float) (chance (rng, 0.6f) ? 0 : irand (rng, 1, 3)));
            if (st != nullptr)
                sound = styleSound (p, BassSection, st->bassSnd, rng);
            else if (inCat (bp.category, { "Battle Drums", "Percussion" }))
                sound = randomSound (p, BassSection, { "Percussion & Battle Drums" }, rng);
            else
                sound = randomSound (p, BassSection, { "Orchestral Bass" }, rng);
            break;
        }
        case CounterSection:
        {
            auto& lp = st ? pickIn (counterPresets(), st->cnt, rng) : pick (counterPresets(), rng);
            counter (p, lp.name);
            pat = lp.name;
            set (p, "cntMode", (float) (chance (rng, 0.7f) ? (int) CounterMode::AgainstMelody : irand (rng, 0, 2)));
            if (st != nullptr)
                sound = styleSound (p, CounterSection, st->cntSnd, rng);
            else if (inCat (lp.category, { "Battle Counterlines", "Heroic Counterlines", "Royal & Noble" }))
                sound = randomSound (p, CounterSection, { "Brass", "Strings", "Royal & Battle", "Orchestral Bass" }, rng);
            else if (inCat (lp.category, { "Dungeon & Dark", "Sorrow & Lament" }))
                sound = randomSound (p, CounterSection, { "Strings", "Woodwinds", "Voices & Choir", "Orchestral Bass" }, rng);
            else
                sound = randomSound (p, CounterSection, { "Woodwinds", "Strings", "Melody Leads", "Keys, Organ & Folk" }, rng);
            break;
        }
        case DrumsSection:
        {
            auto& dp = st ? pickIn (drumPresets(), st->drums, rng) : pick (drumPresets(), rng);
            auto styleKits = splitTokens (st != nullptr ? st->kits : nullptr);
            juce::String kitName = styleKits.isEmpty() ? juce::String() : styleKits[irand (rng, 0, styleKits.size() - 1)];
            const char* kit = kitName.isNotEmpty() ? kitName.toRawUTF8() : inCat (dp.category, { "Tavern & Folk" }) ? "Medieval Folk Kit"
                            : inCat (dp.category, { "Marching & Royal" }) ? "Marching Army Kit"
                            : inCat (dp.category, { "Dungeon & Undead" }) ? "Dungeon Percussion"
                            : chance (rng, 0.35f) ? "Medieval War Drums" : "Orchestral Battle Kit";
            const bool keepVst = p.sectionUsesVst (DrumsSection);
            drums (p, dp.name, keepVst ? nullptr : kit);
            pat = dp.name;
            sound = keepVst ? "keeps " + p.sectionSoundLabel (DrumsSection) : juce::String (kit);
            break;
        }
        default: return {};
    }
    randomKnobs (p, section, rng);
    if (section == CounterSection || section == DrumsSection)
    {
        // counter lines and drum hits: no random lengths or wide ranges
        set (p, PID::sec (section, "noteLen"), 0.0f);
        set (p, PID::sec (section, "range"), 0.0f);
        set (p, PID::sec (section, "octave"), 0.0f);
        if (section == DrumsSection) { set (p, PID::sec (section, "gate"), 0.5f); set (p, PID::sec (section, "density"), 1.0f); }
        if (section == CounterSection) { set (p, PID::sec (section, "gate"), 0.95f); set (p, PID::sec (section, "rests"), 0.0f); set (p, PID::sec (section, "octave"), chance (rng, 0.3f) ? -1.0f : 0.0f); }
    }
    for (int k = 0; k < 4; ++k) p.setPatternVar (section, k, chance (rng, 0.4f));
    const int npat = chance (rng, 0.5f) ? 1 : irand (rng, 2, 4);
    set (p, PID::sec (section, "patterns"), (float) npat);
    p.clearPatternExtras (section);
    if (npat >= 2 && chance (rng, 0.4f))   // v9: sometimes a pattern order such as 1 2 1 3
    {
        static const char* orders[] = { "1 2 1 2", "1 1 2 1", "1 2 1 3", "1 2 3 1", "1 1 2 2", "1 2 1 3 1 2 4 3" };
        p.setOrderText (section, orders[irand (rng, 0, npat >= 3 ? 5 : 2)]);
    }
    p.applyAutoSoundSource (section);   // v10: a real instrument plays from the SoundFont, with FX to match
    // v11: sometimes a rhythm (held parts) or a harmony voice (lines)
    set (p, PID::sec (section, "rhy"), 0); set (p, PID::sec (section, "harm"), 0);
    if ((section == ChordSection || section == BassSection) && chance (rng, 0.25f))
    {
        set (p, PID::sec (section, "rhy"), 1);
        set (p, PID::sec (section, "rhyType"), (float) irand (rng, 0, (int) rhythmTypes().size() - 1));
    }
    if ((section == MelodySection || section == CounterSection || section == ArpSection) && chance (rng, 0.2f))
    {
        static const HarmonyType safe[] = { HarmonyType::ThirdAbove, HarmonyType::ThirdBelow, HarmonyType::SixthBelow,
                                            HarmonyType::OctaveDown, HarmonyType::ChordToneAbove };
        set (p, PID::sec (section, "harm"), 1);
        set (p, PID::sec (section, "harmType"), (float) (int) safe[irand (rng, 0, 4)]);
    }
    return sectionName (section) + ": " + pat + (sound.isNotEmpty() ? " / " + sound : juce::String());
}

juce::String randomizeAll (ChordpeggioProcessor& p, std::mt19937& rng)
{
    set (p, "key", (float) irand (rng, 0, 11));
    // chords first: the progression decides the scale everything else follows
    juce::String chordText;
    for (int s : { (int) ChordSection, (int) MelodySection, (int) ArpSection, (int) BassSection, (int) CounterSection, (int) DrumsSection })
    {
        auto t = randomizeSection (p, s, rng);
        if (s == ChordSection) chordText = t;
    }
    const DiceStyle* st = currentStyle (p);
    const int bpm = st != nullptr ? irand (rng, st->bpmLo, st->bpmHi) : irand (rng, 66, 156);
    set (p, "bpm", (float) bpm);
    set (p, "thruSrc", 0.0f);
    set (p, "thru", chance (rng, st != nullptr && st->pPad >= 0.5f ? 0.25f : 0.6f) ? (float) (int) Thru::Arp : 0.0f);
    set (p, "followSrc", 0.0f);
    // v11: the big dice also picks an Enhancer flavour
    set (p, "mEnhOn", 1.0f);
    set (p, "mEnhPreset", (float) irand (rng, 0, (int) enhancerPresets().size() - 1));
    set (p, "mEnhAmt", 0.3f + 0.3f * (float) irand (rng, 0, 10) / 10.0f);
    if (st != nullptr)
    {
        // v13: the style's enhancer, and only the tracks the style wants (the chords and arp always play)
        auto enh = splitTokens (st->enh);
        auto names = enhancerPresetNames();
        const auto want = enh[irand (rng, 0, enh.size() - 1)];
        for (size_t i = 0; i < names.size(); ++i) if (want == juce::String (names[i])) set (p, "mEnhPreset", (float) i);
        auto on = [&] (int s, float pr) { set (p, PID::sec (s, "enabled"), chance (rng, pr) ? 1.0f : 0.0f); };
        on (MelodySection, st->pMel); on (CounterSection, st->pCnt); on (BassSection, st->pBass);
        on (DrumsSection, juce::String (st->kits).isEmpty() ? 0.0f : st->pDrums);
    }
    // v12: sometimes an arrangement, so tracks come and go over 6 song patterns
    juce::String arrText;
    if (chance (rng, 0.3f))
    {
        const int a = irand (rng, 1, arrangementNames().size() - 1);
        applyArrangement (p, a);
        arrText = " - " + arrangementNames()[a];
    }
    else
    {
        applyArrangement (p, 0);   // every track in every pattern again
    }
    const DiceStyle* style = st;
    auto settings = p.buildSettings();
    return "Rolled" + (style != nullptr ? " (" + juce::String (style->name) + ")" : juce::String()) + ": " + juce::String (keyNames()[(size_t) settings.key]) + " " + scaleNames()[(size_t) settings.scale] + ", "
           + juce::String (bpm) + " BPM - " + chordText.fromFirstOccurrenceOf (": ", false, false) + arrText;
}

// ---- v12: song arrangements --------------------------------------------------------------
namespace
{
struct Arrangement
{
    const char* name;
    // which song patterns 1-6 each section plays in ("1 0 1 1 1 1"); null = all
    const char* arp; const char* chord; const char* melody; const char* bass; const char* counter; const char* drums;
};

const std::vector<Arrangement>& arrangements()
{
    static const std::vector<Arrangement> a = {
        { "Every track in every pattern",                         nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { "Song: intro, verse, chorus, verse, chorus, ending",    "101111", "111111", "011111", "011110", "001010", "011110" },
        { "Build-up: a new track every pattern",                  "011111", "111111", "000011", "001111", "000001", "000111" },
        { "Intro and ending without bass and drums",              nullptr,  nullptr,  nullptr,  "011110", nullptr,  "011110" },
        { "Breakdown in pattern 4",                               nullptr,  nullptr,  "111011", "111011", "111011", "111011" },
        { "Call and answer: melody 1 3 5, counter 2 4 6",         nullptr,  nullptr,  "101010", nullptr,  "010101", nullptr  },
        { "Arp only in patterns 2 and 4",                         "010100", nullptr,  nullptr,  nullptr,  nullptr,  nullptr  },
        { "Melody starts in pattern 2",                           nullptr,  nullptr,  "011111", nullptr,  nullptr,  nullptr  },
        { "Fade out: tracks drop away",                           nullptr,  nullptr,  "111110", "111110", "111100", "111100" },
    };
    return a;
}
} // namespace

juce::StringArray arrangementNames()
{
    juce::StringArray n;
    for (auto& a : arrangements()) n.add (a.name);
    return n;
}

void setPlaysIn (ChordpeggioProcessor& p, int section, const char* mask)
{
    for (int k = 0; k < kMaxPatterns; ++k)
        set (p, PID::sec (section, "in" + juce::String (k + 1)), mask == nullptr || (k < 6 && mask[k] != '0') ? 1.0f : 0.0f);
}

void applyArrangement (ChordpeggioProcessor& p, int index)
{
    auto& all = arrangements();
    auto& a = all[(size_t) juce::jlimit (0, (int) all.size() - 1, index)];
    set (p, "songSync", 1.0f);
    set (p, "songParts", index == 0 ? 0.0f : 6.0f);
    setPlaysIn (p, ArpSection, a.arp);
    setPlaysIn (p, ChordSection, a.chord);
    setPlaysIn (p, MelodySection, a.melody);
    setPlaysIn (p, BassSection, a.bass);
    setPlaysIn (p, CounterSection, a.counter);
    setPlaysIn (p, DrumsSection, a.drums);
    setPlaysIn (p, RecordSection, nullptr);
}

void giveSixPatterns (ChordpeggioProcessor& p)
{
    for (int s : { (int) ArpSection, (int) ChordSection, (int) MelodySection, (int) BassSection, (int) CounterSection, (int) DrumsSection })
        set (p, PID::sec (s, "patterns"), (float) kMaxPatterns);
}
