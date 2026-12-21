#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "SequencerGrid.h"
#include "../Engine/Presets.h"

/** Labelled rotary knob attached to a parameter. */
class Knob : public juce::Component
{
public:
    Knob (juce::AudioProcessorValueTreeState& s, const juce::String& paramId, const juce::String& label,
          const juce::String& tooltip, bool integer = false);
    void resized() override;
    void setAccent (juce::Colour c);
    juce::Slider slider;
    juce::Label label;
private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
};

/** A little die. Click to roll: the face changes and onClick runs. */
class DiceButton : public juce::Button
{
public:
    explicit DiceButton (const juce::String& caption = {}) : juce::Button ("Dice"), text (caption) {}
    void setAccent (juce::Colour c) { accent = c; repaint(); }
    void paintButton (juce::Graphics&, bool over, bool down) override;
    void clicked() override;
private:
    juce::String text;
    juce::Colour accent { 0xff00f5d4 };
    int face = 5;
    juce::Random rnd;
};

/** Button you drag out of the plugin to drop a MIDI file into the DAW. */
class DragMidiButton : public juce::TextButton
{
public:
    DragMidiButton (ChordpeggioProcessor& p, int s) : juce::TextButton ("Drag"), proc (p), section (s)
    {
        setTooltip ("Drag this into your DAW to drop the section as a MIDI clip");
        setMouseCursor (juce::MouseCursor::DraggingHandCursor);
    }
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent&) override { dragging = false; }
private:
    ChordpeggioProcessor& proc;
    int section;
    bool dragging = false;
};

/** v9: the numbered squares 1..4. Click one to see / edit that pattern; a dim square adds it.
    The square that is playing gets a bright outline; a dot marks a pattern you edited. */
class PatternSquares : public juce::Component, public juce::SettableTooltipClient
{
public:
    PatternSquares (ChordpeggioProcessor& p, int s) : proc (p), section (s) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void refresh();
    std::function<void (int)> onPick;          // square k (0..3) left-clicked
    std::function<void (int, int)> onMenu;     // square k right-clicked, menu result
    juce::Colour accent { 0xff00f5d4 };
private:
    ChordpeggioProcessor& proc;
    int section;
    int count = 1, view = 0, playing = -1, owned = 0, vars = 0;
    int squareAt (juce::Point<int> p) const;
};

class SectionPanel : public juce::Component
{
public:
    SectionPanel (ChordpeggioProcessor&, int section);
    ~SectionPanel() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh();                      // timer tick from the editor
    void themeChanged();
    /** Small die: random preset, sound and settings for this section. */
    void rollDice();

    std::function<void (const juce::String&)> onMessage;
    /** Called after this panel changed the section's sound (the editor updates its instrument box). */
    std::function<void()> onSoundChanged;
    /** Opens the editor of this section's sound (its VST or the built-in synth). */
    std::function<void (int section)> onEditSound;
    /** Asks the editor to close this section's plug-in window before its VST changes. */
    std::function<void (int section)> onBeforeVstChange;
    /** Refills the sound box (after a VST scan). */
    void rebuildSoundBox();
    SequencerGrid grid;

private:
    ChordpeggioProcessor& proc;
    const int section;
    cp::Engine::RecState lastRecState = cp::Engine::RecState::Idle;
    std::mt19937 rng { (unsigned) juce::Time::currentTimeMillis() };

    juce::ToggleButton enableButton;
    juce::ComboBox presetBox, rhythmBox, soundBox, rateBox, lenBox, extraBox1, extraBox2, extraBox3;
    DiceButton diceButton;
    juce::TextButton invertButton { "Invert" }, varyButton { "Vary" };
    juce::TextButton generateButton { "Gen" }, clearButton { "Clear" }, importButton { "Import" },
                     exportButton { "Export" }, recButton { "REC" }, fitButton { "Fit" };
    juce::ToggleButton paintButton { "Paint" }, notesButton { "Notes" }, quantizeButton { "Quantize" }, overdubButton { "Overdub" };
    juce::TextButton muteButton { "M" }, soloButton { "S" }, editSoundButton { "Edit" };
    // v6: variation after each loop, 1-4 patterns that take turns, instrument behaviour
    juce::ToggleButton varLoopButton { "Var" };
    PatternSquares patternSquares;
    juce::Label orderLabel;
    juce::TextEditor orderEditor;   // v9: the order the patterns play in, e.g. 1 2 1 3
    juce::ComboBox behaviorBox;
    // v11: Rhythm and Harmony switches, each with its type
    juce::ToggleButton rhyButton { "Rhythm" }, harmButton { "Harmony" };
    juce::ComboBox rhyTypeBox, harmTypeBox;
    bool hasShaping() const { return section != cp::RecordSection && section != cp::DrumsSection; }
    // v12: plays in song pattern 1..6
    juce::Label playsInLabel;
    juce::OwnedArray<juce::TextButton> inButtons;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> inAtts;
    int shownSongLen = -1, shownPart = -2;
    juce::Label timerLabel;
    juce::Array<juce::PluginDescription> vstChoices;
    DragMidiButton dragButton;
    juce::Label rateLabel, lenLabel, extraLabel1, extraLabel2, extraLabel3;
    juce::OwnedArray<Knob> knobs;
    juce::String shownSound;

    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAtt = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    std::unique_ptr<ButtonAtt> enableAtt, quantizeAtt, overdubAtt, muteAtt, soloAtt, rhyAtt, harmAtt;
    std::unique_ptr<ComboAtt> rateAtt, lenAtt, extraAtt1, extraAtt2, extraAtt3, behaviorAtt, rhyTypeAtt, harmTypeAtt;
    std::unique_ptr<juce::FileChooser> chooser;

    bool isLine() const { return section == cp::MelodySection || section == cp::BassSection || section == cp::CounterSection; }
    /** Arp and Drums: step presets (ArpPreset format). */
    bool isStep() const { return section == cp::ArpSection || section == cp::DrumsSection; }
    const std::vector<cp::ArpPreset>& stepPresets() const;
    int stepRows() const { return section == cp::DrumsSection ? cp::kDrumRows : cp::kArpRows; }
    bool generates() const { return section != cp::RecordSection; }
    int lineRows() const { return section == cp::MelodySection ? cp::kMelodyRows : section == cp::CounterSection ? cp::kCounterRows : cp::kBassRows; }
    int lineOffset() const { return section == cp::MelodySection ? cp::kMelodyRowOffset : section == cp::CounterSection ? cp::kCounterRowOffset : cp::kBassRowOffset; }
    const std::vector<cp::LinePreset>& linePresets() const;

    int viewed() const { return juce::jlimit (0, cp::kMaxPatterns - 1, proc.viewPattern[(size_t) section]); }
    /** Shows pattern k (0..3) in the grid; picking one above the count adds patterns up to it. */
    void showPattern (int k, bool announce = true);
    void commitOrder();
    void applyPreset();
    void generate();
    void invert();
    void vary();
    /** Replaces the pattern, but only inside the selected bar when one is selected. */
    void applyToSelection (const cp::Pattern& full);
    int perBar() const;
    int bars() const;
    void setParam (const juce::String& id, float value);
    juce::Colour accent() const;
    void syncSoundBox();
};
