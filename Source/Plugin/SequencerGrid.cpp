#include "SequencerGrid.h"

using namespace cp;

static constexpr float kGutter = 64.0f;
static constexpr float kBarStrip = 16.0f;

SequencerGrid::SequencerGrid (ChordpeggioProcessor& p, int s) : proc (p), section (s)
{
    setRepaintsOnMouseActivity (false);
    setWantsKeyboardFocus (true);
    setMouseClickGrabsKeyboardFocus (true);
    refresh();
}

// ---------------------------------------------------------------------------- zoom / scroll
double SequencerGrid::visibleSteps() const { return juce::jmax (1.0, (double) totalSteps() / zoomX); }

void SequencerGrid::clampScroll()
{
    scrollStep = juce::jlimit (0.0, juce::jmax (0.0, (double) totalSteps() - visibleSteps()), scrollStep);
    if (zoomX <= 1.0f) scrollStep = 0;
}

float SequencerGrid::xForStep (double step) const
{
    return gridArea().getX() + (float) ((step - scrollStep) * stepWidth());
}

void SequencerGrid::setZoom (float z, float anchorX)
{
    z = juce::jlimit (1.0f, 16.0f, z);
    if (std::abs (z - zoomX) < 1e-4f) return;
    auto area = gridArea();
    if (anchorX < area.getX() || anchorX > area.getRight())
        anchorX = (playStep >= 0 && xForStep (playStep) >= area.getX() && xForStep (playStep) <= area.getRight())
                      ? xForStep (playStep) : area.getCentreX();
    const double anchorStep = scrollStep + (anchorX - area.getX()) / stepWidth();
    zoomX = z;
    scrollStep = anchorStep - (anchorX - area.getX()) / stepWidth();
    clampScroll();
    lastSignature = {};
    refresh();
    if (onMessage) onMessage (zoomX <= 1.0f ? juce::String ("Zoom: whole pattern")
                                            : "Zoom " + juce::String (zoomX, 1) + "x  (Ctrl+wheel or + / - to zoom, wheel scrolls, 0 resets)");
}

void SequencerGrid::mouseEnter (const juce::MouseEvent&)
{
    // so + / - zoom the sequencer under the mouse. Never when another of our windows is in front
    // (the VST scanner, a plug-in editor): taking focus would pull the main window over it.
    if (! isShowing() || hasKeyboardFocus (false)) return;
    auto* active = juce::TopLevelWindow::getActiveTopLevelWindow();
    if (active != nullptr && active != getTopLevelComponent()) return;
    if (auto* peer = getPeer(); peer == nullptr || ! peer->isFocused()) return;
    grabKeyboardFocus();
}

bool SequencerGrid::keyPressed (const juce::KeyPress& k)
{
    const auto c = k.getTextCharacter();
    const int code = k.getKeyCode();
    float mx = getMouseXYRelative().toFloat().x;
    if (c == '+' || c == '=' || code == juce::KeyPress::numberPadAdd) { setZoom (zoomX * 1.5f, mx); return true; }
    if (c == '-' || c == '_' || code == juce::KeyPress::numberPadSubtract) { setZoom (zoomX / 1.5f, mx); return true; }
    if (c == '0' && zoomX > 1.0f) { setZoom (1.0f); return true; }
    if (zoomX > 1.0f && (code == juce::KeyPress::leftKey || code == juce::KeyPress::rightKey))
    {
        scrollStep += (code == juce::KeyPress::leftKey ? -1.0 : 1.0) * visibleSteps() * 0.25;
        clampScroll(); lastSignature = {}; refresh();
        return true;
    }
    return false;
}

int SequencerGrid::bassRootDegree() const
{
    if (settings.bassMode == BassMode::PedalTonic) return 0;
    if (settings.bassMode == BassMode::FollowChord && proc.engine.getPlayStep (BassSection) >= 0)
        return proc.engine.getLabelChordDegree();
    return degreeOffset;
}

// ---------------------------------------------------------------------------- chord notes view
std::vector<int> SequencerGrid::chordPitches (const SeqNote& n) const
{
    auto notes = buildChord (tonic, settings.scale, n.row + degreeOffset, settings.chordType,
                             n.inversion >= 0 ? n.inversion : settings.inversion, settings.voicing);
    for (auto& x : notes) x = juce::jlimit (0, 127, x + 12 * settings.section[ChordSection].octave);
    return notes;
}

int SequencerGrid::degreeForPitch (int pitch) const
{
    int best = 0, bestDist = 999;
    for (int r = 0; r < 14; ++r)
    {
        int root = degreeToNote (tonic, settings.scale, r + degreeOffset) + 12 * settings.section[ChordSection].octave;
        int d = std::abs (root - pitch);
        if (d < bestDist) { bestDist = d; best = r; }
    }
    return best;
}

void SequencerGrid::updateNotesRange()
{
    int lo = 127, hi = 0;
    for (auto& n : pattern.notes)
        for (int x : chordPitches (n)) { lo = juce::jmin (lo, x); hi = juce::jmax (hi, x); }
    if (lo > hi)
    {
        lo = degreeToNote (tonic, settings.scale, degreeOffset) + 12 * settings.section[ChordSection].octave;
        hi = lo + 19;
    }
    notesRowsN = juce::jlimit (18, 48, hi - lo + 5);
    notesLow = juce::jlimit (0, 127 - notesRowsN + 1, lo - 2 - (notesRowsN - (hi - lo + 5)) / 2 + notesScroll);
}

void SequencerGrid::setNotesView (bool on)
{
    if (section != ChordSection) return;
    notesView = on;
    notesScroll = 0;
    lastSignature = {};
    refresh();
}

juce::Rectangle<float> SequencerGrid::pitchRect (const SeqNote& n, int pitch) const
{
    return { xForStep (n.start), yForRow (pitch), juce::jmax (3.0f, (float) n.length * stepWidth()), rowHeight() };
}

