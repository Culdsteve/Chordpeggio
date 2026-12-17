#include "SectionPanel.h"
#include "../Engine/Presets.h"

using namespace cp;

// ---------------------------------------------------------------------------
Knob::Knob (juce::AudioProcessorValueTreeState& s, const juce::String& paramId, const juce::String& text,
            const juce::String& tooltip, bool integer)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, 14);
    slider.setTooltip (tooltip);
    slider.setPopupDisplayEnabled (false, false, nullptr);
    addAndMakeVisible (slider);
    label.setText (text, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (label);
    att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (s, paramId, slider);
    if (integer) slider.setNumDecimalPlacesToDisplay (0);
    else slider.setNumDecimalPlacesToDisplay (2);
}

void Knob::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (14));
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, r.getWidth(), 14);
    slider.setBounds (r);
}

void Knob::setAccent (juce::Colour c) { slider.setColour (juce::Slider::rotarySliderFillColourId, c); }

// ---------------------------------------------------------------------------
void DragMidiButton::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging || e.getDistanceFromDragStart() < 6) return;
    dragging = true;
    static const char* names[] = { "Arp", "Chord", "Record" };
    auto f = juce::File::getSpecialLocation (juce::File::tempDirectory)
                 .getChildFile ("Chordpeggio_" + juce::String (names[section]) + ".mid");
    if (proc.writeSectionMidi (section, f).existsAsFile())
        juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this);
}

