#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "Theme.h"
#include "SectionPanel.h"
#include "MixerPanel.h"
#include "FxPanel.h"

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
    bool keyPressed (const juce::KeyPress&) override;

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
    void openSectionSoundEditor (int section);
    void closeSectionWindow (int section);
    void doUndo (bool redo);
    void showBottomTab (int tab);   // 0 = Counter + Drums, 1 = Record, 2 = Mixer, 3 = FX
    /** Runs prepared audio exports on a background thread; playback and the UI keep going. */
    void runExportJobs (std::vector<std::unique_ptr<ChordpeggioProcessor::AudioJob>> jobs, int alreadyWritten,
                        const juce::String& doneText, const juce::File& shownPath);
    void setExportBusy (bool busy);
    void exportSongMidi();
    void exportStems();
    void closeInstrumentWindows();
    void toggleMaximize();

    ChordpeggioProcessor& proc;
    ChordpeggioLookAndFeel lnf;
    juce::TooltipWindow tooltips { this, 600 };

    // top bar
    juce::Label logo;
    juce::ToggleButton playButton { "PLAY" }, lockButton { "Lock Scale" }, syncButton { "Host" },
                       latchButton { "Latch" }, soundButton { "Sound" };
    juce::ComboBox keyBox, scaleBox, denBox, themeBox, thruSrcBox, thruBox, followTgtBox, followBox, followModeBox;
    juce::Label thruLabel, followLabel;
    juce::Slider numSlider, bpmSlider, outChSlider, octaveSlider;
    juce::Label octaveLabel;
    juce::Label keyLabel, scaleLabel, tsLabel, bpmLabel, outLabel, themeLabel;
    juce::TextButton retrigButton, panicButton { "Panic" }, maximizeButton { "Maximize" };

    // instrument / file bar
    juce::ComboBox instrumentBox, synthPresetBox, templateBox, presetBox;
    juce::TextButton scanButton { "Scan VSTs" }, editInstrumentButton { "Edit Sound" }, saveTemplateButton { "Save Tpl" },
                     savePresetButton { "Save" }, loadPresetButton { "Load" }, exportAudioButton { "Export MP3" },
                     exportSongButton { "Song MIDI" }, exportStemsButton { "Stems" };
    juce::TextButton undoButton { "Undo" }, redoButton { "Redo" }, barsMinusButton { "-" }, barsPlusButton { "+" };
    juce::Label barsLabel;
    juce::TextButton padsTab { "COUNTER + DRUMS" }, recordTab { "RECORD" }, mixerTab { "MIXER" }, fxTab { "FX" };
    std::unique_ptr<MixerPanel> mixer;
    std::unique_ptr<FxPanel> fxPanel;
    int bottomTab = 0;   // 0 Counter + Drums, 1 Record, 2 Mixer, 3 FX
    int undoTicks = 0;
    std::array<std::unique_ptr<juce::DocumentWindow>, cp::NumSections> sectionWindows;
    juce::Label instrumentLabel, presetLabel;

    std::unique_ptr<SectionPanel> sections[cp::NumSections];
    DiceButton rollAllButton { "ROLL ALL" };
    // v13: the big dice's style, and bells & plucks on the modal synth
    juce::ComboBox diceStyleBox;
    juce::ToggleButton modalButton { "Modal Bells & Plucks" };
    // v12: song patterns
    juce::ToggleButton songButton { "Song" };
    juce::ComboBox songLenBox;
    juce::TextButton arrangeButton { "Arrange" };
    juce::Label songLenLabel;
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
    class ExportThread;
    std::unique_ptr<ExportThread> exportThread;
    std::unique_ptr<juce::DocumentWindow> instrumentWindow, scannerWindow;
    juce::Array<juce::PluginDescription> instrumentList;
    juce::Rectangle<int> restoreBounds;
    bool maximized = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChordpeggioEditor)
};