juce::Colour SequencerGrid::accent() const
{
    auto* lf = dynamic_cast<ChordpeggioLookAndFeel*> (&getLookAndFeel());
    auto& t = lf != nullptr ? lf->getTheme() : getThemes().front();
    return section == ArpSection ? t.arp : section == ChordSection ? t.chord : section == MelodySection ? t.melody
         : section == BassSection ? t.bass : section == CounterSection ? t.counter : section == DrumsSection ? t.drums : t.record;
}

int SequencerGrid::numRows() const
{
    switch (section)
    {
        case ArpSection: return 12;
        case ChordSection: return notesView ? notesRowsN : 14;
        case MelodySection: return kMelodyRows;
        case BassSection: return kBassRows;
        case CounterSection: return kCounterRows;
        case DrumsSection: return kDrumRows;
        default: return 25;
    }
}

int SequencerGrid::totalSteps() const
{
    auto& ss = settings.section[(size_t) section];
    return stepsPerBar (settings.timeSig, ss.rate) * juce::jlimit (1, kMaxBars, ss.bars);
}

juce::Rectangle<float> SequencerGrid::gridArea() const
{
    return getLocalBounds().toFloat().withTrimmedTop (kBarStrip + 2.0f).withTrimmedLeft (kGutter).reduced (0, 1);
}

juce::Rectangle<float> SequencerGrid::barStripArea() const
{
    return getLocalBounds().toFloat().withHeight (kBarStrip);
}

int SequencerGrid::barAtX (float x) const
{
    if (x < kGutter) return -1;
    const int perBar = stepsPerBar (settings.timeSig, settings.section[(size_t) section].rate);
    return juce::jlimit (0, juce::jlimit (1, kMaxBars, settings.section[(size_t) section].bars) - 1,
                         (int) (scrollStep + ((double) x - gridArea().getX()) / stepWidth()) / juce::jmax (1, perBar));
}

bool SequencerGrid::stepEditable (double step) const
{
    if (selectedBar < 0) return true;
    const int perBar = stepsPerBar (settings.timeSig, settings.section[(size_t) section].rate);
    return step >= selectedBar * perBar && step < (selectedBar + 1) * perBar;
}

double SequencerGrid::barEnd (double step) const
{
    if (selectedBar < 0) return totalSteps();
    const int perBar = stepsPerBar (settings.timeSig, settings.section[(size_t) section].rate);
    return juce::jmin ((double) totalSteps(), (std::floor (step / perBar) + 1) * perBar);
}

void SequencerGrid::setSelectedBar (int bar)
{
    int bars = juce::jlimit (1, kMaxBars, settings.section[(size_t) section].bars);
    selectedBar = (bar >= 0 && bar < bars) ? bar : -1;
    lastSignature = {};
    refresh();
    if (onBarSelected) onBarSelected (selectedBar);
}

float SequencerGrid::stepWidth() const { return gridArea().getWidth() / (float) visibleSteps(); }
float SequencerGrid::rowHeight() const { return gridArea().getHeight() / (float) numRows(); }

int SequencerGrid::rowValueAt (float y) const
{
    int visual = juce::jlimit (0, numRows() - 1, (int) ((y - gridArea().getY()) / rowHeight()));
    int idx = numRows() - 1 - visual;
    return pitchRows() ? lowRow() + idx : idx;
}

float SequencerGrid::yForRow (int rowValue) const
{
    int idx = pitchRows() ? rowValue - lowRow() : rowValue;
    return gridArea().getY() + (numRows() - 1 - idx) * rowHeight();
}

double SequencerGrid::stepAt (float x) const
{
    return juce::jlimit (0.0, (double) totalSteps() - 1e-3, scrollStep + (double) ((x - gridArea().getX()) / stepWidth()));
}

juce::Rectangle<float> SequencerGrid::noteRect (const SeqNote& n) const
{
    return { xForStep (n.start), yForRow (n.row),
             juce::jmax (3.0f, (float) n.length * stepWidth()), rowHeight() };
}

int SequencerGrid::noteIndexAt (juce::Point<float> p) const
{
    for (int i = (int) pattern.notes.size() - 1; i >= 0; --i)
    {
        auto& n = pattern.notes[(size_t) i];
        if (notesView)
        {
            for (int x : chordPitches (n))
                if (pitchRect (n, x).contains (p)) return i;
        }
        else if (noteRect (n).contains (p)) return i;
    }
    return -1;
}

juce::String SequencerGrid::rowLabel (int row) const
{
    const int go = 12 * settings.globalOctave;   // the global Octave moves the labels too
    if (section == ArpSection)
    {
        int n = Engine::arpRowToNote (pool, row, settings.arpMode, settings.key, settings.scale);
        n += 12 * settings.section[ArpSection].octave + go;
        return juce::String (row + 1) + "  " + juce::String (noteNameInKey (juce::jlimit (0, 127, n), settings.key, settings.scale));
    }
    if (section == DrumsSection)
        return drumRowNames()[(size_t) juce::jlimit (0, kDrumRows - 1, row)];
    if (section == CounterSection)
    {
        int n = Engine::counterRowToNote (row, settings, tonic, degreeOffset, {}, false, -1) + go
              + 12 * settings.section[CounterSection].octave;
        int deg = row - kCounterRowOffset;
        return juce::String (deg + 1) + "  " + juce::String (noteNameInKey (juce::jlimit (0, 127, n), settings.key, settings.scale));
    }
    if (section == ChordSection && ! notesView)
        return juce::String (romanNumeral (settings.scale, row + degreeOffset)) + "  "
             + juce::String (chordName (tonic, settings.scale, row + degreeOffset, settings.chordType));
    if (section == MelodySection)
    {
        int n = Engine::melodyRowToNote (row, settings, tonic, degreeOffset, {}, false) + 12 * settings.section[MelodySection].octave + go;
        int deg = row - kMelodyRowOffset;
        return juce::String (deg + 1) + "  " + juce::String (noteNameInKey (juce::jlimit (0, 127, n), settings.key, settings.scale));
    }
    if (section == BassSection)
    {
        static const char* iv[] = { "R", "2", "3", "4", "5", "6", "7" };
        int deg = row - kBassRowOffset;
        int oct = (int) std::floor (deg / 7.0);
        juce::String name = iv[((deg % 7) + 7) % 7];
        if (oct > 0) name << "+"; else if (oct < 0) name << "-";
        int bt = settings.bassMode == BassMode::PedalTonic ? 48 + settings.key : tonic;
        int n = Engine::bassRowToNote (row, settings, bt, bassRootDegree()) + 12 * settings.section[BassSection].octave + go;
        return name + "  " + juce::String (noteNameInKey (juce::jlimit (0, 127, n), settings.key, settings.scale));
    }
    return noteNameInKey (juce::jlimit (0, 127, row + go), settings.key, settings.scale);
}