// ---------------------------------------------------------------------------
SectionPanel::SectionPanel (ChordpeggioProcessor& p, int s)
    : grid (p, s), proc (p), section (s), dragButton (p, s)
{
    auto& st = proc.apvts;
    static const char* titles[] = { "ARP", "CHORD", "RECORD" };

    enableButton.setButtonText (section == RecordSection ? "PLAYBACK" : titles[section]);
    enableButton.setTooltip (section == RecordSection ? "Loop playback of the recorded clip"
                                                      : juce::String ("Enable the ") + titles[section] + " sequencer");
    enableAtt = std::make_unique<ButtonAtt> (st, PID::sec (section, "enabled"), enableButton);
    addAndMakeVisible (enableButton);
    addAndMakeVisible (grid);
    grid.onMessage = [this] (const juce::String& m) { if (onMessage) onMessage (m); };

    // ---- presets / generate
    if (section == ArpSection)
    {
        int id = 1;
        for (auto& n : arpPresetNames()) presetBox.addItem (n, id++);
        presetBox.setTextWhenNothingSelected ("Arp presets...");
        presetBox.setTooltip ("Load an arpeggio pattern");
        generateButton.setTooltip ("Generate a random arpeggio");
    }
    else if (section == ChordSection)
    {
        int id = 1;
        for (auto& pr : chordProgressions()) presetBox.addItem (pr.name, id++);
        id = 1;
        for (auto& r : chordRhythms()) rhythmBox.addItem (r.name, id++);
        presetBox.setTextWhenNothingSelected ("Progressions...");
        rhythmBox.setSelectedId (1, juce::dontSendNotification);
        presetBox.setTooltip ("Load a chord progression");
        rhythmBox.setTooltip ("Rhythm used when loading a progression");
        rhythmBox.onChange = [this] { if (presetBox.getSelectedId() > 0) applyPreset(); };
        addAndMakeVisible (rhythmBox);
        generateButton.setTooltip ("Generate a random chord progression");
    }
    if (section != RecordSection)
    {
        presetBox.onChange = [this] { applyPreset(); };
        addAndMakeVisible (presetBox);
        generateButton.onClick = [this] { generate(); };
        addAndMakeVisible (generateButton);
    }
    else
    {
        recButton.setTooltip ("Record what you hear. Waits for the first note, then records for the chosen number of bars");
        recButton.setClickingTogglesState (false);
        recButton.onClick = [this]
        {
            if (proc.engine.getRecState() == Engine::RecState::Idle) proc.engine.requestRecord();
            else proc.engine.requestStopRecord();
        };
        addAndMakeVisible (recButton);
        quantizeButton.setTooltip ("Auto-quantize recorded notes to the grid");
        overdubButton.setTooltip ("Keep the existing take and record on top of it");
        quantizeAtt = std::make_unique<ButtonAtt> (st, "quantize", quantizeButton);
        overdubAtt = std::make_unique<ButtonAtt> (st, "overdub", overdubButton);
        addAndMakeVisible (quantizeButton);
        addAndMakeVisible (overdubButton);
        fitButton.setTooltip ("Scroll the piano roll to the recorded notes (mouse wheel scrolls too)");
        fitButton.onClick = [this] { grid.fitRecordView(); };
        addAndMakeVisible (fitButton);
    }

    paintButton.setTooltip ("Off: draw notes and drag to set length. On: paint notes by dragging across the grid");
    paintButton.onClick = [this] { grid.paintMode = paintButton.getToggleState(); };
    addAndMakeVisible (paintButton);

    clearButton.setTooltip ("Remove all notes in this section");
    clearButton.onClick = [this] { proc.setPattern (section, {}); grid.refresh(); };
    addAndMakeVisible (clearButton);

    importButton.setTooltip ("Import a MIDI file into this section");
    importButton.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Import MIDI", juce::File(), "*.mid;*.midi");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this] (const juce::FileChooser& fc)
        {
            auto f = fc.getResult();
            if (! f.existsAsFile()) return;
            grid.filesDropped ({ f.getFullPathName() }, 0, 0);
        });
    };
    addAndMakeVisible (importButton);

    exportButton.setTooltip ("Export this section as a MIDI file");
    exportButton.onClick = [this]
    {
        static const char* names[] = { "Arp", "Chord", "Record" };
        chooser = std::make_unique<juce::FileChooser> ("Export MIDI",
            proc.getUserFolder ("MIDI").getChildFile (juce::String ("Chordpeggio ") + names[section] + ".mid"), "*.mid");
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
                              [this] (const juce::FileChooser& fc)
        {
            auto f = fc.getResult();
            if (f == juce::File()) return;
            auto written = proc.writeSectionMidi (section, f.withFileExtension ("mid"));
            if (onMessage) onMessage (written.existsAsFile() ? "Saved " + written.getFullPathName() : "MIDI export failed");
        });
    };
    addAndMakeVisible (exportButton);
    addAndMakeVisible (dragButton);

    // ---- left-side controls
    for (int i = 0; i < (int) rateNames().size(); ++i) rateBox.addItem (rateNames()[(size_t) i], i + 1);
    rateBox.setTooltip ("Step length / note rate of the grid");
    rateAtt = std::make_unique<ComboAtt> (st, PID::sec (section, "rate"), rateBox);
    rateLabel.setText ("Rate", juce::dontSendNotification);
    addAndMakeVisible (rateBox);
    addAndMakeVisible (rateLabel);

    auto addKnob = [&] (const juce::String& id, const juce::String& name, const juce::String& tip, bool integer = false)
    {
        auto* k = knobs.add (new Knob (st, id, name, tip, integer));
        addAndMakeVisible (k);
    };
    addKnob (PID::sec (section, "bars"), "Bars", "Pattern length in bars (1-8)", true);
    addKnob (PID::sec (section, "octave"), "Octave", "Transpose by octaves", true);
    addKnob (PID::sec (section, "velocity"), "Velocity", "Velocity scaling");
    addKnob (PID::sec (section, "gate"), "Gate", "Note length as a fraction of the drawn length");
    addKnob (PID::sec (section, "density"), "Density", "Chance each note plays (100% = always)");
    addKnob (PID::sec (section, "swing"), "Swing", "Delays every second step");

    auto setupExtra = [&] (juce::ComboBox& box, juce::Label& lab, const juce::String& id, const juce::String& text,
                           std::unique_ptr<ComboAtt>& att, const juce::String& tip)
    {
        if (auto* prm = dynamic_cast<juce::AudioParameterChoice*> (st.getParameter (id)))
            box.addItemList (prm->choices, 1);
        att = std::make_unique<ComboAtt> (st, id, box);
        box.setTooltip (tip);
        lab.setText (text, juce::dontSendNotification);
        addAndMakeVisible (box);
        addAndMakeVisible (lab);
    };
    if (section == ArpSection)
        setupExtra (extraBox1, extraLabel1, "arpMode", "Mode", extraAtt1,
                    "Chord Tones: rows step through the held/chord notes. Scale Steps: rows are scale degrees");
    else if (section == ChordSection)
    {
        setupExtra (extraBox1, extraLabel1, "chordType", "Type", extraAtt1, "Chord type built on each degree");
        setupExtra (extraBox2, extraLabel2, "voicing", "Voicing", extraAtt2, "Close, open (drop-2) or wide voicing");
        addKnob ("inversion", "Invert", "Chord inversion (0-3)", true);
    }
    else
    {
        setupExtra (extraBox1, extraLabel1, "qRate", "Q Grid", extraAtt1, "Quantize grid for recording");
        addKnob ("qStrength", "Q Amt", "Quantize strength");
    }

    themeChanged();
}

