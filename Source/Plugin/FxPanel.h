#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "SectionPanel.h"

/** v10 FX section: pick a track, choose what plays it (built-in synth or a SoundFont instrument)
    and set its effects: EQ, Unison, Chorus, Delay and Reverb. Also loads other .sf2 banks. */
class FxPanel : public juce::Component
{
public:
    explicit FxPanel (ChordpeggioProcessor&);
    ~FxPanel() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh();          // editor timer
    void themeChanged();
    void selectTrack (int section);
    int getTrack() const { return track; }
    std::function<void (const juce::String&)> onMessage;

private:
    ChordpeggioProcessor& proc;
    int track = cp::MelodySection;

    juce::Label title, bankLabel, playingLabel, sourceLabel, instLabel;
    juce::OwnedArray<juce::TextButton> trackButtons;
    juce::ComboBox sourceBox, instrumentBox, fxPresetBox, delayTimeBox;
    juce::ToggleButton fxOn { "FX on" };
    juce::TextButton loadBankButton { "Load .sf2..." }, factoryBankButton { "Factory bank" },
                     copyAllButton { "Copy FX to all tracks" }, resetButton { "Reset FX" };
    juce::Label groupTitles[5];
    juce::Label delayTimeLabel;
    juce::OwnedArray<Knob> eqKnobs, uniKnobs, choKnobs, dlyKnobs, revKnobs;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> sourceAtt, delayAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> fxOnAtt;
    std::unique_ptr<juce::FileChooser> chooser;
    int shownLoads = -1, shownProgram = -2, shownTrack = -1;
    juce::String shownSound;

    void bindTrack();
    void rebuildInstrumentBox();
    void instrumentChosen();
};
