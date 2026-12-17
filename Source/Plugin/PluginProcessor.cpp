#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "AudioExport.h"
#include "../Engine/Presets.h"
#include <map>

using namespace cp;

static juce::StringArray toSA (const std::vector<std::string>& v)
{
    juce::StringArray a;
    for (auto& s : v) a.add (s);
    return a;
}

juce::AudioProcessorValueTreeState::ParameterLayout ChordpeggioProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> ps;
    auto choice = [&] (const String& id, const String& name, StringArray items, int def)
    { ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, items, def)); };
    auto boolean = [&] (const String& id, const String& name, bool def)
    { ps.push_back (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def)); };
    auto integer = [&] (const String& id, const String& name, int lo, int hi, int def)
    { ps.push_back (std::make_unique<AudioParameterInt> (ParameterID { id, 1 }, name, lo, hi, def)); };
    auto pct = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (juce::roundToInt (v * 100.0f)) + "%"; })
                                              .withValueFromStringFunction ([] (const String& t) { return t.getFloatValue() / 100.0f; });
    auto flt = [&] (const String& id, const String& name, float lo, float hi, float def, bool percent = true)
    {
        if (percent) ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, NormalisableRange<float> (lo, hi), def, pct));
        else ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, NormalisableRange<float> (lo, hi, 0.1f), def,
                               AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 1); })));
    };
    auto signedInt = AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return v > 0 ? "+" + String (v) : String (v); });

    StringArray keys; for (auto k : keyNames()) keys.add (k);
    choice ("key", "Key", keys, 0);
    choice ("scale", "Scale", toSA (scaleNames()), 0);
    boolean ("scaleLock", "Lock To Scale", false);
    integer ("tsNum", "Time Sig Numerator", 1, 16, 4);
    choice ("tsDen", "Time Sig Denominator", { "2", "4", "8", "16" }, 1);
    flt ("bpm", "BPM", 40.0f, 240.0f, 120.0f, false);
    boolean ("sync", "Sync To Host", true);
    boolean ("follow", "Follow", true);
    boolean ("latch", "Latch", false);
    boolean ("play", "Play", false);
    choice ("retrig", "Retrigger", { "Restart", "Continue", "Host" }, 0);
    boolean ("sound", "Sound", true);
    integer ("outCh", "MIDI Out Channel", 1, 16, 1);
    choice ("arpMode", "Arp Mode", { "Chord Tones", "Scale Steps" }, 0);
    choice ("chordType", "Chord Type", toSA (chordTypeNames()), 0);
    integer ("inversion", "Inversion", 0, 3, 0);
    choice ("voicing", "Voicing", toSA (voicingNames()), 0);
    boolean ("quantize", "Auto Quantize", true);
    choice ("qRate", "Quantize Grid", toSA (rateNames()), 3);
    flt ("qStrength", "Quantize Strength", 0.0f, 1.0f, 1.0f);
    boolean ("overdub", "Overdub", false);

    const char* names[] = { "Arp", "Chord", "Record" };
    for (int s = 0; s < NumSections; ++s)
    {
        EngineSettings d;
        auto& ss = d.section[(size_t) s];
        String n = names[s];
        boolean (PID::sec (s, "enabled"), n + (s == RecordSection ? " Playback" : " Enabled"), s != RecordSection);
        integer (PID::sec (s, "bars"), n + " Bars", 1, 8, ss.bars);
        choice (PID::sec (s, "rate"), n + " Rate", toSA (rateNames()), (int) ss.rate);
        ps.push_back (std::make_unique<AudioParameterInt> (ParameterID { PID::sec (s, "octave"), 1 }, n + " Octave", -3, 3, 0, signedInt));
        flt (PID::sec (s, "velocity"), n + " Velocity", 0.0f, 1.5f, s == ChordSection ? 0.8f : 1.0f);
        flt (PID::sec (s, "gate"), n + " Gate", 0.05f, 2.0f, ss.gate);
        flt (PID::sec (s, "density"), n + " Density", 0.0f, 1.0f, 1.0f);
    }
    return { ps.begin(), ps.end() };
}