juce::String SequencerGrid::noteLabel (const SeqNote& n) const
{
    if (section == ArpSection)
    {
        int note = Engine::arpRowToNote (pool, n.row, settings.arpMode, settings.key, settings.scale);
        return noteNameInKey (juce::jlimit (0, 127, note + 12 * (settings.section[ArpSection].octave + settings.globalOctave)), settings.key, settings.scale);
    }
    if (section == ChordSection)
        return chordNameWithBass (tonic, settings.scale, n.row + degreeOffset, settings.chordType,
                                  n.inversion >= 0 ? n.inversion : settings.inversion, settings.voicing);
    if (section == MelodySection || section == BassSection || section == CounterSection)
        return rowLabel (n.row).fromFirstOccurrenceOf ("  ", false, false);
    if (section == DrumsSection) return {};
    return noteNameInKey (juce::jlimit (0, 127, n.row + 12 * (settings.section[RecordSection].octave + settings.globalOctave)), settings.key, settings.scale);
}

void SequencerGrid::refresh()
{
    settings = proc.buildSettings();
    const int view = juce::jlimit (0, cp::kMaxPatterns - 1, proc.viewPattern[(size_t) section]);
    pattern = view == 0 || proc.isPatternOwned (section, view) ? proc.getPatternN (section, view) : Pattern();
    pool = proc.engine.getLabelPool();
    if (pool.empty())
    {
        // the audio thread hasn't run yet (no device / host stopped): derive labels from the settings
        pool = Engine::defaultTriad (settings);
        Engine::chordTonic (pool.front(), settings, tonic, degreeOffset);
    }
    else
    {
        tonic = proc.engine.getLabelTonic();
        degreeOffset = proc.engine.getLabelDegreeOffset();
    }
    playStep = proc.engine.getPlayStep (section);
    // v9: the grid shows the pattern picked with the numbered squares (1 = the generated one).
    // Patterns 2..4 are made from pattern 1 until you edit them. While the shown pattern plays one
    // of its Var variations, the grid shows that variation, except under the mouse (where you edit).
    shownVariant = view * 4;
    {
        auto& ss = settings.section[(size_t) section];
        const int pv = proc.engine.getPlayingVariant (section);
        const bool editing = isMouseOverOrDragging (true) || drag != Drag::None;
        const bool showVar = playStep >= 0 && pv > 0 && pv / 4 == view && (pv % 4) != 0 && ! editing;
        if (view > 0 || showVar)
        {
            auto base = proc.getPattern (section);
            auto user = proc.userPatternSet();
            std::array<const Pattern*, kMaxPatterns - 1> up {};
            for (int k = 0; k < kMaxPatterns - 1; ++k) if (user.owned[(size_t) section][(size_t) k]) up[(size_t) k] = &user.patterns[(size_t) section][(size_t) k];
            auto st = settings;
            st.section[(size_t) section].patterns = kMaxPatterns;   // every square has a pattern to show
            juce::String vs;
            vs << base.toString() << "|" << ss.seed << ss.bars << (int) ss.rate << (int) ss.varLoop
               << (int) ss.varMore[0] << (int) ss.varMore[1] << (int) ss.varMore[2] << (int) ss.varMore[3] << (int) ss.varMore[4]
               << settings.timeSig.num << settings.timeSig.den << settings.key << settings.scale;
            for (auto* u : up) vs << "|" << (u != nullptr ? juce::String (u->toString()) : juce::String ("-"));
            if (vs != variantsSig) { variantsSig = vs; Engine::buildVariants (st, base, section, variants, up); }
            if (view > 0) pattern = variants.pattern[(size_t) view];
            if (showVar && ! base.empty())
            {
                pattern = Engine::variantPattern (variants, base, view, pv % 4);
                shownVariant = pv;
            }
        }
    }
    preview = Engine::previewSection (settings, pattern, section);
    if (notesView) updateNotesRange();
    clampScroll();
    // zoomed in: page along with the playhead
    if (zoomX > 1.0f && playStep >= 0 && playStep != lastPlayStep && drag == Drag::None
        && (playStep < scrollStep || playStep >= scrollStep + visibleSteps()))
    {
        scrollStep = std::floor (playStep / visibleSteps()) * visibleSteps();
        clampScroll();
    }
    lastPlayStep = playStep;
    if (selectedBar >= juce::jlimit (1, kMaxBars, settings.section[(size_t) section].bars)) { selectedBar = -1; if (onBarSelected) onBarSelected (-1); }

    // repaint only when something visible changed
    juce::String sig;
    sig << pattern.toString() << "|" << playStep << "|" << tonic << "|" << degreeOffset << "|" << (int) dropHover
        << "|" << settings.key << settings.scale << (int) settings.chordType << (int) settings.arpMode
        << settings.section[(size_t) section].bars << (int) settings.section[(size_t) section].rate
        << settings.section[(size_t) section].octave << settings.timeSig.num << settings.timeSig.den << recordViewLow
        << "|" << selectedBar << "|" << settings.inversion << (int) settings.voicing << "|" << zoomX << "|" << scrollStep
        << "|" << (int) notesView << notesLow << "|" << (int) settings.melodyMode << (int) settings.bassMode
        << proc.engine.getLabelChordDegree() << "|" << shownVariant << "|" << settings.globalOctave << (int) settings.counterMode;
    {
        // the knobs drawn in the grid
        auto& ss = settings.section[(size_t) section];
        sig << "|" << ss.gate << "," << ss.density << "," << ss.rests << "," << ss.accents << "," << ss.velocity << ","
            << (int) ss.noteLength << "," << ss.seed << "," << ss.range << "," << (int) Engine::audible (settings, section)
            << "," << (int) ss.enabled;
    }
    for (int n : pool) sig << "," << n;
    if (sig != lastSignature) { lastSignature = sig; repaint(); }
}

