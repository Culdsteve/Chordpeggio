#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "Theme.h"

/** Piano-roll style step grid for one section. Notes are labelled with their pitch
    (Arp/Record) or chord name (Chord). */
class SequencerGrid : public juce::Component,
                      public juce::SettableTooltipClient,
                      public juce::FileDragAndDropTarget
{
public:
    SequencerGrid (ChordpeggioProcessor&, int section);

    void refresh();                 // pull pattern + labels from the processor, repaint if needed
    void fitRecordView();
    bool paintMode = false;
    /** Bar selection: -1 = all bars, otherwise edits, presets, Generate, Invert and Vary only touch this bar. */
    int selectedBar = -1;
    std::function<void (int)> onBarSelected;
    void setSelectedBar (int bar);
    std::function<void (const juce::String&)> onMessage;
    std::function<void()> onPatternEdited;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int x, int y) override;
    void fileDragEnter (const juce::StringArray&, int, int) override { dropHover = true; repaint(); }
    void fileDragExit (const juce::StringArray&) override { dropHover = false; repaint(); }

private:
    ChordpeggioProcessor& proc;
    const int section;

    cp::Pattern pattern;
    cp::EngineSettings settings;
    std::vector<int> pool;
    int tonic = 60, degreeOffset = 0, playStep = -1;
    int recordViewLow = 48;
    bool dropHover = false;
    juce::String lastSignature;

    enum class Drag { None, Create, Move, Resize, Paint, Erase };
    Drag drag = Drag::None;
    int dragIndex = -1;
    cp::SeqNote original;
    double dragStartStep = 0;
    int dragStartRow = 0;
    bool moved = false;

    int numRows() const;
    int totalSteps() const;
    juce::Rectangle<float> gridArea() const;
    juce::Rectangle<float> barStripArea() const;
    int barAtX (float x) const;
    bool stepEditable (double step) const;
    double barEnd (double step) const;
    float stepWidth() const;
    float rowHeight() const;
    int rowValueAt (float y) const;
    float yForRow (int rowValue) const;
    double stepAt (float x) const;
    int noteIndexAt (juce::Point<float> p) const;
    juce::Rectangle<float> noteRect (const cp::SeqNote&) const;
    juce::String rowLabel (int rowValue) const;
    juce::String noteLabel (const cp::SeqNote&) const;
    juce::Colour accent() const;
    void edit (std::function<void (cp::Pattern&)> fn);
    void eraseAt (juce::Point<float> p);
    void paintAt (juce::Point<float> p);
};
