#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "SectionPanel.h"

/** Peak meter bar (0..1 linear in, drawn in dB). */
class LevelMeter : public juce::Component
{
public:
    void setLevel (float l) { if (std::abs (l - level) > 1e-4f) { level = l; repaint(); } }
    void setReduction (bool r) { reduction = r; }
    void setAccent (juce::Colour c) { accent = c; }
    void paint (juce::Graphics&) override;
private:
    float level = 0;
    bool reduction = false;   // gain-reduction meter: level is dB of reduction, drawn from the top
    juce::Colour accent { 0xff00f5d4 };
};

/** Mixer: a strip per section (volume, pan, mute, solo, meter, what it plays) and the master
    bus (rumble / mud / hiss filters, EQ, compressor, limiter, width, output). */
class MixerPanel : public juce::Component
{
public:
    explicit MixerPanel (ChordpeggioProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh();       // editor timer: meters and labels
    void themeChanged();
    std::function<void (const juce::String&)> onMessage;

private:
    ChordpeggioProcessor& proc;

    struct Strip
    {
        int section = 0;
        juce::Label name, sound;
        juce::Slider volume;
        std::unique_ptr<Knob> pan;
        juce::TextButton mute { "M" }, solo { "S" };
        LevelMeter meter;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> volAtt;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> muteAtt, soloAtt;
    };
    juce::OwnedArray<Strip> strips;

    juce::Label masterTitle, eqTitle, compTitle, outTitle, enhTitle;
    juce::ToggleButton masterOn { "Master FX" }, limiterOn { "Limiter" }, enhOn { "On" };
    juce::ComboBox enhPreset;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> enhPresetAtt;
    juce::ComboBox masterPreset;
    juce::OwnedArray<Knob> eqKnobs, compKnobs, outKnobs, enhKnobs;
    juce::Slider masterVolume;
    LevelMeter meterL, meterR, grMeter;
    juce::Label grLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> masterVolAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> masterOnAtt, limiterAtt, enhOnAtt;

    void applyMasterPreset (int index);
    void resetMixer();
    juce::TextButton resetButton { "Reset Mix" };
};