void SequencerGrid::fitRecordView()
{
    if (section != RecordSection) return;
    auto p = proc.getPattern (section);
    if (p.empty()) return;
    int lo = 127, hi = 0;
    for (auto& n : p.notes) { lo = juce::jmin (lo, n.row); hi = juce::jmax (hi, n.row); }
    int mid = (lo + hi) / 2;
    recordViewLow = juce::jlimit (0, 127 - numRows() + 1, mid - numRows() / 2);
    refresh();
}

void SequencerGrid::paint (juce::Graphics& g)
{
    auto* lf = dynamic_cast<ChordpeggioLookAndFeel*> (&getLookAndFeel());
    auto& t = lf != nullptr ? lf->getTheme() : getThemes().front();
    auto area = gridArea();
    const int rows = numRows(), steps = totalSteps();
    const float sw = stepWidth(), rh = rowHeight();
    const auto col = accent();

    g.setColour (t.grid);
    g.fillRect (area);
    const double firstVisible = scrollStep, lastVisible = scrollStep + visibleSteps();

    // bar selector strip: "ALL" in the gutter, then one cell per bar
    {
        const int perBarS = stepsPerBar (settings.timeSig, settings.section[(size_t) section].rate);
        const int bars = juce::jlimit (1, kMaxBars, settings.section[(size_t) section].bars);
        auto strip = barStripArea();
        g.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
        auto allCell = juce::Rectangle<float> (2.0f, strip.getY() + 1, kGutter - 8, strip.getHeight() - 2);
        g.setColour (selectedBar < 0 ? col : t.gridAlt);
        g.fillRoundedRectangle (allCell, 3.0f);
        g.setColour (selectedBar < 0 ? (col.getPerceivedBrightness() > 0.6f ? juce::Colours::black : juce::Colours::white) : t.textDim);
        g.drawText ("ALL BARS", allCell, juce::Justification::centred);
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (juce::Rectangle<float> (area.getX(), strip.getY(), area.getWidth(), strip.getHeight()).toNearestInt());
        for (int b = 0; b < bars; ++b)
        {
            auto cell = juce::Rectangle<float> (xForStep (b * perBarS) + 1, strip.getY() + 1,
                                                (float) perBarS * sw - 2, strip.getHeight() - 2);
            if (cell.getRight() < area.getX() || cell.getX() > area.getRight()) continue;
            bool sel = selectedBar == b;
            g.setColour (sel ? col : t.gridAlt);
            g.fillRoundedRectangle (cell, 3.0f);
            g.setColour (sel ? (col.getPerceivedBrightness() > 0.6f ? juce::Colours::black : juce::Colours::white) : t.textDim);
            g.drawText ("Bar " + juce::String (b + 1), cell, juce::Justification::centred, false);
        }
    }

    // row stripes + gutter labels
    g.setFont (juce::Font (juce::FontOptions (juce::jlimit (7.5f, 12.0f, rh * 0.85f))));
    for (int v = 0; v < rows; ++v)
    {
        int idx = rows - 1 - v;
        int rowValue = pitchRows() ? lowRow() + idx : idx;
        float y = area.getY() + v * rh;
        bool shade = pitchRows() ? juce::MidiMessage::isMidiNoteBlack (rowValue)
                   : section == ChordSection ? (rowValue % 7 == 0)
                   : section == MelodySection ? (((rowValue - kMelodyRowOffset) % 7 + 7) % 7 == 0)
                   : section == BassSection ? (((rowValue - kBassRowOffset) % 7 + 7) % 7 == 0)
                   : (rowValue % 2 == 1);
        if (shade) { g.setColour (t.gridAlt); g.fillRect (area.getX(), y, area.getWidth(), rh); }
        g.setColour (t.line.withAlpha (0.5f));
        g.drawHorizontalLine ((int) y, area.getX(), area.getRight());
        if (rh >= 6.0f)
        {
            g.setColour (shade ? t.textDim : t.text.withAlpha (0.8f));
            g.drawText (rowLabel (rowValue), juce::Rectangle<float> (2, y, kGutter - 6, rh), juce::Justification::centredLeft, false);
        }
    }

    juce::Graphics::ScopedSaveState clipState (g);
    g.reduceClipRegion (area.toNearestInt());

    // vertical lines: steps, beats, bars
    const int perBar = stepsPerBar (settings.timeSig, settings.section[(size_t) section].rate);
    const double beatQ = 4.0 / settings.timeSig.den;
    const double perBeat = beatQ / rateToQuarters (settings.section[(size_t) section].rate);
    for (int s = juce::jmax (0, (int) firstVisible); s <= juce::jmin (steps, (int) std::ceil (lastVisible)); ++s)
    {
        float x = xForStep (s);
        bool bar = s % perBar == 0;
        bool beat = perBeat >= 1.0 && std::fmod (s, perBeat) < 1e-6;
        if (! bar && ! beat && sw < 5) continue;
        g.setColour (bar ? t.barLine : beat ? t.line : t.line.withAlpha (0.35f));
        g.fillRect (x - (bar ? 1.0f : 0.5f), area.getY(), bar ? 2.0f : 1.0f, area.getHeight());
        if (bar && s < steps)
        {
            g.setColour (t.textDim.withAlpha (0.5f));
            g.setFont (juce::Font (juce::FontOptions (10.0f)));
            g.drawText (juce::String (s / perBar + 1), juce::Rectangle<float> (x + 3, area.getY() + 1, 20, 11), juce::Justification::topLeft);
        }
    }

    // playhead
    if (playStep >= 0 && playStep < steps)
    {
        g.setColour (col.withAlpha (0.16f));
        g.fillRect (xForStep (playStep), area.getY(), sw, area.getHeight());
    }

    // notes, drawn the way they will play: Rests and Density drop-outs become faint ghosts,
    // Density fills appear as dashed notes, Accents get a bright cap, the filled part shows the
    // real length (Gate / Note Length) and the brightness the real velocity (Velocity knob).
    const bool canSound = Engine::audible (settings, section);
    auto dashed = [&] (juce::Rectangle<float> r, juce::Colour c)
    {
        juce::Path pth;
        pth.addRoundedRectangle (r, juce::jmin (3.0f, r.getHeight() * 0.3f));
        juce::Path d;
        const float dash[] = { 3.0f, 2.5f };
        juce::PathStrokeType (1.2f).createDashedStroke (d, pth, dash, 2);
        g.setColour (c);
        g.fillPath (d);
    };
    auto textOn = [] (juce::Colour c) { return c.getPerceivedBrightness() > 0.6f ? juce::Colours::black : juce::Colours::white; };
    size_t pi = 0;   // preview entries follow the pattern's notes (those inside the loop), fills come last
    for (auto& n : pattern.notes)
    {
        if (n.start >= steps) continue;
        const PreviewNote* pv = pi < preview.size() ? &preview[pi] : nullptr;
        ++pi;
        if (n.start + n.length < firstVisible || n.start > lastVisible) continue;
        const bool silent = pv != nullptr && (pv->state == PreviewNote::Rest || pv->state == PreviewNote::Dropped);
        const float vel = pv != nullptr ? pv->velocity : n.velocity;
        const bool accentOn = pv != nullptr && pv->accent && ! silent;
        bool playing = playStep >= 0 && playStep >= (int) n.start && playStep < n.start + n.length;
        auto c = col.withMultipliedAlpha (0.35f + 0.65f * juce::jlimit (0.0f, 1.0f, vel));
        if (playing && ! silent) c = c.brighter (0.5f);

        if (notesView)
        {
            auto ps = chordPitches (n);
            for (size_t k = 0; k < ps.size(); ++k)
            {
                auto r = pitchRect (n, ps[k]).reduced (1.0f, juce::jmin (1.0f, rh * 0.06f));
                if (r.getBottom() < area.getY() || r.getY() > area.getBottom() - 1) continue;
                if (silent) { dashed (r, col.withAlpha (0.35f)); continue; }
                if (pv != nullptr) r.setWidth (juce::jmax (3.0f, (float) pv->length * sw - 2.0f));
                g.setColour (k == 0 ? c.brighter (0.15f) : c);
                g.fillRoundedRectangle (r, juce::jmin (3.0f, r.getHeight() * 0.3f));
                if (accentOn) { g.setColour (t.text); g.fillRect (r.getX() + 1, r.getY(), juce::jmin (r.getWidth() - 2, 8.0f), 2.0f); }
                if (r.getWidth() > 18 && r.getHeight() >= 7)
                {
                    g.setColour (textOn (c));
                    g.setFont (juce::Font (juce::FontOptions (juce::jlimit (7.0f, 11.0f, r.getHeight() * 0.9f), juce::Font::bold)));
                    juce::String txt = noteNameInKey (ps[k], settings.key, settings.scale);
                    if (k == 0 && r.getWidth() > 60) txt << "  " << noteLabel (n);
                    g.drawText (txt, r.reduced (3, 0), juce::Justification::centredLeft, true);
                }
            }
            continue;
        }

        auto drawn = noteRect (n).reduced (1.0f, juce::jmin (1.0f, rh * 0.06f));
        if (drawn.getBottom() < area.getY() || drawn.getY() > area.getBottom() - 1) continue;
        if (silent)
        {
            // a rest / dropped note: ghost outline with an x
            auto r = drawn.getIntersection (area);
            g.setColour (col.withAlpha (0.08f));
            g.fillRoundedRectangle (r, juce::jmin (4.0f, r.getHeight() * 0.3f));
            dashed (r, col.withAlpha (0.4f));
            if (r.getHeight() >= 6 && r.getWidth() >= 8)
            {
                auto m = r.withSizeKeepingCentre (juce::jmin (r.getHeight(), r.getWidth()) * 0.5f, juce::jmin (r.getHeight(), r.getWidth()) * 0.5f);
                g.setColour (col.withAlpha (0.55f));
                g.drawLine (m.getX(), m.getY(), m.getRight(), m.getBottom(), 1.2f);
                g.drawLine (m.getX(), m.getBottom(), m.getRight(), m.getY(), 1.2f);
            }
            continue;
        }
        // drawn length as a thin outline, the sounding length filled
        auto sounding = drawn;
        if (pv != nullptr) sounding.setWidth (juce::jmax (3.0f, (float) pv->length * sw - 2.0f));
        if (std::abs (sounding.getWidth() - drawn.getWidth()) > 1.5f)
        {
            g.setColour (col.withAlpha (0.45f));
            g.drawRoundedRectangle (drawn.getIntersection (area), juce::jmin (4.0f, drawn.getHeight() * 0.3f), 1.0f);
        }
        auto r = sounding.getIntersection (area);
        g.setColour (c);
        g.fillRoundedRectangle (r, juce::jmin (4.0f, r.getHeight() * 0.3f));
        if (accentOn)
        {
            g.setColour (t.text);
            g.drawRoundedRectangle (r, juce::jmin (4.0f, r.getHeight() * 0.3f), 1.6f);
            g.fillRect (r.getX() + 1, r.getY() + 0.5f, juce::jmin (r.getWidth() - 2, 10.0f), 2.5f);
        }
        // velocity bar
        g.setColour (t.text.withAlpha (0.55f));
        g.fillRect (r.getX() + 2, r.getBottom() - 2.5f, (r.getWidth() - 4) * juce::jlimit (0.0f, 1.0f, vel), 1.5f);
        if (drawn.getWidth() > 18 && r.getHeight() >= 6)
        {
            g.setColour (textOn (c));
            g.setFont (juce::Font (juce::FontOptions (juce::jlimit (7.0f, 12.0f, r.getHeight() * 0.95f), juce::Font::bold)));
            g.drawText (noteLabel (n) + (accentOn ? ">" : ""), drawn.getIntersection (area).reduced (3, 0), juce::Justification::centredLeft, true);
        }
    }

    // Density above 100%: the extra notes it adds
    for (; pi < preview.size(); ++pi)
    {
        auto& pv = preview[pi];
        if (pv.state != PreviewNote::Fill || pv.start >= steps || pv.start > lastVisible || pv.start + pv.length < firstVisible) continue;
        SeqNote f; f.start = pv.start; f.length = pv.length; f.row = pv.row;
        if (notesView)
        {
            for (int pitch : chordPitches (f))
            {
                auto r = pitchRect (f, pitch).reduced (1.0f, juce::jmin (1.0f, rh * 0.06f));
                r.setWidth (juce::jmax (3.0f, (float) pv.length * sw - 2.0f));
                g.setColour (col.withAlpha (0.22f)); g.fillRoundedRectangle (r, 2.0f);
                dashed (r, col.withAlpha (0.85f));
            }
            continue;
        }
        auto r = noteRect (f).reduced (1.0f, juce::jmin (1.0f, rh * 0.06f));
        if (r.getBottom() < area.getY() || r.getY() > area.getBottom() - 1) continue;
        r = r.getIntersection (area);
        g.setColour (col.withAlpha (0.25f));
        g.fillRoundedRectangle (r, juce::jmin (4.0f, r.getHeight() * 0.3f));
        dashed (r, col.withAlpha (0.9f));
        if (r.getWidth() > 14 && r.getHeight() >= 7)
        {
            g.setColour (t.text.withAlpha (0.8f));
            g.setFont (juce::Font (juce::FontOptions (juce::jlimit (7.0f, 11.0f, r.getHeight() * 0.9f))));
            g.drawText ("+", r, juce::Justification::centred, false);
        }
    }

    // Octave / Range: say where the notes will sound
    {
        auto& ss = settings.section[(size_t) section];
        juce::String info;
        if (ss.octave != 0) info << "Octave " << (ss.octave > 0 ? "+" : "") << ss.octave;
        if (ss.range != 0) info << (info.isEmpty() ? "" : "   ") << "Range " << (ss.range > 0 ? "+" : "") << ss.range
                                << " oct (climbs " << (ss.range > 0 ? "up" : "down") << " each loop)";
        if (info.isNotEmpty())
        {
            g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
            auto box = juce::Rectangle<float> (area.getRight() - 300, area.getY() + 2, 296, 15);
            g.setColour (t.panel.withAlpha (0.75f));
            g.fillRoundedRectangle (box.withLeft (box.getRight() - g.getCurrentFont().getStringWidthFloat (info) - 12), 3.0f);
            g.setColour (col);
            g.drawText (info, box.reduced (6, 0), juce::Justification::centredRight, false);
        }
    }

    // dim the bars that are locked while a single bar is selected
    if (selectedBar >= 0)
    {
        const int perBarD = stepsPerBar (settings.timeSig, settings.section[(size_t) section].rate);
        float x0 = xForStep (selectedBar * perBarD);
        float x1 = x0 + (float) perBarD * sw;
        g.setColour (t.panel.withAlpha (0.55f));
        g.fillRect (juce::Rectangle<float> (area.getX(), area.getY(), x0 - area.getX(), area.getHeight()));
        g.fillRect (juce::Rectangle<float> (x1, area.getY(), area.getRight() - x1, area.getHeight()));
        g.setColour (col);
        g.drawRect (juce::Rectangle<float> (x0, area.getY(), x1 - x0, area.getHeight()), 2.0f);
    }

    if (! canSound || (! settings.section[(size_t) section].enabled && section != RecordSection))
    {
        g.setColour (t.panel.withAlpha (0.55f));
        g.fillRect (area);
        g.setColour (t.text.withAlpha (0.85f));
        g.setFont (juce::Font (juce::FontOptions (20.0f, juce::Font::bold)));
        juce::String why = ! settings.section[(size_t) section].enabled && section != RecordSection ? juce::String ("OFF")
                         : settings.section[(size_t) section].mute ? juce::String ("MUTED") : juce::String ("SILENCED BY SOLO");
        g.drawText (why, area, juce::Justification::centred);
    }
    {
        // which of the section's patterns / loop variations is shown and playing now
        auto& ss = settings.section[(size_t) section];
        const int pv = proc.engine.getPlayingVariant (section);
        const int view = shownVariant / 4;
        if (ss.patternCount() > 1 || ss.anyVar() || view > 0)
        {
            juce::String badge;
            badge << "Pattern " << (view + 1);
            if (shownVariant % 4) badge << "  Variation " << (shownVariant % 4);
            else if (ss.varOn (view)) badge << "  Original";
            if (view > 0 && ! proc.isPatternOwned (section, view)) badge << "  (made from 1)";
            if (pv >= 0 && playStep >= 0 && pv / 4 != view) badge << "  - playing " << (pv / 4 + 1);
            g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
            const float bw = juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), badge) + 12.0f;
            auto br = juce::Rectangle<float> (area.getRight() - bw - 4, area.getY() + 4, bw, 16);
            g.setColour (col.withAlpha (shownVariant % 4 ? 0.9f : 0.55f));
            g.fillRoundedRectangle (br, 4.0f);
            g.setColour (col.getPerceivedBrightness() > 0.6f ? juce::Colours::black : juce::Colours::white);
            g.drawText (badge, br, juce::Justification::centred, false);
        }
    }
    if (pattern.empty())
    {
        g.setColour (t.textDim.withAlpha (0.7f));
        g.setFont (juce::Font (juce::FontOptions (13.0f)));
        juce::String hint = section == RecordSection
            ? "Press REC and play - what you hear is captured here (drop a .mid to import)"
            : "Click to draw notes - right-click erases - mouse wheel sets velocity - drop a .mid to import";
        g.drawText (hint, area, juce::Justification::centred);
    }
    if (dropHover)
    {
        g.setColour (col.withAlpha (0.2f));
        g.fillRect (area);
        g.setColour (col);
        g.drawRect (area, 2.0f);
    }
    if (zoomX > 1.0f)
    {
        // scroll position bar along the bottom of the grid
        const float frac0 = (float) (scrollStep / juce::jmax (1, steps)), frac1 = (float) ((scrollStep + visibleSteps()) / juce::jmax (1, steps));
        g.setColour (t.textDim.withAlpha (0.25f));
        g.fillRect (area.getX(), area.getBottom() - 4.0f, area.getWidth(), 4.0f);
        g.setColour (col.withAlpha (0.8f));
        g.fillRoundedRectangle (area.getX() + frac0 * area.getWidth(), area.getBottom() - 4.0f, (frac1 - frac0) * area.getWidth(), 4.0f, 2.0f);
        g.setColour (t.text.withAlpha (0.7f));
        g.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
        g.drawText (juce::String (zoomX, 1) + "x", area.removeFromTop (12.0f).removeFromRight (34.0f), juce::Justification::centredRight);
    }
    g.setColour (t.barLine);
    g.drawRect (gridArea(), 1.0f);
}

