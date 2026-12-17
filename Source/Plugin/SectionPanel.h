#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "SequencerGrid.h"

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

class SectionPanel : public juce::Component
{
public:
    SectionPanel (ChordpeggioProcessor&, int section);
    ~SectionPanel() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh();                      // timer tick from the editor
    void themeChanged();

    std::function<void (const juce::String&)> onMessage;
    SequencerGrid grid;

private:
    ChordpeggioProcessor& proc;
    const int section;
    cp::Engine::RecState lastRecState = cp::Engine::RecState::Idle;
    std::mt19937 rng { (unsigned) juce::Time::currentTimeMillis() };

    juce::ToggleButton enableButton;
    juce::ComboBox presetBox, rhythmBox, rateBox, extraBox1, extraBox2;
    juce::TextButton invertButton { "Invert" }, varyButton { "Vary" };
    juce::TextButton generateButton { "Generate" }, clearButton { "Clear" }, importButton { "Import" },
                     exportButton { "Export" }, recButton { "REC" }, fitButton { "Fit" };
    juce::ToggleButton paintButton { "Paint" }, quantizeButton { "Quantize" }, overdubButton { "Overdub" };
    DragMidiButton dragButton;
    juce::Label extraLabel1, extraLabel2, rateLabel;
    juce::OwnedArray<Knob> knobs;

    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAtt = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    std::unique_ptr<ButtonAtt> enableAtt, quantizeAtt, overdubAtt;
    std::unique_ptr<ComboAtt> rateAtt, extraAtt1, extraAtt2;
    std::unique_ptr<juce::FileChooser> chooser;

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
};