SectionPanel::~SectionPanel() = default;

juce::Colour SectionPanel::accent() const
{
    auto* lf = dynamic_cast<ChordpeggioLookAndFeel*> (&getLookAndFeel());
    auto& t = lf != nullptr ? lf->getTheme() : getThemes().front();
    return section == ArpSection ? t.arp : section == ChordSection ? t.chord : t.record;
}

void SectionPanel::themeChanged()
{
    auto c = accent();
    for (auto* k : knobs) k->setAccent (c);
    for (juce::Button* b : std::initializer_list<juce::Button*> { &enableButton, &paintButton, &quantizeButton, &overdubButton })
        b->setColour (juce::ToggleButton::tickColourId, c);
    recButton.setColour (juce::TextButton::buttonOnColourId, c);
    repaint();
}

void SectionPanel::setParam (const juce::String& id, float value)
{
    if (auto* prm = proc.apvts.getParameter (id))
        prm->setValueNotifyingHost (prm->convertTo0to1 (value));
}

void SectionPanel::applyPreset()
{
    auto s = proc.buildSettings();
    if (section == ArpSection)
    {
        int i = presetBox.getSelectedItemIndex();
        if (i < 0) return;
        auto& pr = arpPresets()[(size_t) i];
        setParam (PID::sec (ArpSection, "rate"), (float) (int) pr.rate);
        proc.setPattern (ArpSection, makeArpPattern (pr, s.timeSig, s.section[ArpSection].bars));
        if (onMessage) onMessage (juce::String ("Arp preset: ") + pr.name);
    }
    else if (section == ChordSection)
    {
        int i = presetBox.getSelectedItemIndex();
        int r = juce::jmax (0, rhythmBox.getSelectedItemIndex());
        if (i < 0) return;
        int bars = 4;
        proc.setPattern (ChordSection, makeChordPattern (chordProgressions()[(size_t) i], chordRhythms()[(size_t) r],
                                                         s.timeSig, s.section[ChordSection].rate, bars));
        setParam (PID::sec (ChordSection, "bars"), (float) bars);
        if (onMessage) onMessage (juce::String ("Progression: ") + chordProgressions()[(size_t) i].name);
    }
    grid.refresh();
}

void SectionPanel::generate()
{
    auto s = proc.buildSettings();
    auto& ss = s.section[(size_t) section];
    if (section == ArpSection)
        proc.setPattern (section, generateArp (rng, s.timeSig, ss.rate, ss.bars));
    else
        proc.setPattern (section, generateChords (rng, s.timeSig, ss.rate, ss.bars));
    presetBox.setSelectedId (0, juce::dontSendNotification);
    grid.refresh();
    if (onMessage) onMessage ("Generated a new " + juce::String (section == ArpSection ? "arpeggio" : "progression"));
}