ChordpeggioProcessor::ChordpeggioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    auto s = buildSettings();
    const ArpPreset* ap = &arpPresets()[0];
    for (auto& a : arpPresets()) if (std::string (a.name) == "Lute Fingerpicking") { ap = &a; break; }
    engine.patterns[ArpSection] = makeArpPattern (*ap, s.timeSig, 1);
    int bars = 4;
    auto& pr = chordProgressions()[0];
    engine.patterns[ChordSection] = makeChordPattern (pr, chordRhythms()[(size_t) pr.rhythm], s.timeSig, s.section[ChordSection].rate, bars);
    for (auto& sp : synthPresets())
        if (synthPresetName == sp.name) pendingSynth = sp.params;
}

ChordpeggioProcessor::~ChordpeggioProcessor() = default;

float ChordpeggioProcessor::p (const juce::String& id) const
{
    if (auto* v = apvts.getRawParameterValue (id)) return v->load();
    jassertfalse;
    return 0.0f;
}

EngineSettings ChordpeggioProcessor::buildSettings() const
{
    EngineSettings s;
    s.key = (int) p ("key");
    s.scale = (int) p ("scale");
    s.scaleLock = p ("scaleLock") > 0.5f;
    s.timeSig.num = (int) p ("tsNum");
    static const int dens[] = { 2, 4, 8, 16 };
    s.timeSig.den = dens[juce::jlimit (0, 3, (int) p ("tsDen"))];
    s.bpm = p ("bpm");
    s.syncToHost = p ("sync") > 0.5f;
    s.follow = p ("follow") > 0.5f;
    s.latch = p ("latch") > 0.5f;
    s.play = p ("play") > 0.5f;
    s.retrigger = (Retrigger) (int) p ("retrig");
    s.outChannel = (int) p ("outCh");
    s.arpMode = (ArpMode) (int) p ("arpMode");
    s.chordType = (ChordType) (int) p ("chordType");
    s.inversion = (int) p ("inversion");
    s.voicing = (Voicing) (int) p ("voicing");
    s.quantize = p ("quantize") > 0.5f;
    s.quantizeRate = (Rate) (int) p ("qRate");
    s.quantizeStrength = p ("qStrength");
    s.overdub = p ("overdub") > 0.5f;
    for (int i = 0; i < NumSections; ++i)
    {
        auto& ss = s.section[(size_t) i];
        ss.enabled = p (PID::sec (i, "enabled")) > 0.5f;
        ss.bars = (int) p (PID::sec (i, "bars"));
        ss.rate = (Rate) (int) p (PID::sec (i, "rate"));
        ss.octave = (int) p (PID::sec (i, "octave"));
        ss.velocity = p (PID::sec (i, "velocity"));
        ss.gate = p (PID::sec (i, "gate"));
        ss.density = p (PID::sec (i, "density"));
    }
    s.recordPlayback = s.section[RecordSection].enabled;
    return s;
}

// ---------------------------------------------------------------------------
void ChordpeggioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    {
        const juce::SpinLock::ScopedLockType sl (engineLock);
        engine.prepare (sampleRate);
    }
    synth.prepare (sampleRate, samplesPerBlock);
    synthDirty = true;
    instrument.prepare (sampleRate, samplesPerBlock);
    inEvents.reserve (1024);
    outEvents.reserve (2048);
    instrumentMidi.ensureSize (4096);
    keyboardState.reset();
}

void ChordpeggioProcessor::releaseResources() { instrument.releaseResources(); }