void SequencerGrid::edit (std::function<void (Pattern&)> fn)
{
    const int view = juce::jlimit (0, cp::kMaxPatterns - 1, proc.viewPattern[(size_t) section]);
    if (view == 0) proc.editPattern (section, [&] (Pattern& p) { fn (p); });
    else
    {
        // editing pattern 2..4 makes it the user's own (it stops following pattern 1)
        auto p = pattern;
        fn (p);
        proc.setPatternN (section, view, p);
    }
    pattern = proc.getPatternN (section, view);
    lastSignature = {};
    refresh();
    if (onPatternEdited) onPatternEdited();
}

void SequencerGrid::eraseAt (juce::Point<float> p)
{
    int i = noteIndexAt (p);
    if (i < 0) return;
    auto victim = pattern.notes[(size_t) i];
    if (! stepEditable (victim.start)) return;
    edit ([&] (Pattern& pat)
    {
        for (size_t k = 0; k < pat.notes.size(); ++k)
            if (pat.notes[k].start == victim.start && pat.notes[k].row == victim.row) { pat.notes.erase (pat.notes.begin() + (long) k); break; }
    });
}

void SequencerGrid::paintAt (juce::Point<float> p)
{
    if (! gridArea().contains (p) || noteIndexAt (p) >= 0 || ! stepEditable (stepAt (p.x))) return;
    SeqNote n;
    n.start = std::floor (stepAt (p.x));
    n.row = notesView ? degreeForPitch (rowValueAt (p.y)) : rowValueAt (p.y);
    n.length = 1;
    n.velocity = 0.8f;
    edit ([&] (Pattern& pat) { pat.addOrReplace (n); });
}

