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
    for (auto& sp : synthPresets())
        if (juce::String (sp.name) == name) { p.instrument.unload(); p.setSynthParams (sp.params, name); }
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
} // namespace

void resetToDefaults (ChordpeggioProcessor& p)
{
    for (auto* prm : p.getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (prm))
            r->setValueNotifyingHost (r->getDefaultValue());
    p.setPattern (RecordSection, {});
}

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
            set (p, "follow", 0); synth (p, "Violins Legato"); set (p, "bpm", 70); } },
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
    };
    return presets;
}