bool ChordpeggioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void ChordpeggioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();

    keyboardState.processNextMidiBuffer (midi, 0, n, true);

    inEvents.clear();
    for (const auto meta : midi)
    {
        if (meta.numBytes < 1 || meta.numBytes > 3 || meta.data[0] == 0xF0) continue;
        MidiEvent e;
        e.sampleOffset = juce::jlimit (0, juce::jmax (0, n - 1), meta.samplePosition);
        e.status = meta.data[0];
        e.data1 = meta.numBytes > 1 ? meta.data[1] : 0;
        e.data2 = meta.numBytes > 2 ? meta.data[2] : 0;
        inEvents.push_back (e);
    }

    HostInfo host;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            host.valid = pos->getBpm().hasValue();
            host.bpm = pos->getBpm().orFallback (120.0);
            host.playing = pos->getIsPlaying();
            host.ppq = pos->getPpqPosition().orFallback (0.0);
            if (auto ts = pos->getTimeSignature()) { host.timeSig.num = ts->numerator; host.timeSig.den = ts->denominator; }
        }

    auto settings = buildSettings();
    lastBpm.store ((settings.syncToHost && host.valid) ? host.bpm : settings.bpm);
    {
        const juce::SpinLock::ScopedLockType sl (engineLock);
        engine.settings = settings;
        engine.process (inEvents, n, host, outEvents);
    }

    midi.clear();
    for (auto& e : outEvents)
    {
        uint8_t bytes[3] = { e.status, e.data1, e.data2 };
        int len = ((e.status & 0xF0) == 0xC0 || (e.status & 0xF0) == 0xD0) ? 2 : 3;
        midi.addEvent (bytes, len, e.sampleOffset);
    }

    if (p ("sound") < 0.5f) return; // MIDI-out only

    instrumentMidi.clear();
    instrumentMidi.addEvents (midi, 0, n, 0);
    if (instrument.isLoaded() && instrument.process (buffer, instrumentMidi))
        return;

    {
        const juce::SpinLock::ScopedTryLockType sl (synthLock);
        if (sl.isLocked() && synthDirty) { synth.params = pendingSynth; synthDirty = false; }
    }
    auto* l = buffer.getWritePointer (0);
    auto* r = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    if (r != nullptr) synth.render (outEvents, l, r, n);
    else
    {
        juce::HeapBlock<float> tmp ((size_t) n);
        synth.render (outEvents, l, tmp.get(), n);
    }
}

// ---------------------------------------------------------------------------
Pattern ChordpeggioProcessor::getPattern (int s)
{
    const juce::SpinLock::ScopedLockType sl (engineLock);
    return engine.patterns[(size_t) s];
}

void ChordpeggioProcessor::setPattern (int s, const Pattern& pat)
{
    const juce::SpinLock::ScopedLockType sl (engineLock);
    engine.patterns[(size_t) s] = pat;
}

SynthParams ChordpeggioProcessor::getSynthParams()
{
    const juce::SpinLock::ScopedLockType sl (synthLock);
    return pendingSynth;
}

void ChordpeggioProcessor::setSynthParams (const SynthParams& sp, const juce::String& name)
{
    const juce::SpinLock::ScopedLockType sl (synthLock);
    pendingSynth = sp;
    synthDirty = true;
    if (name.isNotEmpty()) synthPresetName = name;
}

// ---------------------------------------------------------------------------
std::unique_ptr<juce::XmlElement> ChordpeggioProcessor::createStateXml (bool includeInstrument)
{
    auto xml = std::make_unique<juce::XmlElement> ("ChordpeggioState");
    xml->setAttribute ("version", 1);
    xml->setAttribute ("theme", themeIndex);
    xml->setAttribute ("editorW", editorWidth);
    xml->setAttribute ("editorH", editorHeight);
    xml->setAttribute ("synth", juce::String (getSynthParams().toString()));
    xml->setAttribute ("synthPreset", synthPresetName);
    if (auto st = apvts.copyState().createXml()) xml->addChildElement (st.release());
    for (int s = 0; s < NumSections; ++s)
    {
        auto* pe = xml->createNewChildElement ("Pattern");
        pe->setAttribute ("index", s);
        pe->setAttribute ("data", juce::String (getPattern (s).toString()));
    }
    if (includeInstrument) xml->addChildElement (instrument.toXml().release());
    return xml;
}

void ChordpeggioProcessor::restoreStateXml (const juce::XmlElement& xml)
{
    if (! xml.hasTagName ("ChordpeggioState")) return;
    themeIndex = xml.getIntAttribute ("theme", themeIndex);
    editorWidth = xml.getIntAttribute ("editorW", editorWidth);
    editorHeight = xml.getIntAttribute ("editorH", editorHeight);
    if (xml.hasAttribute ("synth"))
        setSynthParams (SynthParams::fromString (xml.getStringAttribute ("synth").toStdString()),
                        xml.getStringAttribute ("synthPreset", synthPresetName));
    if (auto* st = xml.getChildByName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*st));
    for (auto* pe : xml.getChildWithTagNameIterator ("Pattern"))
    {
        int s = pe->getIntAttribute ("index", -1);
        if (s >= 0 && s < NumSections)
            setPattern (s, Pattern::fromString (pe->getStringAttribute ("data").toStdString()));
    }
    if (auto* inst = xml.getChildByName ("Instrument"))
    {
        auto copy = std::make_shared<juce::XmlElement> (*inst);
        auto apply = [this, copy] { instrument.fromXml (*copy); stateChanged = true; };
        if (juce::MessageManager::getInstance()->isThisTheMessageThread()) apply();
        else juce::MessageManager::callAsync (apply);
    }
    stateChanged = true;
}

void ChordpeggioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = createStateXml()) copyXmlToBinary (*xml, destData);
}

void ChordpeggioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes)) restoreStateXml (*xml);
}

juce::File ChordpeggioProcessor::getUserFolder (const juce::String& sub) const
{
    auto f = instrument.getAppDataFolder().getChildFile (sub);
    f.createDirectory();
    return f;
}

bool ChordpeggioProcessor::savePresetFile (const juce::File& f)
{
    auto xml = createStateXml();
    return xml != nullptr && xml->writeTo (f);
}

bool ChordpeggioProcessor::loadPresetFile (const juce::File& f)
{
    auto xml = juce::XmlDocument::parse (f);
    if (xml == nullptr || ! xml->hasTagName ("ChordpeggioState")) return false;
    int w = editorWidth, h = editorHeight;
    restoreStateXml (*xml);
    editorWidth = w; editorHeight = h;   // presets don't resize the window
    return true;
}

// ---------------------------------------------------------------------------
juce::StringArray ChordpeggioProcessor::getTemplateNames() const
{
    juce::StringArray names;
    for (auto& f : getUserFolder ("Templates").findChildFiles (juce::File::findFiles, false, "*.cpgtemplate"))
        names.add (f.getFileNameWithoutExtension());
    names.sort (true);
    return names;
}

bool ChordpeggioProcessor::saveTemplate (const juce::String& name)
{
    juce::XmlElement xml ("ChordpeggioTemplate");
    if (instrument.isLoaded())
    {
        xml.setAttribute ("kind", "vst");
        xml.addChildElement (instrument.toXml().release());
    }
    else
    {
        xml.setAttribute ("kind", "internal");
        xml.setAttribute ("synth", juce::String (getSynthParams().toString()));
        xml.setAttribute ("synthPreset", synthPresetName);
    }
    return xml.writeTo (getUserFolder ("Templates").getChildFile (juce::File::createLegalFileName (name) + ".cpgtemplate"));
}

bool ChordpeggioProcessor::loadTemplate (const juce::String& name, juce::String& error)
{
    auto xml = juce::XmlDocument::parse (getUserFolder ("Templates").getChildFile (name + ".cpgtemplate"));
    if (xml == nullptr) { error = "Template not found"; return false; }
    if (xml->getStringAttribute ("kind") == "vst")
    {
        if (auto* inst = xml->getChildByName ("Instrument")) instrument.fromXml (*inst);
        if (! instrument.isLoaded()) { error = "Could not load the template's VST. Has it been scanned?"; return false; }
    }
    else
    {
        instrument.unload();
        setSynthParams (SynthParams::fromString (xml->getStringAttribute ("synth").toStdString()),
                        xml->getStringAttribute ("synthPreset", name));
    }
    return true;
}

// ---------------------------------------------------------------------------
std::vector<TimedNote> ChordpeggioProcessor::renderSectionNotes (int section)
{
    auto s = buildSettings();
    std::array<Pattern, NumSections> pats;
    for (int i = 0; i < NumSections; ++i) pats[(size_t) i] = getPattern (i);
    const double qpb = s.timeSig.quartersPerBar();

    if (section == RecordSection)
    {
        std::vector<TimedNote> notes;
        const double sq = rateToQuarters (s.section[RecordSection].rate);
        for (auto& n : pats[RecordSection].notes)
            notes.push_back ({ n.start * sq, n.length * sq * s.section[RecordSection].gate,
                               juce::jlimit (0, 127, n.row + 12 * s.section[RecordSection].octave),
                               juce::jlimit (1, 127, (int) std::lround (n.velocity * s.section[RecordSection].velocity * 127.0f)) });
        return notes;
    }

    auto held = Engine::defaultTriad (s);
    double bars = s.section[(size_t) section].bars;
    if (section == ArpSection)
    {
        if (s.follow && s.section[ChordSection].enabled)
            bars = std::max (bars, (double) s.section[ChordSection].bars);
        else
            s.section[ChordSection].enabled = false;
        s.section[ArpSection].enabled = true;
    }
    else
    {
        s.section[ArpSection].enabled = false;
        s.section[ChordSection].enabled = true;
    }
    s.section[RecordSection].enabled = false;
    s.recordPlayback = false;
    s.section[ArpSection].density = s.section[ChordSection].density = 1.0f;
    s.bpm = getCurrentBpm();
    return renderNotes (s, pats, held, bars * qpb);
}