void SequencerGrid::mouseDown (const juce::MouseEvent& e)
{
    auto p = e.position;
    moved = false;
    if (barStripArea().contains (p))
    {
        int b = barAtX (p.x);
        setSelectedBar (b == selectedBar ? -1 : b);
        if (onMessage) onMessage (selectedBar < 0 ? juce::String ("Editing all bars")
                                                  : "Bar " + juce::String (selectedBar + 1) + " selected - edits, presets, Generate, Invert and Vary only change this bar");
        return;
    }
    if (! gridArea().contains (p)) return;
    if (! stepEditable (stepAt (p.x)))
    {
        if (onMessage) onMessage ("Bar " + juce::String (selectedBar + 1) + " is selected - click ALL BARS (or the bar again) to edit other bars");
        drag = Drag::None;
        return;
    }

    if (e.mods.isPopupMenu())
    {
        drag = Drag::Erase;
        eraseAt (p);
        return;
    }

    int idx = noteIndexAt (p);
    if (paintMode)
    {
        if (idx >= 0) { drag = Drag::Erase; eraseAt (p); }
        else { drag = Drag::Paint; paintAt (p); }
        return;
    }

    if (idx >= 0)
    {
        dragIndex = idx;
        original = pattern.notes[(size_t) idx];
        dragStartStep = stepAt (p.x);
        dragStartRow = rowValueAt (p.y);
        dragStartPitch = rowValueAt (p.y);
        auto r = noteRect (original);
        drag = (! notesView && r.getRight() - p.x < juce::jmax (5.0f, juce::jmin (10.0f, r.getWidth() * 0.3f))) ? Drag::Resize : Drag::Move;
        return;
    }

    // create a new note; dragging right sets its length
    SeqNote n;
    n.start = std::floor (stepAt (p.x));
    n.row = notesView ? degreeForPitch (rowValueAt (p.y)) : rowValueAt (p.y);
    n.length = 1;
    n.velocity = 0.8f;
    edit ([&] (Pattern& pat) { pat.addOrReplace (n); });
    original = n;
    dragIndex = -1;
    drag = Drag::Create;
}

