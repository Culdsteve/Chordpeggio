#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

/** Editor for the built-in hybrid synth. */
class SynthPanel : public juce::Component, private juce::Timer
{
public:
    explicit SynthPanel (ChordpeggioProcessor&, int section = cp::MelodySection);
    void paint (juce::Graphics&) override;
    void resized() override;
    void loadFromProcessor();

private:
    struct FloatControl { juce::String name; float cp::SynthParams::* field; float lo, hi; std::unique_ptr<juce::Slider> slider; std::unique_ptr<juce::Label> label; };
    struct ChoiceControl { juce::String name; int cp::SynthParams::* field; juce::StringArray items; int offset; std::unique_ptr<juce::ComboBox> box; std::unique_ptr<juce::Label> label; };

    void timerCallback() override;
    void push();

    ChordpeggioProcessor& proc;
    std::vector<FloatControl> floats;
    std::vector<ChoiceControl> choices;
    juce::Label title;
    juce::ComboBox sectionBox;
    int section = cp::MelodySection;
    cp::SynthParams current;
    bool updating = false;
};