juce::File ChordpeggioProcessor::writeSectionMidi (int section, const juce::File& target)
{
    auto notes = renderSectionNotes (section);
    auto s = buildSettings();
    auto bytes = writeMidiFile (notes, getCurrentBpm(), s.timeSig, s.outChannel);
    target.deleteFile();
    if (target.replaceWithData (bytes.data(), bytes.size())) return target;
    return {};
}

bool ChordpeggioProcessor::importMidi (int section, const juce::File& file, juce::String& error)
{
    juce::FileInputStream in (file);
    juce::MidiFile mf;
    if (! in.openedOk() || ! mf.readFrom (in)) { error = "Not a readable MIDI file"; return false; }
    const double ppq = mf.getTimeFormat() > 0 ? mf.getTimeFormat() : 480.0;

    std::vector<TimedNote> notes;
    for (int t = 0; t < mf.getNumTracks(); ++t)
    {
        juce::MidiMessageSequence seq (*mf.getTrack (t));
        seq.updateMatchedPairs();
        for (auto* ev : seq)
        {
            if (! ev->message.isNoteOn()) continue;
            double on = ev->message.getTimeStamp() / ppq;
            double off = ev->noteOffObject != nullptr ? ev->noteOffObject->message.getTimeStamp() / ppq : on + 0.25;
            notes.push_back ({ on, std::max (0.01, off - on), ev->message.getNoteNumber(), ev->message.getVelocity() });
        }
    }
    if (notes.empty()) { error = "The file has no notes"; return false; }
    std::sort (notes.begin(), notes.end(), [] (auto& a, auto& b) { return a.startQ < b.startQ; });

    auto s = buildSettings();
    const double qpb = s.timeSig.quartersPerBar();
    double endQ = 0;
    for (auto& n : notes) endQ = std::max (endQ, n.startQ + n.lengthQ);
    const int bars = juce::jlimit (1, 8, (int) std::ceil (endQ / qpb - 1e-6));
    const double sq = rateToQuarters (s.section[(size_t) section].rate);
    const double total = bars * stepsPerBar (s.timeSig, s.section[(size_t) section].rate);

    Pattern pat;
    if (section == RecordSection)
    {
        pat = notesToRecordPattern (notes, sq);
    }
    else if (section == ArpSection)
    {
        std::vector<int> pitches;
        for (auto& n : notes) pitches.push_back (n.note);
        std::sort (pitches.begin(), pitches.end());
        pitches.erase (std::unique (pitches.begin(), pitches.end()), pitches.end());
        for (auto& n : notes)
        {
            SeqNote sn;
            sn.start = std::round (n.startQ / sq);
            sn.length = std::max (1.0, std::round (n.lengthQ / sq));
            sn.row = (int) (std::find (pitches.begin(), pitches.end(), n.note) - pitches.begin());
            sn.velocity = n.velocity / 127.0f;
            pat.addOrReplace (sn);
        }
    }
    else
    {
        // chords: lowest note of each onset group -> nearest scale degree of the key
        int tonic = 60 + s.key - (s.key > 6 ? 12 : 0);
        std::map<long, TimedNote> lowest;
        for (auto& n : notes)
        {
            long st = std::lround (n.startQ / sq);
            if (! lowest.count (st) || n.note < lowest[st].note) lowest[st] = n;
        }
        int scaleSize = (int) scales()[(size_t) s.scale].intervals.size();
        for (auto& [st, n] : lowest)
        {
            int snapped = snapToScale (n.note, s.key, s.scale);
            int best = 0, bestDist = 999;
            for (int d = -scaleSize * 2; d < scaleSize * 2; ++d)
            {
                int dist = std::abs (degreeToNote (tonic, s.scale, d) - snapped);
                if (dist < bestDist) { bestDist = dist; best = d; }
            }
            SeqNote sn;
            sn.start = (double) st;
            sn.length = std::max (1.0, std::round (n.lengthQ / sq));
            sn.row = ((best % scaleSize) + scaleSize) % scaleSize;
            sn.velocity = n.velocity / 127.0f;
            pat.addOrReplace (sn);
        }
    }
    pat.trimTo (total);
    setPattern (section, pat);
    if (auto* bp = apvts.getParameter (PID::sec (section, "bars")))
        bp->setValueNotifyingHost (bp->convertTo0to1 ((float) bars));
    return true;
}