void SequencerGrid::mouseDrag (const juce::MouseEvent& e)
{
    auto p = e.position;
    if (e.getDistanceFromDragStart() > 3) moved = true;
    switch (drag)
    {
        case Drag::Erase: eraseAt (p); break;
        case Drag::Paint: paintAt (p); break;
        case Drag::Create:
        case Drag::Resize:
        {
            double end = std::floor (stepAt (p.x)) + 1;
            double len = juce::jmax (1.0, end - std::floor (original.start));
            if (section == RecordSection && drag == Drag::Resize)
                len = juce::jmax (0.25, stepAt (p.x) - original.start);
            len = juce::jmin (len, barEnd (original.start) - original.start);
            auto o = original;
            edit ([&] (Pattern& pat)
            {
                for (auto& n : pat.notes)
                    if (n.start == o.start && n.row == o.row) { n.length = len; break; }
            });
            break;
        }
        case Drag::Move:
        {
            if (! moved) break;
            double ds = std::round (stepAt (p.x) - dragStartStep);
            int dr = notesView ? (int) std::lround ((rowValueAt (p.y) - dragStartPitch) * 7.0 / 12.0)
                               : rowValueAt (p.y) - dragStartRow;
            auto moveTo = original;
            moveTo.start = juce::jlimit (0.0, (double) totalSteps() - 1, original.start + ds);
            if (selectedBar >= 0)
            {
                const int perBarM = stepsPerBar (settings.timeSig, settings.section[(size_t) section].rate);
                moveTo.start = juce::jlimit ((double) selectedBar * perBarM, (double) (selectedBar + 1) * perBarM - 1, moveTo.start);
            }
            moveTo.row = original.row + dr;
            if (notesView) moveTo.row = juce::jlimit (0, 13, moveTo.row);
            else if (section != RecordSection) moveTo.row = juce::jlimit (0, numRows() - 1, moveTo.row);
            else moveTo.row = juce::jlimit (0, 127, moveTo.row);
            auto cur = pattern.notes.size() > (size_t) juce::jmax (0, dragIndex) ? pattern.notes[(size_t) juce::jmax (0, dragIndex)] : original;
            edit ([&] (Pattern& pat)
            {
                for (size_t k = 0; k < pat.notes.size(); ++k)
                    if (pat.notes[k].start == cur.start && pat.notes[k].row == cur.row)
                    { pat.notes.erase (pat.notes.begin() + (long) k); break; }
                pat.addOrReplace (moveTo);
            });
            for (size_t k = 0; k < pattern.notes.size(); ++k)
                if (pattern.notes[k].start == moveTo.start && pattern.notes[k].row == moveTo.row) dragIndex = (int) k;
            break;
        }
        default: break;
    }
}

