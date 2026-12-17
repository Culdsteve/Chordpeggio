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

void chords (ChordpeggioProcessor& p, const char* prog, const char* rhythm)
{
    const ChordProgression* pr = &chordProgressions()[0];
    const ChordRhythm* rh = &chordRhythms()[0];
    for (auto& x : chordProgressions()) if (juce::String (x.name) == prog) pr = &x;
    for (auto& x : chordRhythms()) if (juce::String (x.name) == rhythm) rh = &x;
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

const std::vector<FactoryPreset>& getFactoryPresets()
{
    static const std::vector<FactoryPreset> presets = {
        { "Init - Up Arp", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); arp (p, "Up"); chords (p, "Pop I-V-vi-IV", "Whole"); synth (p, "Glass Pluck"); } },
        { "Pop Follow Pluck", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); arp (p, "Cascade"); chords (p, "Pop I-V-vi-IV", "Whole"); synth (p, "Trance Pluck"); set (p, "bpm", 124); } },
        { "Epic Minor Dream", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 9); set (p, "scale", 1); set (p, "scaleLock", 1);
            arp (p, "Fantasy"); chords (p, "Epic i-VI-III-VII", "Whole"); synth (p, "Dream Keys"); set (p, "bpm", 110); } },
        { "Jazz Charleston Keys", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, PID::sec (ArpSection, "enabled"), 0); set (p, "chordType", (float) ChordType::Seventh);
            set (p, "voicing", (float) Voicing::Open); chords (p, "Circle vi-ii-V-I", "Charleston"); synth (p, "FM E-Piano"); set (p, "bpm", 100); } },
        { "Trance Gate Chords", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 2); set (p, "scale", 1); arp (p, "Trance Gate");
            chords (p, "Dark i-VI-iv-v", "Whole"); set (p, PID::sec (ArpSection, "gate"), 0.6f); synth (p, "Big Chords"); set (p, "bpm", 138); } },
        { "Acid Line", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "key", 4); set (p, "scale", 10); set (p, PID::sec (ChordSection, "enabled"), 0);
            arp (p, "Bassline"); set (p, PID::sec (ArpSection, "swing"), 0.2f); set (p, PID::sec (ArpSection, "octave"), -1);
            synth (p, "Acid Bass"); set (p, "bpm", 126); } },
        { "Pad + Arp Split", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, "follow", 0); arp (p, "Pinky Up"); chords (p, "Sad vi-IV-I-V", "Whole");
            set (p, PID::sec (ChordSection, "octave"), -1); set (p, PID::sec (ChordSection, "velocity"), 0.6f); synth (p, "Celesta"); set (p, "bpm", 96); } },
        { "Lo-Fi Ninths", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); set (p, PID::sec (ArpSection, "enabled"), 0); set (p, "chordType", (float) ChordType::Ninth);
            chords (p, "Dreamy I-iii-vi-IV", "Push"); set (p, PID::sec (ChordSection, "swing"), 0.25f); synth (p, "Lo-Fi Keys"); set (p, "bpm", 82); } },
        { "Harp Glissando", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); arp (p, "Harp"); chords (p, "Royal Road IV-V-iii-vi", "Whole"); synth (p, "Harp"); set (p, "bpm", 90); } },
        { "Chiptune Run", [] (ChordpeggioProcessor& p)
          { resetToDefaults (p); arp (p, "Arcade"); chords (p, "50s I-vi-IV-V", "Whole"); synth (p, "Chip Arp"); set (p, "bpm", 140); } },
    };
    return presets;
}