// ---------------------------------------------------------------------------
juce::File ChordpeggioProcessor::exportAudio (const juce::File& target, juce::String& error)
{
    auto s = buildSettings();
    const double qpb = s.timeSig.quartersPerBar();
    std::vector<TimedNote> notes;
    double quarters;
    if (! getPattern (RecordSection).empty())
    {
        notes = renderSectionNotes (RecordSection);
        quarters = s.section[RecordSection].bars * qpb;
    }
    else
    {
        int bars = std::max (s.section[ArpSection].enabled ? s.section[ArpSection].bars : 0,
                             s.section[ChordSection].enabled ? s.section[ChordSection].bars : 0);
        bars = std::max (bars, 4);
        quarters = bars * qpb;
        std::array<Pattern, NumSections> pats;
        for (int i = 0; i < NumSections; ++i) pats[(size_t) i] = getPattern (i);
        s.recordPlayback = false;
        s.bpm = getCurrentBpm();
        notes = renderNotes (s, pats, Engine::defaultTriad (s), quarters);
    }
    if (notes.empty()) { error = "Nothing to export: record something or enable the Arp/Chord sections."; return {}; }

    const double sr = 44100.0, bpm = getCurrentBpm();
    const double samplesPerQ = sr * 60.0 / bpm;
    const int total = (int) (quarters * samplesPerQ + sr * 2.5);
    const int block = 512;

    struct Ev { int pos; MidiEvent e; };
    std::vector<Ev> evs;
    for (auto& n : notes)
    {
        int on = (int) (n.startQ * samplesPerQ);
        int off = (int) ((n.startQ + n.lengthQ) * samplesPerQ);
        evs.push_back ({ on, MidiEvent::noteOn (s.outChannel, n.note, n.velocity, 0) });
        evs.push_back ({ std::max (on + 1, off), MidiEvent::noteOff (s.outChannel, n.note, 0) });
    }
    std::stable_sort (evs.begin(), evs.end(), [] (const Ev& a, const Ev& b)
    { return a.pos < b.pos || (a.pos == b.pos && ! a.e.isNoteOn() && b.e.isNoteOn()); });

    juce::AudioBuffer<float> out (2, total);
    out.clear();
    juce::String err;
    std::unique_ptr<juce::AudioPluginInstance> vst;
    if (instrument.isLoaded()) vst = instrument.createOfflineCopy (sr, block, err);

    HybridSynth offline;
    offline.prepare (sr, block);
    offline.params = getSynthParams();
    juce::AudioBuffer<float> blockBuf (vst != nullptr ? juce::jmax (2, vst->getTotalNumOutputChannels(), vst->getTotalNumInputChannels()) : 2, block);
    size_t ei = 0;
    std::vector<MidiEvent> blockEvents;
    juce::MidiBuffer mb;
    for (int pos = 0; pos < total; pos += block)
    {
        int n = std::min (block, total - pos);
        blockEvents.clear(); mb.clear();
        while (ei < evs.size() && evs[ei].pos < pos + n)
        {
            auto e = evs[ei].e; e.sampleOffset = std::max (0, evs[ei].pos - pos);
            blockEvents.push_back (e);
            uint8_t bytes[3] = { e.status, e.data1, e.data2 };
            mb.addEvent (bytes, 3, e.sampleOffset);
            ++ei;
        }
        if (vst != nullptr)
        {
            juce::AudioBuffer<float> view (blockBuf.getArrayOfWritePointers(), blockBuf.getNumChannels(), n);
            view.clear();
            vst->processBlock (view, mb);
            for (int ch = 0; ch < 2; ++ch) out.copyFrom (ch, pos, view, juce::jmin (ch, view.getNumChannels() - 1), 0, n);
        }
        else
        {
            offline.render (blockEvents, out.getWritePointer (0, pos), out.getWritePointer (1, pos), n);
        }
    }
    if (vst != nullptr) vst->releaseResources();

    auto mag = out.getMagnitude (0, total);
    if (mag > 0.98f) out.applyGain (0.98f / mag);
    auto written = AudioExport::write (target, out, sr, error);
    if (error.isEmpty() && err.isNotEmpty()) error = err;
    return written;
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ChordpeggioProcessor(); }