void SequencerGrid::mouseUp (const juce::MouseEvent&)
{
    if (drag == Drag::Move && ! moved)
    {
        auto o = original; // click on a note without dragging deletes it
        edit ([&] (Pattern& pat)
        {
            for (size_t k = 0; k < pat.notes.size(); ++k)
                if (pat.notes[k].start == o.start && pat.notes[k].row == o.row) { pat.notes.erase (pat.notes.begin() + (long) k); break; }
        });
    }
    drag = Drag::None;
    dragIndex = -1;
}

void SequencerGrid::mouseMove (const juce::MouseEvent& e)
{
    int idx = noteIndexAt (e.position);
    if (idx >= 0 && ! paintMode)
    {
        auto r = noteRect (pattern.notes[(size_t) idx]);
        bool edge = ! notesView && r.getRight() - e.position.x < juce::jmax (5.0f, juce::jmin (10.0f, r.getWidth() * 0.3f));
        setMouseCursor (edge ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::DraggingHandCursor);
        setTooltip (noteLabel (pattern.notes[(size_t) idx]) + "  vel " + juce::String ((int) std::lround (pattern.notes[(size_t) idx].velocity * 127)));
    }
    else
    {
        setMouseCursor (paintMode ? juce::MouseCursor::CrosshairCursor : juce::MouseCursor::NormalCursor);
        setTooltip ({});
    }
}

void SequencerGrid::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    const float dy = std::abs (w.deltaY) > std::abs (w.deltaX) ? w.deltaY : -w.deltaX;
    if (e.mods.isCtrlDown() || e.mods.isCommandDown())
    {
        if (std::abs (dy) > 0.0f) setZoom (zoomX * (dy > 0 ? 1.25f : 0.8f), e.position.x);
        return;
    }
    int idx = noteIndexAt (e.position);
    if (idx >= 0)
    {
        auto o = pattern.notes[(size_t) idx];
        if (! stepEditable (o.start)) return;
        if (section == ChordSection && (e.mods.isShiftDown() || e.mods.isAltDown()))
        {
            // shift + wheel cycles this chord's inversion
            int nInv = (int) buildChord (tonic, settings.scale, o.row + degreeOffset, settings.chordType, 0, Voicing::Close).size();
            int cur = o.inversion >= 0 ? o.inversion : settings.inversion;
            int next = ((cur + (w.deltaY > 0 ? 1 : -1)) % juce::jmax (1, nInv) + juce::jmax (1, nInv)) % juce::jmax (1, nInv);
            edit ([&] (Pattern& pat)
            {
                for (auto& n : pat.notes)
                    if (n.start == o.start && n.row == o.row) { n.inversion = next; break; }
            });
            return;
        }
        float delta = w.deltaY > 0 ? 0.05f : -0.05f;
        edit ([&] (Pattern& pat)
        {
            for (auto& n : pat.notes)
                if (n.start == o.start && n.row == o.row) { n.velocity = juce::jlimit (0.05f, 1.0f, n.velocity + delta); break; }
        });
        return;
    }
    if (zoomX > 1.0f && (e.mods.isShiftDown() || ! pitchRows() || std::abs (w.deltaX) > std::abs (w.deltaY)))
    {
        scrollStep -= (dy > 0 ? 1.0 : -1.0) * juce::jmax (1.0, visibleSteps() * 0.125);
        clampScroll(); lastSignature = {}; refresh();
        return;
    }
    if (section == RecordSection)
    {
        recordViewLow = juce::jlimit (0, 127 - numRows() + 1, recordViewLow + (w.deltaY > 0 ? 1 : -1));
        refresh();
        return;
    }
    if (notesView)
    {
        notesScroll = juce::jlimit (-48, 48, notesScroll + (w.deltaY > 0 ? 1 : -1));
        lastSignature = {}; refresh();
        return;
    }
    Component::mouseWheelMove (e, w);
}

bool SequencerGrid::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (auto& f : files) if (f.endsWithIgnoreCase (".mid") || f.endsWithIgnoreCase (".midi")) return true;
    return false;
}

void SequencerGrid::filesDropped (const juce::StringArray& files, int, int)
{
    dropHover = false;
    for (auto& f : files)
    {
        if (! isInterestedInFileDrag ({ f })) continue;
        juce::String err;
        proc.viewPattern[(size_t) section] = 0;   // v9: imports go to pattern 1
        if (proc.importMidi (section, juce::File (f), err))
        {
            if (section == RecordSection) fitRecordView();
            if (onMessage) onMessage ("Imported " + juce::File (f).getFileName());
        }
        else if (onMessage) onMessage ("Import failed: " + err);
        break;
    }
    lastSignature = {};
    refresh();
}