void SectionPanel::refresh()
{
    grid.refresh();
    if (section == RecordSection)
    {
        auto st = proc.engine.getRecState();
        recButton.setButtonText (st == Engine::RecState::Idle ? "REC" : st == Engine::RecState::Armed ? "ARMED" : "STOP");
        recButton.setToggleState (st != Engine::RecState::Idle, juce::dontSendNotification);
        if (lastRecState == Engine::RecState::Recording && st == Engine::RecState::Idle) grid.fitRecordView();
        lastRecState = st;
    }
}

void SectionPanel::paint (juce::Graphics& g)
{
    auto* lf = dynamic_cast<ChordpeggioLookAndFeel*> (&getLookAndFeel());
    auto& t = lf != nullptr ? lf->getTheme() : getThemes().front();
    auto r = getLocalBounds().toFloat().reduced (2.0f);
    g.setColour (t.panel);
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (t.panelHeader);
    g.fillRoundedRectangle (r.withHeight (32.0f), 8.0f);
    g.fillRect (r.withHeight (16.0f).withY (r.getY() + 16.0f));
    g.setColour (accent());
    g.fillRoundedRectangle (r.getX(), r.getY() + 6, 4.0f, r.getHeight() - 12, 2.0f);
    g.setColour (t.line);
    g.drawRoundedRectangle (r, 8.0f, 1.0f);
}

void SectionPanel::resized()
{
    auto r = getLocalBounds().reduced (8, 4);
    auto header = r.removeFromTop (28).reduced (0, 2);
    r.removeFromTop (6);

    enableButton.setBounds (header.removeFromLeft (84));
    header.removeFromLeft (8);
    auto place = [&] (juce::Component& c, int w) { c.setBounds (header.removeFromLeft (w)); header.removeFromLeft (5); };
    if (section == ArpSection) { place (presetBox, 170); place (generateButton, 84); }
    else if (section == ChordSection) { place (presetBox, 190); place (rhythmBox, 110); place (generateButton, 84); }
    else { place (recButton, 74); place (quantizeButton, 84); place (overdubButton, 80); place (fitButton, 44); }
    place (paintButton, 62);

    auto placeRight = [&] (juce::Component& c, int w) { c.setBounds (header.removeFromRight (w)); header.removeFromRight (5); };
    placeRight (dragButton, 56);
    placeRight (exportButton, 62);
    placeRight (importButton, 62);
    placeRight (clearButton, 54);

    // left controls column
    auto left = r.removeFromLeft (juce::jlimit (270, 340, getWidth() / 5));
    r.removeFromLeft (8);
    grid.setBounds (r);

    auto combos = left.removeFromTop (24);
    auto comboSlot = [&] (juce::Label& l, juce::ComboBox& b, int w)
    {
        auto s = combos.removeFromLeft (w);
        l.setBounds (s.removeFromLeft (juce::jmin (50, (int) (w * 0.38f))));
        b.setBounds (s.reduced (0, 1));
        combos.removeFromLeft (4);
    };
    if (section == ChordSection)
    {
        // three combos: only the rate keeps a label, type and voicing are self-describing
        extraLabel1.setVisible (false); extraLabel2.setVisible (false);
        int cw = (combos.getWidth() - 8) / 3;
        comboSlot (rateLabel, rateBox, cw + 20);
        extraBox1.setBounds (combos.removeFromLeft (cw - 10).reduced (0, 1)); combos.removeFromLeft (4);
        extraBox2.setBounds (combos.reduced (0, 1));
    }
    else
    {
        int cw = combos.getWidth() / 2;
        comboSlot (rateLabel, rateBox, cw);
        comboSlot (extraLabel1, extraBox1, cw);
    }
    left.removeFromTop (4);

    const int n = knobs.size();
    const int cols = (n + 1) / 2;
    const int rows = left.getHeight() >= 120 ? 2 : 1;
    const int perRow = rows == 2 ? cols : n;
    const int kw = left.getWidth() / juce::jmax (1, perRow);
    const int kh = left.getHeight() / rows;
    for (int i = 0; i < n; ++i)
    {
        int row = i / perRow, col = i % perRow;
        knobs[i]->setBounds (left.getX() + col * kw, left.getY() + row * kh, kw, kh);
    }
}
