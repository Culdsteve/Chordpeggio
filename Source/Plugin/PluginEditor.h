#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "Theme.h"
#include "SectionPanel.h"

class ChordpeggioEditor : public juce::AudioProcessorEditor,
                          public juce::DragAndDropContainer,
                          private juce::Timer,
                          private juce::ChangeListener
{
public:
    explicit ChordpeggioEditor (ChordpeggioProcessor&);
    ~ChordpeggioEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void changeListenerCallback (juce::ChangeBroadcaster*) override;

    void applyTheme (int index);
    void showMessage (const juce::String& m);
    void rebuildInstrumentBox();
    void rebuildTemplateBox();
    void rebuildPresetBox();
    void instrumentChosen();
    void openScanner();
    void openInstrumentEditor();
    void closeInstrumentWindows();
    void toggleMaximize();

    ChordpeggioProcessor& proc;
    ChordpeggioLookAndFeel lnf;
    juce::TooltipWindow tooltips { this, 600 };

    // top bar
    juce::Label logo;
    juce::ToggleButton playButton { "PLAY" }, lockButton { "Lock Scale" }, syncButton { "Host" },
                       latchButton { "Latch" }, followButton { "Follow" }, soundButton { "Sound" };
    juce::ComboBox keyBox, scaleBox, denBox, themeBox;
    juce::Slider numSlider, bpmSlider, outChSlider;
    juce::Label keyLabel, scaleLabel, tsLabel, bpmLabel, outLabel, themeLabel;
    juce::TextButton retrigButton, panicButton { "Panic" }, maximizeButton { "Maximize" };

    // instrument / file bar
    juce::ComboBox instrumentBox, synthPresetBox, templateBox, presetBox;
    juce::TextButton scanButton { "Scan VSTs" }, editInstrumentButton { "Edit Sound" }, saveTemplateButton { "Save Tpl" },
                     savePresetButton { "Save" }, loadPresetButton { "Load" }, exportAudioButton { "Export MP3" };
    juce::Label instrumentLabel, presetLabel;

    std::unique_ptr<SectionPanel> sections[cp::NumSections];
    DiceButton rollAllButton { "ROLL ALL" };
    juce::TextEditor styleEditor;
    juce::Label styleLabel;
    std::mt19937 rng { (unsigned) juce::Time::currentTimeMillis() };
    juce::MidiKeyboardComponent keyboard;
    juce::Label status;
    int statusTicks = 0;

    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::vector<std::unique_ptr<BA>> buttonAtts;
    std::vector<std::unique_ptr<CA>> comboAtts;
    std::vector<std::unique_ptr<SA>> sliderAtts;

    std::unique_ptr<juce::FileChooser> chooser;
    std::unique_ptr<juce::DocumentWindow> instrumentWindow, scannerWindow;
    juce::Array<juce::PluginDescription> instrumentList;
    juce::Rectangle<int> restoreBounds;
    bool maximized = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChordpeggioEditor)
};
