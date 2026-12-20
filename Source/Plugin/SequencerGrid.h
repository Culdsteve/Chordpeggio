#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "Theme.h"

/** Piano-roll style step grid for one section. Notes are labelled with their pitch
    (Arp/Melody/Bass/Record) or chord name (Chord). The Chord grid can also show every
    note of every chord (Notes view). Ctrl + mouse wheel or the + / - keys zoom in time. */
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
    void mouseEnter (const juce::MouseEvent&) override;
    bool keyPressed (const juce::KeyPress&) override;

    /** Time zoom: 1 = whole pattern visible, up to 16x. */
    void setZoom (float z, float anchorX = -1.0f);
    float getZoom() const { return zoomX; }
    /** Chord section only: show each note of each chord on a piano roll. */
    void setNotesView (bool on);
    bool isNotesView() const { return notesView; }

    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int x, int y) override;
    void fileDragEnter (const juce::StringArray&, int, int) override { dropHover = true; repaint(); }
    void fileDragExit (const juce::StringArray&) override { dropHover = false; repaint(); }

private:
    ChordpeggioProcessor& proc;
    const int section;

    cp::Pattern pattern;            // what the grid shows (Pattern 1, or the pattern / variation playing)
    cp::Engine::SectionVariants variants;
    juce::String variantsSig;
    int shownVariant = 0;           // pattern * 4 + variation on screen (0 = Pattern 1, editable)
    cp::EngineSettings settings;
    std::vector<cp::PreviewNote> preview;   // how each note will actually play (knob effects)
    std::vector<int> pool;
    int tonic = 60, degreeOffset = 0, playStep = -1;
    int recordViewLow = 48;
    bool dropHover = false;
    juce::String lastSignature;

    float zoomX = 1.0f;
    double scrollStep = 0;
    bool notesView = false;
    int notesLow = 48, notesRowsN = 24, notesScroll = 0;
    int lastPlayStep = -1;

    enum class Drag { None, Create, Move, Resize, Paint, Erase };
    Drag drag = Drag::None;
    int dragIndex = -1;
    cp::SeqNote original;
    double dragStartStep = 0;
    int dragStartRow = 0, dragStartPitch = 0;
    bool moved = false;

    int numRows() const;
    bool pitchRows() const { return section == cp::RecordSection || notesView; }
    int lowRow() const { return section == cp::RecordSection ? recordViewLow : notesLow; }
    double visibleSteps() const;
    void clampScroll();
    float xForStep (double step) const;
    std::vector<int> chordPitches (const cp::SeqNote&) const;
    int degreeForPitch (int pitch) const;
    int bassRootDegree() const;
    void updateNotesRange();
    juce::Rectangle<float> pitchRect (const cp::SeqNote&, int pitch) const;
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
