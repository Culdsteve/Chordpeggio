#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "AudioExport.h"
#include "../Engine/Presets.h"
#include "FactoryPresets.h"
#include <map>

using namespace cp;

static juce::StringArray toSA (const std::vector<std::string>& v)
{
    juce::StringArray a;
    for (auto& s : v) a.add (s);
    return a;
}

/** v10: loads SoundFont banks off the message and audio threads. */
class ChordpeggioProcessor::SfLoader : public juce::Thread
{
public:
    explicit SfLoader (ChordpeggioProcessor& p) : juce::Thread ("Chordpeggio SoundFont loader"), proc (p) {}
    void request (const juce::String& path)
    {
        {
            const std::lock_guard<std::mutex> lock (m);
            next = path; pending = true;
        }
        if (! isThreadRunning()) startThread();
        notify();
    }
    void run() override
    {
        while (! threadShouldExit())
        {
            juce::String path; bool go = false;
            {
                const std::lock_guard<std::mutex> lock (m);
                go = pending; path = next; pending = false;
            }
            if (go) proc.loadSoundFontNow (path);
            else wait (-1);
        }
    }
private:
    ChordpeggioProcessor& proc;
    std::mutex m;
    juce::String next;
    bool pending = false;
};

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
    auto dbAttr = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return v <= -59.9f ? String ("-inf dB") : String (v, 1) + " dB"; })
                                                 .withValueFromStringFunction ([] (const String& t) { return t.getFloatValue(); });
    auto db = [&] (const String& id, const String& name, float lo, float hi, float def)
    { ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, NormalisableRange<float> (lo, hi, 0.1f), def, dbAttr)); };
    auto hz = [&] (const String& id, const String& name, float lo, float hi, float def, float offAt, bool offAbove = false)
    {
        NormalisableRange<float> r (lo, hi, 1.0f);
        r.setSkewForCentre (std::sqrt (lo * hi));
        ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, r, def,
                          AudioParameterFloatAttributes().withStringFromValueFunction ([offAt, offAbove] (float v, int)
                          {
                              if (offAbove ? v >= offAt : v <= offAt) return String ("Off");
                              return v >= 1000.0f ? String (v / 1000.0f, 1) + " kHz" : String (juce::roundToInt (v)) + " Hz";
                          })));
    };
    auto ms = [&] (const String& id, const String& name, float lo, float hi, float def)
    {
        NormalisableRange<float> r (lo, hi, 0.1f);
        r.setSkewForCentre (std::sqrt (lo * hi));
        ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, r, def,
                          AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, v < 10 ? 1 : 0) + " ms"; })));
    };
    auto panAttr = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
    {
        int pc = juce::roundToInt (std::abs (v) * 100.0f);
        return pc == 0 ? String ("C") : String (pc) + (v < 0 ? "L" : "R");
    });
    auto signedInt = AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return v > 0 ? "+" + String (v) : String (v); });

    StringArray keys; for (auto k : keyNames()) keys.add (k);
    choice ("key", "Key", keys, 0);
    choice ("scale", "Scale", toSA (scaleNames()), 0);
    boolean ("scaleLock", "Lock To Scale", false);
    integer ("tsNum", "Time Sig Numerator", 1, 16, 4);
    choice ("tsDen", "Time Sig Denominator", { "2", "4", "8", "16" }, 1);
    flt ("bpm", "BPM", 40.0f, 240.0f, 120.0f, false);
    boolean ("sync", "Sync To Host", true);
    choice ("thruSrc", "Thru Source", toSA (thruSourceNames()), 0);
    choice ("thru", "Thru", toSA (thruNames()), 0);
    choice ("followTgt", "Follower", toSA (followTargetNames()), 0);
    choice ("followSrc", "Follow", { "Off", "Melody", "Arp", "Chord", "Bass", "Counter", "Drums" }, 0);
    ps.push_back (std::make_unique<AudioParameterInt> (ParameterID { "gOctave", 1 }, "Octave", -3, 3, 0, signedInt));
    choice ("followMode", "Follow Mode", toSA (followModeNames()), 0);
    boolean ("latch", "Latch", false);
    boolean ("play", "Play", false);
    // v12: song patterns: every section moves to its next pattern together; song length
    boolean ("songSync", "Song Patterns Together", true);
    integer ("songParts", "Song Length (patterns, 0 = auto)", 0, kMaxPatterns, 0);
    // v13: bells, plucks and bright percussion play on the modal synth; the big dice's style
    boolean ("preferModal", "Modal Bells & Plucks", true);
    choice ("diceStyle", "Dice Style", diceStyleNames(), 0);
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
    choice ("melMode", "Melody Mode", { "Scale", "Chord Snap", "Chord Tones", "Pentatonic" }, 1);
    choice ("bassMode", "Bass Mode", { "Follow Chord", "Held Note", "Pedal Tonic" }, 0);
    choice ("bassDouble", "Bass Doubling", { "Single", "+ Octave Up", "+ Fifth", "+ Octave Down" }, 0);
    choice ("chordStyle", "Chord Style", toSA (chordStyleNames()), 0);
    choice ("cntMode", "Counter Mode", toSA (counterModeNames()), 3);

    auto chanAttr = AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return v == 0 ? String ("Main") : String (v); })
                                                 .withValueFromStringFunction ([] (const String& t) { return t.trim().equalsIgnoreCase ("main") ? 0 : t.getIntValue(); });
    for (int s = 0; s < NumSections; ++s)
    {
        EngineSettings d;
        auto& ss = d.section[(size_t) s];
        String n = sectionName (s);
        boolean (PID::sec (s, "enabled"), n + (s == RecordSection ? " Playback" : " Enabled"), s != RecordSection);
        integer (PID::sec (s, "bars"), n + " Bars", 1, kMaxBars, ss.bars);
        choice (PID::sec (s, "rate"), n + " Rate", toSA (rateNames()), (int) ss.rate);
        ps.push_back (std::make_unique<AudioParameterInt> (ParameterID { PID::sec (s, "octave"), 1 }, n + " Octave", -3, 3, 0, signedInt));
        flt (PID::sec (s, "velocity"), n + " Velocity", 0.0f, 1.5f, s == ChordSection ? 0.8f : 1.0f);
        flt (PID::sec (s, "gate"), n + " Gate", 0.05f, 2.0f, ss.gate);
        flt (PID::sec (s, "density"), n + " Density", 0.0f, 2.0f, 1.0f);
        choice (PID::sec (s, "noteLen"), n + " Note Length", toSA (noteLengthNames()), 0);
        flt (PID::sec (s, "rests"), n + " Rests", 0.0f, 1.0f, 0.0f);
        flt (PID::sec (s, "accents"), n + " Accents", 0.0f, 1.0f, 0.0f);
        ps.push_back (std::make_unique<AudioParameterInt> (ParameterID { PID::sec (s, "range"), 1 }, n + " Octave Range", -3, 3, 0, signedInt));
        ps.push_back (std::make_unique<AudioParameterInt> (ParameterID { PID::sec (s, "chan"), 1 }, n + " MIDI Channel", 0, 16,
                                                           s == DrumsSection ? 10 : 0, chanAttr));
        boolean (PID::sec (s, "varLoop"), n + " Variation After Loop", false);   // Var of pattern 1
        for (int k = 2; k <= kMaxPatterns; ++k)
            boolean (PID::sec (s, "var" + juce::String (k)), n + " Variation Pattern " + juce::String (k), false);
        integer (PID::sec (s, "patterns"), n + " Patterns", 1, kMaxPatterns, 1);
        // v12: plays in song pattern 1..6 (off = silent there, like a mute)
        for (int k = 1; k <= kMaxPatterns; ++k)
            boolean (PID::sec (s, "in" + juce::String (k)), n + " Plays In Pattern " + juce::String (k), true);
        choice (PID::sec (s, "behavior"), n + " Behavior", toSA (behaviorNames()), 0);
        // v11: Rhythm and Harmony buttons
        boolean (PID::sec (s, "rhy"), n + " Rhythm", false);
        choice (PID::sec (s, "rhyType"), n + " Rhythm Type", toSA (rhythmTypeNames()), 0);
        boolean (PID::sec (s, "harm"), n + " Harmony", false);
        choice (PID::sec (s, "harmType"), n + " Harmony Type", toSA (harmonyTypeNames()), 0);
        integer (PID::sec (s, "seed"), n + " Random Seed", 1, 9999, 1);
        boolean (PID::sec (s, "mute"), n + " Mute", false);
        boolean (PID::sec (s, "solo"), n + " Solo", false);
        static const float defVol[NumSections] = { -3.0f, -4.0f, 0.0f, -1.0f, -2.0f, -4.0f, -3.0f };   // arp, chord, rec, mel, bass, counter, drums
        static const float defPan[NumSections] = { 0.35f, -0.3f, 0.0f, -0.1f, 0.0f, 0.4f, 0.0f };   // v11: wider spread
        db (PID::sec (s, "vol"), n + " Volume", -60.0f, 6.0f, defVol[s]);
        // v10: sound source and the track's FX rack
        choice (PID::sec (s, "src"), n + " Sound Source", { "Built-in Synth", "SoundFont" }, 0);
        ps.push_back (std::make_unique<AudioParameterInt> (ParameterID { PID::sec (s, "sfprog"), 1 }, n + " SoundFont Instrument", -1, 127, -1,
                          AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return v < 0 ? String ("Auto") : String (v + 1); })));
        boolean (PID::sec (s, "fxOn"), n + " FX On", true);
        hz (PID::sec (s, "fxLowCut"), n + " Low Cut", 20.0f, 1000.0f, 20.0f, 20.5f);
        hz (PID::sec (s, "fxHighCut"), n + " High Cut", 1000.0f, 20000.0f, 20000.0f, 19500.0f, true);
        db (PID::sec (s, "fxLow"), n + " EQ Low", -15.0f, 15.0f, 0.0f);
        db (PID::sec (s, "fxMid"), n + " EQ Mid", -15.0f, 15.0f, 0.0f);
        hz (PID::sec (s, "fxMidHz"), n + " EQ Mid Freq", 200.0f, 8000.0f, 1000.0f, 0.0f);
        db (PID::sec (s, "fxHigh"), n + " EQ High", -15.0f, 15.0f, 0.0f);
        integer (PID::sec (s, "fxUniVoices"), n + " Unison Voices", 1, 4, 1);
        ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { PID::sec (s, "fxUniCents"), 1 }, n + " Unison Detune",
                          NormalisableRange<float> (0.0f, 50.0f, 0.1f), 12.0f,
                          AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " ct"; })));
        flt (PID::sec (s, "fxUniMix"), n + " Unison Mix", 0.0f, 1.0f, 0.6f);
        flt (PID::sec (s, "fxChoMix"), n + " Chorus Mix", 0.0f, 1.0f, 0.0f);
        ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { PID::sec (s, "fxChoRate"), 1 }, n + " Chorus Rate",
                          NormalisableRange<float> (0.05f, 5.0f, 0.01f, 0.5f), 0.6f,
                          AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 2) + " Hz"; })));
        flt (PID::sec (s, "fxChoDepth"), n + " Chorus Depth", 0.0f, 1.0f, 0.5f);
        flt (PID::sec (s, "fxDlyMix"), n + " Delay Mix", 0.0f, 1.0f, 0.0f);
        choice (PID::sec (s, "fxDlyTime"), n + " Delay Time", toSA (delayDivisionNames()), 3);
        flt (PID::sec (s, "fxDlyFb"), n + " Delay Feedback", 0.0f, 0.9f, 0.35f);
        flt (PID::sec (s, "fxRevMix"), n + " Reverb Mix", 0.0f, 1.0f, 0.0f);
        flt (PID::sec (s, "fxRevSize"), n + " Reverb Size", 0.0f, 1.0f, 0.6f);
        flt (PID::sec (s, "fxRevTone"), n + " Reverb Tone", 0.0f, 1.0f, 0.5f);
        ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { PID::sec (s, "pan"), 1 }, n + " Pan",
                          NormalisableRange<float> (-1.0f, 1.0f, 0.01f), defPan[s], panAttr));
    }

    // master bus
    boolean ("mOn", "Master FX", true);
    hz ("mRumble", "Rumble Filter", 20.0f, 200.0f, 35.0f, 20.5f);
    db ("mLow", "Low Shelf", -12.0f, 12.0f, 0.0f);
    db ("mMud", "Mud Cut", -12.0f, 6.0f, -2.0f);
    db ("mPres", "Presence", -12.0f, 12.0f, 0.0f);
    db ("mAir", "Air", -12.0f, 12.0f, 0.0f);
    hz ("mHiss", "Hiss Filter", 2000.0f, 20000.0f, 16000.0f, 19500.0f, true);
    db ("mThresh", "Comp Threshold", -48.0f, 0.0f, -18.0f);
    ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "mRatio", 1 }, "Comp Ratio", NormalisableRange<float> (1.0f, 20.0f, 0.1f, 0.4f), 2.5f,
                      AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 1) + ":1"; })));
    ms ("mAttack", "Comp Attack", 0.1f, 100.0f, 15.0f);
    ms ("mRelease", "Comp Release", 10.0f, 1000.0f, 180.0f);
    db ("mMakeup", "Comp Makeup", 0.0f, 18.0f, 2.0f);
    boolean ("mLimit", "Limiter", true);
    db ("mCeil", "Limiter Ceiling", -12.0f, 0.0f, -1.0f);
    db ("mOut", "Master Volume", -24.0f, 12.0f, 0.0f);
    flt ("mWidth", "Stereo Width", 0.0f, 2.0f, 1.0f);
    // v11: Enhancer (a one-knob "make it sound better" multiband stage)
    boolean ("mEnhOn", "Enhancer", true);
    choice ("mEnhPreset", "Enhancer Preset", toSA (enhancerPresetNames()), 0);
    flt ("mEnhAmt", "Enhancer Amount", 0.0f, 1.0f, 0.4f);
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
    {
        auto& mp = melodyPresets();
        const LinePreset* m = &mp[0];
        for (auto& x : mp) if (std::string (x.name) == "Hero's Call") m = &x;
        engine.patterns[MelodySection] = makeLinePattern (*m, s.timeSig, 4, kMelodyRowOffset, kMelodyRows);
        auto& bp = bassPresets();
        const LinePreset* b = &bp[0];
        for (auto& x : bp) if (std::string (x.name) == "Root & Fifth Halves") b = &x;
        engine.patterns[BassSection] = makeLinePattern (*b, s.timeSig, 4, kBassRowOffset, kBassRows);
        for (auto& x : counterPresets()) if (std::string (x.name) == "Rising Answer")
            engine.patterns[CounterSection] = makeLinePattern (x, s.timeSig, 4, kCounterRowOffset, kCounterRows);
        for (auto& x : drumPresets()) if (std::string (x.name) == "Overworld Groove") engine.patterns[DrumsSection] = makeArpPattern (x, s.timeSig, 1);
    }
    synths = std::make_unique<std::array<HybridSynth, NumSections>>();
    for (auto& si : sectionInstruments) { si = std::make_unique<InstrumentSlot> (instrument.formatManager); si->knownList = &instrument.knownPlugins; }
    for (auto& u : useSharedVst) u = true;
    const char* defaults[NumSections] = { "Concert Harp", "String Ensemble", "Concert Harp", "Elven Flute", "Cello & Bass Section",
                                          "French Horns", "Orchestral Battle Kit" };
    for (int i = 0; i < NumSections; ++i)
    {
        const char* mv = modalVersionOf (defaults[i]);   // v13: the harps start on the modal synth
        sectionSynthNames[(size_t) i] = mv != nullptr ? mv : defaults[i];
        for (auto& sp : synthPresets())
            if (sectionSynthNames[(size_t) i] == sp.name) pendingSynth[(size_t) i] = sp.params;
    }
    static const char* fxIds[] = { "fxOn", "fxLowCut", "fxHighCut", "fxLow", "fxMid", "fxMidHz", "fxHigh", "fxUniVoices", "fxUniCents", "fxUniMix", "fxChoMix", "fxChoRate", "fxChoDepth", "fxDlyMix", "fxDlyTime", "fxDlyFb", "fxRevMix", "fxRevSize", "fxRevTone" };
    for (int s = 0; s < NumSections; ++s)
    {
        for (int k = 0; k < 19; ++k) fxRaw[(size_t) s].v[k] = apvts.getRawParameterValue (PID::sec (s, fxIds[k]));
        srcRaw[(size_t) s] = apvts.getRawParameterValue (PID::sec (s, "src"));
        progRaw[(size_t) s] = apvts.getRawParameterValue (PID::sec (s, "sfprog"));
        autoProgram[(size_t) s] = -1;
    }
    updateAutoPrograms();
    sfLoader = std::make_unique<SfLoader> (*this);
    loadSoundFont ({});
    applyAutoSoundSources();   // v10: a new instance plays real instruments from the SoundFont
    loadLastSession();
}

void ChordpeggioProcessor::stopPlayback()
{
    if (auto* pp = apvts.getParameter ("play")) pp->setValueNotifyingHost (0.0f);
    keyboardState.allNotesOff (0);
    engine.requestPanic();
}

ChordpeggioProcessor::~ChordpeggioProcessor()
{
    sfLoader->stopThread (10000);
    saveLastSession();
}

// ---- v7: the app opens with the settings it had when it closed --------------------------------
bool ChordpeggioProcessor::remembersLastSession() const
{
    return wrapperType == wrapperType_Standalone || forceLastSession;
}

juce::File ChordpeggioProcessor::lastSessionFile() const
{
    return getUserFolder ("Session").getChildFile ("LastSession.xml");
}

void ChordpeggioProcessor::saveLastSession()
{
    if (! remembersLastSession() || ! lastSessionReady) return;
    auto xml = createStateXml();
    if (xml == nullptr) return;
    auto f = lastSessionFile();
    auto tmp = f.getSiblingFile ("LastSession.tmp");
    if (xml->writeTo (tmp)) tmp.moveFileTo (f);
    lastSessionDirty = false;
}

void ChordpeggioProcessor::saveLastSessionIfDirty()
{
    const double now = juce::Time::getMillisecondCounterHiRes();
    if (! lastSessionDirty || now - lastSessionSavedMs < 2000.0) return;
    lastSessionSavedMs = now;
    saveLastSession();
}

void ChordpeggioProcessor::loadLastSession()
{
    if (! remembersLastSession()) return;
    lastSessionReady = true;
    auto f = lastSessionFile();
    // a crash while loading it last time (a VST that won't open) skips it once
    auto guard = f.getSiblingFile ("LastSession.loading");
    if (guard.existsAsFile()) { guard.deleteFile(); return; }
    if (! f.existsAsFile()) return;
    auto xml = juce::XmlDocument::parse (f);
    if (xml == nullptr || ! xml->hasTagName ("ChordpeggioState")) return;
    guard.create();
    restoreStateXml (*xml);
    guard.deleteFile();
    lastSessionTime = xml->getDoubleAttribute ("savedAt", 0.0);
    if (auto* pp = apvts.getParameter ("play")) pp->setValueNotifyingHost (0.0f);   // opens stopped
    undoHistory.clear(); undoIndex = -1;
    pushUndoSnapshot();
}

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
    s.thru = (Thru) (int) p ("thru");
    s.thruSource = thruSourceSection ((int) p ("thruSrc"));
    s.globalOctave = (int) p ("gOctave");
    s.songSync = p ("songSync") > 0.5f;
    s.songParts = (int) p ("songParts");
    {
        static const int src[] = { -1, MelodySection, ArpSection, ChordSection, BassSection, CounterSection, DrumsSection };
        s.followSource = src[juce::jlimit (0, 6, (int) p ("followSrc"))];
        s.followTarget = followTargetSection ((int) p ("followTgt"));
        s.followMode = (FollowMode) (int) p ("followMode");
    }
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
    s.melodyMode = (MelodyMode) (int) p ("melMode");
    s.bassMode = (BassMode) (int) p ("bassMode");
    s.bassDouble = (BassDouble) (int) p ("bassDouble");
    s.chordStyle = (ChordStyle) (int) p ("chordStyle");
    s.counterMode = (CounterMode) (int) p ("cntMode");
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
        ss.noteLength = (NoteLength) (int) p (PID::sec (i, "noteLen"));
        ss.rests = p (PID::sec (i, "rests"));
        ss.accents = p (PID::sec (i, "accents"));
        ss.range = (int) p (PID::sec (i, "range"));
        ss.channel = (int) p (PID::sec (i, "chan"));
        ss.seed = (int) p (PID::sec (i, "seed"));
        ss.mute = p (PID::sec (i, "mute")) > 0.5f;
        ss.solo = p (PID::sec (i, "solo")) > 0.5f;
        ss.varLoop = p (PID::sec (i, "varLoop")) > 0.5f;
        ss.patterns = (int) p (PID::sec (i, "patterns"));
        for (int k = 0; k < kMaxPatterns - 1; ++k) ss.varMore[(size_t) k] = p (PID::sec (i, "var" + juce::String (k + 2))) > 0.5f;
        ss.playMask = 0;
        for (int k = 0; k < kMaxPatterns; ++k) if (p (PID::sec (i, "in" + juce::String (k + 1))) > 0.5f) ss.playMask |= 1u << k;
        unpackOrder (orderPacked[(size_t) i].load(), ss);
        ss.behavior = (Behavior) (int) p (PID::sec (i, "behavior"));
        ss.rhythm = p (PID::sec (i, "rhy")) > 0.5f;
        ss.rhythmType = (int) p (PID::sec (i, "rhyType"));
        ss.harmony = p (PID::sec (i, "harm")) > 0.5f;
        ss.harmonyType = (int) p (PID::sec (i, "harmType"));
    }
    s.recordPlayback = s.section[RecordSection].enabled;
    return s;
}

MixerSettings ChordpeggioProcessor::buildMixer() const
{
    MixerSettings m;
    for (int i = 0; i < NumSections; ++i)
    {
        m.volumeDb[(size_t) i] = p (PID::sec (i, "vol"));
        m.pan[(size_t) i] = p (PID::sec (i, "pan"));
    }
    m.masterOn = p ("mOn") > 0.5f;
    m.rumbleHz = p ("mRumble");
    m.lowDb = p ("mLow");
    m.mudDb = p ("mMud");
    m.presenceDb = p ("mPres");
    m.airDb = p ("mAir");
    m.hissHz = p ("mHiss");
    m.compThreshDb = p ("mThresh");
    m.compRatio = p ("mRatio");
    m.compAttackMs = p ("mAttack");
    m.compReleaseMs = p ("mRelease");
    m.compMakeupDb = p ("mMakeup");
    m.limiterOn = p ("mLimit") > 0.5f;
    m.limiterCeilingDb = p ("mCeil");
    m.outputDb = p ("mOut");
    m.width = p ("mWidth");
    m.enhOn = p ("mEnhOn") > 0.5f;
    m.enhPreset = (int) p ("mEnhPreset");
    m.enhAmount = p ("mEnhAmt");
    return m;
}

// ---- v10: SoundFont + FX ----------------------------------------------------------------------
juce::File ChordpeggioProcessor::findFactorySoundFont() const
{
    const juce::String name (kFactorySoundFont);
    auto env = juce::SystemStats::getEnvironmentVariable ("CHORDPEGGIO_SOUNDFONT", {});
    if (env.isNotEmpty() && juce::File::isAbsolutePath (env) && juce::File (env).existsAsFile()) return juce::File (env);
    // next to the plug-in / app: inside the VST3 bundle (Contents/Resources) or a folder or two up
    auto here = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
    auto dir = here.getParentDirectory();
    for (int up = 0; up < 5 && dir.exists(); ++up, dir = dir.getParentDirectory())
    {
        for (auto f : { dir.getChildFile (name), dir.getChildFile ("Resources").getChildFile (name),
                        dir.getChildFile ("SoundFonts").getChildFile (name),
                        // the Standalone app sitting next to the plug-in bundle (as in the download zip)
                        dir.getChildFile ("Chordpeggio.vst3").getChildFile ("Contents").getChildFile ("Resources").getChildFile (name) })
            if (f.existsAsFile()) return f;
        if (dir.isRoot()) break;
    }
    auto user = getUserFolder ("SoundFonts").getChildFile (name);
    if (user.existsAsFile()) return user;
   #if JUCE_WINDOWS
    auto common = juce::File::getSpecialLocation (juce::File::globalApplicationsDirectory)
                      .getChildFile ("Common Files").getChildFile ("VST3").getChildFile ("Chordpeggio.vst3")
                      .getChildFile ("Contents").getChildFile ("Resources").getChildFile (name);
    if (common.existsAsFile()) return common;
   #endif
    return {};
}

void ChordpeggioProcessor::loadSoundFont (const juce::String& path)
{
    sfLoading = true;
    {
        const std::lock_guard<std::mutex> lock (sfMutex);
        sfStatus = "Loading SoundFont...";
    }
    sfLoader->request (path);
}

void ChordpeggioProcessor::loadSoundFontNow (const juce::String& path)
{
    juce::File file = path.isNotEmpty() ? juce::File (path) : findFactorySoundFont();
    std::string err;
    std::shared_ptr<SoundFontBank> bank;
    if (file == juce::File() || ! file.existsAsFile())
        err = path.isNotEmpty() ? ("SoundFont not found: " + path).toStdString()
                                : std::string ("GeneralUser-GS.sf2 not found: put it next to the plug-in or in Documents/Chordpeggio/SoundFonts");
    else bank = SoundFontBank::load (file.getFullPathName().toStdString(), err);

    std::unique_ptr<SfRack> rack;
    if (bank != nullptr)
    {
        rack = std::make_unique<SfRack>();
        rack->bank = bank;
        const double sr = getSampleRate() > 0 ? getSampleRate() : 44100.0;
        for (auto& pl : rack->players)
        {
            pl = std::make_unique<SoundFontPlayer>();
            if (! pl->init (bank, sr)) pl.reset();
        }
    }
    std::unique_ptr<SfRack> oldRetired, oldPending;
    {
        const juce::SpinLock::ScopedLockType sl (synthLock);
        oldRetired = std::move (sfRetired);
        if (rack != nullptr || path.isNotEmpty())
        {
            oldPending = std::move (sfPending);
            sfPending = std::move (rack);
            if (sfPending == nullptr) { sfRetired = std::move (sfActive); }   // a bad file: back to the synth
        }
    }
    {
        const std::lock_guard<std::mutex> lock (sfMutex);
        if (bank != nullptr)
        {
            sfBank = bank;
            soundFontPath = path;
            sfStatus = juce::String (bank->name) + " (" + juce::String ((int) bank->presets.size()) + " instruments)";
        }
        else
        {
            if (path.isNotEmpty()) { sfBank.reset(); soundFontPath = path; }
            sfStatus = juce::String (err);
        }
    }
    sfLoading = false;
    ++soundFontLoads;
    stateChanged = true;
}

std::shared_ptr<const SoundFontBank> ChordpeggioProcessor::getSoundFontBank() const
{
    const std::lock_guard<std::mutex> lock (sfMutex);
    return sfBank;
}

juce::String ChordpeggioProcessor::soundFontStatus() const
{
    const std::lock_guard<std::mutex> lock (sfMutex);
    return sfStatus;
}

bool ChordpeggioProcessor::waitForSoundFont (int timeoutMs)
{
    const auto end = juce::Time::getMillisecondCounter() + (juce::uint32) timeoutMs;
    while (sfLoading.load() && juce::Time::getMillisecondCounter() < end) juce::Thread::sleep (10);
    return ! sfLoading.load();
}

void ChordpeggioProcessor::updateAutoPrograms()
{
    for (int s = 0; s < NumSections; ++s)
    {
        auto nm = sectionSynthNames[(size_t) s].trimCharactersAtEnd ("*").toStdString();
        autoProgram[(size_t) s] = s == DrumsSection ? gmKitForDrumKit (nm) : gmProgramForSound (nm);
    }
}

int ChordpeggioProcessor::soundFontProgram (int section) const
{
    section = juce::jlimit (0, NumSections - 1, section);
    const int chosen = juce::roundToInt (progRaw[(size_t) section]->load());
    return chosen >= 0 ? chosen : autoProgram[(size_t) section].load();
}

bool ChordpeggioProcessor::sectionWantsSoundFont (int section) const
{
    return srcRaw[(size_t) juce::jlimit (0, NumSections - 1, section)]->load() > 0.5f;
}

bool ChordpeggioProcessor::sectionUsesSoundFont (int section) const
{
    return sectionWantsSoundFont (section) && soundFontProgram (section) >= 0 && getSoundFontBank() != nullptr;
}

void ChordpeggioProcessor::setSectionSource (int section, bool sf, int program)
{
    section = juce::jlimit (0, NumSections - 1, section);
    if (auto* a = apvts.getParameter (PID::sec (section, "src"))) a->setValueNotifyingHost (sf ? 1.0f : 0.0f);
    if (auto* b = apvts.getParameter (PID::sec (section, "sfprog"))) b->setValueNotifyingHost (b->convertTo0to1 ((float) juce::jlimit (-1, 127, program)));
}

cp::FxSettings ChordpeggioProcessor::readFx (int section) const
{
    auto& r = fxRaw[(size_t) section].v;
    FxSettings f;
    f.on = r[0]->load() > 0.5f;
    f.lowCutHz = r[1]->load(); f.highCutHz = r[2]->load();
    f.lowDb = r[3]->load(); f.midDb = r[4]->load(); f.midHz = r[5]->load(); f.highDb = r[6]->load();
    f.unisonVoices = juce::roundToInt (r[7]->load()); f.unisonCents = r[8]->load(); f.unisonMix = r[9]->load();
    f.chorusMix = r[10]->load(); f.chorusRate = r[11]->load(); f.chorusDepth = r[12]->load();
    f.delayMix = r[13]->load(); f.delayDiv = juce::roundToInt (r[14]->load()); f.delayFeedback = r[15]->load();
    f.reverbMix = r[16]->load(); f.reverbSize = r[17]->load(); f.reverbTone = r[18]->load();
    return f;
}

cp::FxSettings ChordpeggioProcessor::getFx (int section) const { return readFx (juce::jlimit (0, NumSections - 1, section)); }

void ChordpeggioProcessor::setFx (int section, const cp::FxSettings& f)
{
    section = juce::jlimit (0, NumSections - 1, section);
    auto set = [&] (const char* id, float v)
    {
        if (auto* prm = apvts.getParameter (PID::sec (section, id))) prm->setValueNotifyingHost (prm->convertTo0to1 (v));
    };
    set ("fxOn", f.on ? 1.0f : 0.0f);
    set ("fxLowCut", f.lowCutHz); set ("fxHighCut", f.highCutHz);
    set ("fxLow", f.lowDb); set ("fxMid", f.midDb); set ("fxMidHz", f.midHz); set ("fxHigh", f.highDb);
    set ("fxUniVoices", (float) f.unisonVoices); set ("fxUniCents", f.unisonCents); set ("fxUniMix", f.unisonMix);
    set ("fxChoMix", f.chorusMix); set ("fxChoRate", f.chorusRate); set ("fxChoDepth", f.chorusDepth);
    set ("fxDlyMix", f.delayMix); set ("fxDlyTime", (float) f.delayDiv); set ("fxDlyFb", f.delayFeedback);
    set ("fxRevMix", f.reverbMix); set ("fxRevSize", f.reverbSize); set ("fxRevTone", f.reverbTone);
}

void ChordpeggioProcessor::applyAutoSoundSources()
{
    for (int s = 0; s < NumSections; ++s) applyAutoSoundSource (s);
}

void ChordpeggioProcessor::applyAutoSoundSource (int s)
{
    updateAutoPrograms();
    {
        const auto name = sectionSynthNames[(size_t) s].trimCharactersAtEnd ("*").toStdString();
        const int prog = autoProgram[(size_t) s].load();
        setSectionSource (s, prog >= 0, -1);
        const char* fx = autoFxPreset (prog, name, s);
        if (auto* f = findFxPreset (fx)) setFx (s, *f);
    }
}

cp::TrackSetup ChordpeggioProcessor::buildTrackSetup() const
{
    TrackSetup t;
    t.bank = getSoundFontBank();
    for (int s = 0; s < NumSections; ++s)
    {
        t.source[(size_t) s] = sectionWantsSoundFont (s) ? 1 : 0;
        t.sfProgram[(size_t) s] = soundFontProgram (s);
        t.fx[(size_t) s] = readFx (s);
    }
    return t;
}

bool ChordpeggioProcessor::sectionUsesVst (int section) const
{
    return sectionInstruments[(size_t) juce::jlimit (0, NumSections - 1, section)]->isLoaded() || sectionOnSharedVst (section);
}

bool ChordpeggioProcessor::sectionOnSharedVst (int section) const
{
    section = juce::jlimit (0, NumSections - 1, section);
    return ! sectionInstruments[(size_t) section]->isLoaded() && instrument.isLoaded() && useSharedVst[(size_t) section].load();
}

juce::String ChordpeggioProcessor::sharedVstFlags() const
{
    juce::String f;
    for (auto& u : useSharedVst) f << (u.load() ? "1" : "0");
    return f;
}

void ChordpeggioProcessor::setSharedVstFlags (const juce::String& flags)
{
    for (int i = 0; i < NumSections; ++i) useSharedVst[(size_t) i] = i >= flags.length() || flags[i] != '0';
    stateChanged = true;
}

juce::String ChordpeggioProcessor::sectionSoundLabel (int section) const
{
    section = juce::jlimit (0, NumSections - 1, section);
    auto& own = *sectionInstruments[(size_t) section];
    if (own.isLoaded()) return "VST: " + own.getName();
    if (sectionOnSharedVst (section)) return "Shared VST: " + instrument.getName();
    if (sectionWantsSoundFont (section))
    {
        auto bank = getSoundFontBank();
        const int prog = soundFontProgram (section);
        if (bank != nullptr && prog >= 0)
            return "SoundFont: " + juce::String (bank->presetName (section == DrumsSection ? 128 : 0, prog));
    }
    return sectionSynthNames[(size_t) section];
}

// ---------------------------------------------------------------------------
void ChordpeggioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    {
        const juce::SpinLock::ScopedLockType sl (engineLock);
        engine.prepare (sampleRate);
    }
    for (auto& sy : *synths) sy.prepare (sampleRate, juce::jmax (samplesPerBlock, 256));
    drumKit.prepare (sampleRate, juce::jmax (samplesPerBlock, 256));
    drumKit.setKit (pendingKit.load());
    synthDirty = true;
    synthScratch.reserve (2048);
    synthTmpL.assign ((size_t) juce::jmax (samplesPerBlock, 4096), 0.0f);
    synthTmpR.assign ((size_t) juce::jmax (samplesPerBlock, 4096), 0.0f);
    monoTmp.assign ((size_t) juce::jmax (samplesPerBlock, 4096), 0.0f);
    instrument.prepare (sampleRate, samplesPerBlock);
    for (auto& si : sectionInstruments) si->prepare (sampleRate, samplesPerBlock);
    master.prepare (sampleRate);
    for (auto& fx : trackFx) fx.prepare (sampleRate, juce::jmax (samplesPerBlock, 256));
    {
        const juce::SpinLock::ScopedLockType sl (synthLock);
        for (auto* rack : { sfActive.get(), sfPending.get() })
            if (rack != nullptr) for (auto& pl : rack->players) if (pl != nullptr) pl->setSampleRate (sampleRate);
    }
    vstBuf.setSize (2, juce::jmax (samplesPerBlock, 512));
    mixBuf.setSize (2, juce::jmax (samplesPerBlock, 512));
    vstMidi.ensureSize (4096);
    inEvents.reserve (1024);
    outEvents.reserve (2048);
    instrumentMidi.ensureSize (4096);
    keyboardState.reset();
}

void ChordpeggioProcessor::releaseResources()
{
    instrument.releaseResources();
    for (auto& si : sectionInstruments) si->releaseResources();
}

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

    if (p ("sound") < 0.5f)
    {
        // MIDI-out only. Let go of anything the built-in sounds were holding.
        for (int i = 0; i < NumSections; ++i)
            if (lastRoute[(size_t) i] == Route::Internal) (*synths)[(size_t) i].allNotesOff();
        drumKit.allNotesOff();
        if (sfActive != nullptr) for (auto& pl : sfActive->players) if (pl != nullptr) pl->allNotesOff();
        lastRoute.fill (Route::Shared);   // forces a clean start when sound comes back
        return;
    }

    {
        const juce::SpinLock::ScopedTryLockType sl (synthLock);
        if (sl.isLocked() && synthDirty)
        {
            for (int i = 0; i < NumSections; ++i) (*synths)[(size_t) i].params = pendingSynth[(size_t) i];
            synthDirty = false;
        }
        if (sl.isLocked() && sfPending != nullptr)
        {
            sfRetired = std::move (sfActive);
            sfActive = std::move (sfPending);
            lastSf.fill (false);
        }
    }
    if (pendingKit.load() != drumKit.getKit()) drumKit.setKit (pendingKit.load());
    for (int i = 0; i < NumSections; ++i) (*synths)[(size_t) i].behavior = (int) settings.section[(size_t) i].behavior;
    drumKit.behavior = (int) settings.section[DrumsSection].behavior;

    const auto mix = buildMixer();
    if (vstBuf.getNumSamples() < n) vstBuf.setSize (2, n, false, false, true);
    if (mixBuf.getNumSamples() < n) mixBuf.setSize (2, n, false, false, true);
    if ((int) synthTmpL.size() < n) { synthTmpL.resize ((size_t) n); synthTmpR.resize ((size_t) n); }
    mixBuf.clear (0, n);
    auto* ml = mixBuf.getWritePointer (0);
    auto* mr = mixBuf.getWritePointer (1);

    // which instrument plays each section: its own VST, else the shared VST, else the built-in sound
    std::array<Route, NumSections> route {};
    bool routeChanged = false, anyShared = false;
    for (int i = 0; i < NumSections; ++i)
    {
        route[(size_t) i] = sectionInstruments[(size_t) i]->isLoaded() ? Route::Own
                          : sectionOnSharedVst (i) ? Route::Shared : Route::Internal;
        if (route[(size_t) i] != lastRoute[(size_t) i])
        {
            routeChanged = true;
            if (lastRoute[(size_t) i] == Route::Internal) { (*synths)[(size_t) i].allNotesOff(); if (i == DrumsSection) drumKit.allNotesOff(); }
        }
        anyShared = anyShared || route[(size_t) i] == Route::Shared;
    }
    auto sourceOf = [] (const MidiEvent& e) { return e.source >= 0 ? (int) e.source : (int) ArpSection; };
    // a section gets its own notes and CCs (behaviour expression); pass-through CCs go to everyone
    auto belongs = [&] (const MidiEvent& e, int sec)
    {
        const bool note = e.isNoteOn() || e.isNoteOff();
        return note ? sourceOf (e) == sec : (e.source < 0 || e.source == sec);
    };
    auto addToMidi = [] (juce::MidiBuffer& mb, const MidiEvent& e, int velocity)
    {
        uint8_t bytes[3] = { e.status, e.data1, (uint8_t) velocity };
        int len = ((e.status & 0xF0) == 0xC0 || (e.status & 0xF0) == 0xD0) ? 2 : 3;
        mb.addEvent (bytes, len, e.sampleOffset);
    };
    auto addAllNotesOff = [] (juce::MidiBuffer& mb)
    {
        for (int ch = 1; ch <= 16; ++ch) { mb.addEvent (juce::MidiMessage::allNotesOff (ch), 0); mb.addEvent (juce::MidiMessage::allSoundOff (ch), 0); }
    };
    auto accumulate = [&] (const float* a, const float* b, int section, float gl, float gr)
    {
        float pk = 0;
        for (int i = 0; i < n; ++i)
        {
            float x = a[i] * gl, y = b[i] * gr;
            ml[i] += x; mr[i] += y;
            pk = juce::jmax (pk, std::abs (x), std::abs (y));
        }
        auto& m = meters.section[(size_t) section];
        m.store (juce::jmax (pk, m.load() * 0.85f));
    };

    for (int sec = 0; sec < NumSections; ++sec)
    {
        float gl, gr;
        sectionGains (mix, sec, gl, gr);
        const auto fxs = readFx (sec);
        if (route[(size_t) sec] == Route::Internal)
        {
            synthScratch.clear();
            for (auto& e : outEvents)
                if (belongs (e, sec)) synthScratch.push_back (e);
            // v10: the SoundFont plays the section when it's chosen and the bank has the instrument
            const int prog = soundFontProgram (sec);
            SoundFontPlayer* pl = (sectionWantsSoundFont (sec) && prog >= 0 && sfActive != nullptr)
                                      ? sfActive->players[(size_t) sec].get() : nullptr;
            if ((pl != nullptr) != lastSf[(size_t) sec])
            {
                if (lastSf[(size_t) sec]) { if (sfActive != nullptr && sfActive->players[(size_t) sec] != nullptr) sfActive->players[(size_t) sec]->allNotesOff(); }
                else { (*synths)[(size_t) sec].allNotesOff(); if (sec == DrumsSection) drumKit.allNotesOff(); }
                lastSf[(size_t) sec] = pl != nullptr;
            }
            if (pl != nullptr)
            {
                pl->setProgram (prog, sec == DrumsSection);
                pl->render (synthScratch, synthTmpL.data(), synthTmpR.data(), n);
            }
            else if (sec == DrumsSection) drumKit.render (synthScratch, synthTmpL.data(), synthTmpR.data(), n);
            else (*synths)[(size_t) sec].render (synthScratch, synthTmpL.data(), synthTmpR.data(), n);
            trackFx[(size_t) sec].process (fxs, synthTmpL.data(), synthTmpR.data(), n, lastBpm.load());
            accumulate (synthTmpL.data(), synthTmpR.data(), sec, gl, gr);
        }
        else if (route[(size_t) sec] == Route::Own)
        {
            vstMidi.clear();
            if (lastRoute[(size_t) sec] != Route::Own) addAllNotesOff (vstMidi);
            for (auto& e : outEvents)
                if (belongs (e, sec)) addToMidi (vstMidi, e, e.data2);
            juce::AudioBuffer<float> view (vstBuf.getArrayOfWritePointers(), 2, n);
            view.clear();
            if (sectionInstruments[(size_t) sec]->process (view, vstMidi))
            {
                trackFx[(size_t) sec].process (fxs, view.getWritePointer (0), view.getWritePointer (1), n, lastBpm.load());
                accumulate (view.getReadPointer (0), view.getReadPointer (1), sec, gl, gr);
            }
        }
    }

    if (anyShared)
    {
        // one shared instrument can't be split back into sections: a section's volume scales its
        // note velocities instead
        vstMidi.clear();
        if (routeChanged) addAllNotesOff (vstMidi);
        for (auto& e : outEvents)
        {
            const bool note = e.isNoteOn() || e.isNoteOff();
            const int sec = sourceOf (e);
            if ((note || e.source >= 0) && route[(size_t) sec] != Route::Shared) continue;
            int vel = e.data2;
            if (e.isNoteOn())
            {
                float g = dbToGain (mix.volumeDb[(size_t) sec]);
                if (g <= 0.0f) continue;
                vel = juce::jlimit (1, 127, juce::roundToInt (vel * juce::jmin (g, 1.6f)));
            }
            addToMidi (vstMidi, e, vel);
        }
        juce::AudioBuffer<float> view (vstBuf.getArrayOfWritePointers(), 2, n);
        view.clear();
        if (instrument.process (view, vstMidi))
        {
            float pk = view.getMagnitude (0, n);
            for (int i = 0; i < n; ++i) { ml[i] += view.getSample (0, i); mr[i] += view.getSample (1, i); }
            for (int sec = 0; sec < NumSections; ++sec)
                if (route[(size_t) sec] == Route::Shared)
                    meters.section[(size_t) sec].store (juce::jmax (pk, meters.section[(size_t) sec].load() * 0.85f));
        }
    }
    lastRoute = route;

    master.process (mix, ml, mr, n, &meters);
    buffer.copyFrom (0, 0, mixBuf, 0, 0, n);
    if (buffer.getNumChannels() > 1) buffer.copyFrom (1, 0, mixBuf, 1, 0, n);
    else buffer.addFrom (0, 0, mixBuf, 1, 0, n), buffer.applyGain (0, 0, n, 0.5f);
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

// --- v9: patterns 1..4, the order they play in, per-pattern Var -------------
uint64_t ChordpeggioProcessor::packOrder (const std::vector<int>& order)
{
    // bits 0..4 = length (0..16), then 3 bits per entry (pattern 0..5) from bit 8
    uint64_t v = (uint64_t) std::min<size_t> (order.size(), 16);
    for (size_t i = 0; i < order.size() && i < 16; ++i)
        v |= (uint64_t) (juce::jlimit (0, kMaxPatterns - 1, order[i]) & 7) << (8 + 3 * i);
    return v;
}

void ChordpeggioProcessor::unpackOrder (uint64_t v, SectionSettings& ss)
{
    ss.orderLen = (int) (v & 31);
    for (int i = 0; i < 16; ++i) ss.order[(size_t) i] = (int8_t) std::min<int> (kMaxPatterns - 1, (int) ((v >> (8 + 3 * i)) & 7));
}

juce::String ChordpeggioProcessor::getOrderText (int s) const
{
    SectionSettings ss;
    unpackOrder (orderPacked[(size_t) juce::jlimit (0, NumSections - 1, s)].load(), ss);
    juce::StringArray a;
    for (int i = 0; i < ss.orderLen; ++i) a.add (juce::String (ss.order[(size_t) i] + 1));
    return a.joinIntoString (" ");
}

std::vector<int> ChordpeggioProcessor::parseOrder (const juce::String& text)
{
    std::vector<int> order;
    for (auto c : text)
        if (c >= '1' && c < '1' + kMaxPatterns && order.size() < 16) order.push_back ((int) (c - '1'));
    return order;
}

void ChordpeggioProcessor::setOrderText (int s, const juce::String& text)
{
    if (s < 0 || s >= NumSections) return;
    auto order = parseOrder (text);
    // a plain 1 2 3 .. N order is the same as no order
    bool plain = true;
    for (size_t i = 0; i < order.size(); ++i) plain = plain && order[i] == (int) i;
    if (plain) order.clear();
    orderPacked[(size_t) s].store (packOrder (order));
    // the order can name a pattern above the Patterns setting: raise it so the squares show it
    int hi = 0;
    for (int o : order) hi = std::max (hi, o + 1);
    if (auto* pp = apvts.getParameter (PID::sec (s, "patterns")))
        if (hi > (int) p (PID::sec (s, "patterns")))
            pp->setValueNotifyingHost (pp->convertTo0to1 ((float) hi));
}

bool ChordpeggioProcessor::isPatternOwned (int s, int k)
{
    if (k <= 0) return true;
    const juce::SpinLock::ScopedLockType sl (engineLock);
    return engine.userOwned[(size_t) s][(size_t) juce::jlimit (0, kMaxPatterns - 2, k - 1)];
}

Pattern ChordpeggioProcessor::getPatternN (int s, int k)
{
    if (k <= 0) return getPattern (s);
    k = juce::jlimit (1, kMaxPatterns - 1, k);
    Pattern base;
    {
        const juce::SpinLock::ScopedLockType sl (engineLock);
        if (engine.userOwned[(size_t) s][(size_t) k - 1]) return engine.userPatterns[(size_t) s][(size_t) k - 1];
        base = engine.patterns[(size_t) s];
    }
    // made from pattern 1, the way the engine makes it
    auto st = buildSettings();
    st.section[(size_t) s].patterns = kMaxPatterns;
    auto v = std::make_unique<Engine::SectionVariants>();
    Engine::buildVariants (st, base, s, *v);
    return v->pattern[(size_t) k];
}

void ChordpeggioProcessor::setPatternN (int s, int k, const Pattern& pat)
{
    if (k <= 0) { setPattern (s, pat); return; }
    k = juce::jlimit (1, kMaxPatterns - 1, k);
    const juce::SpinLock::ScopedLockType sl (engineLock);
    engine.userPatterns[(size_t) s][(size_t) k - 1] = pat;
    engine.userPatterns[(size_t) s][(size_t) k - 1].sortByTime();
    engine.userOwned[(size_t) s][(size_t) k - 1] = true;
}

void ChordpeggioProcessor::resetPatternN (int s, int k)
{
    if (k <= 0) return;
    const juce::SpinLock::ScopedLockType sl (engineLock);
    engine.userOwned[(size_t) s][(size_t) juce::jlimit (1, kMaxPatterns - 1, k) - 1] = false;
    engine.userPatterns[(size_t) s][(size_t) juce::jlimit (1, kMaxPatterns - 1, k) - 1] = {};
}

void ChordpeggioProcessor::clearPatternExtras (int s)
{
    for (int i = 0; i < NumSections; ++i)
        if (s < 0 || s == i)
        {
            for (int k = 1; k < kMaxPatterns; ++k) resetPatternN (i, k);
            orderPacked[(size_t) i].store (0);
            viewPattern[(size_t) i] = 0;
        }
}

bool ChordpeggioProcessor::getPatternVar (int s, int k) const
{
    return p (k <= 0 ? PID::sec (s, "varLoop") : PID::sec (s, "var" + juce::String (juce::jlimit (1, kMaxPatterns - 1, k) + 1))) > 0.5f;
}

void ChordpeggioProcessor::setPatternVar (int s, int k, bool on)
{
    auto id = k <= 0 ? PID::sec (s, "varLoop") : PID::sec (s, "var" + juce::String (juce::jlimit (1, kMaxPatterns - 1, k) + 1));
    if (auto* prm = apvts.getParameter (id)) prm->setValueNotifyingHost (on ? 1.0f : 0.0f);
}

UserPatternSet ChordpeggioProcessor::userPatternSet()
{
    UserPatternSet u;
    const juce::SpinLock::ScopedLockType sl (engineLock);
    u.patterns = engine.userPatterns;
    u.owned = engine.userOwned;
    return u;
}

/** v12: the song has an arrangement: a set length, or a track switched off in one of its patterns. */
static bool songArranged (const EngineSettings& s)
{
    if (s.songParts > 0) return true;
    const unsigned all = (1u << kMaxPatterns) - 1;
    for (int i = 0; i < NumSections; ++i)
        if (i != RecordSection && s.section[(size_t) i].enabled && (s.section[(size_t) i].playMask & all) != all) return true;
    return false;
}

/** Bars in one whole cycle of a section: every loop of the order, and every Var variation. */
static int cycleBarsOf (const SectionSettings& ss)
{
    return ss.bars * ss.orderLength() * (ss.anyVar() ? 1 + kVariations : 1);
}

void ChordpeggioProcessor::writePatternExtras (juce::XmlElement& x, const juce::String& prefix)
{
    auto u = userPatternSet();
    for (int i = 0; i < NumSections; ++i)
    {
        auto ot = getOrderText (i);
        if (ot.isNotEmpty()) x.setAttribute (prefix + "order" + juce::String (i), ot);
        for (int k = 0; k < kMaxPatterns - 1; ++k)
            if (u.owned[(size_t) i][(size_t) k])
                x.setAttribute (prefix + "pat" + juce::String (i) + "_" + juce::String (k + 2),
                                juce::String (u.patterns[(size_t) i][(size_t) k].toString()));
    }
}

void ChordpeggioProcessor::readPatternExtras (const juce::XmlElement& x, const juce::String& prefix)
{
    for (int i = 0; i < NumSections; ++i)
    {
        orderPacked[(size_t) i].store (packOrder (parseOrder (x.getStringAttribute (prefix + "order" + juce::String (i)))));
        for (int k = 0; k < kMaxPatterns - 1; ++k)
        {
            auto id = prefix + "pat" + juce::String (i) + "_" + juce::String (k + 2);
            if (x.hasAttribute (id)) setPatternN (i, k + 1, Pattern::fromString (x.getStringAttribute (id).toStdString()));
            else resetPatternN (i, k + 1);
        }
    }
}

SynthParams ChordpeggioProcessor::getSynthParams (int section)
{
    const juce::SpinLock::ScopedLockType sl (synthLock);
    return pendingSynth[(size_t) juce::jlimit (0, NumSections - 1, section)];
}

void ChordpeggioProcessor::setSynthParams (const SynthParams& sp, const juce::String& name)
{
    const juce::SpinLock::ScopedLockType sl (synthLock);
    for (int i = 0; i < NumSections; ++i)
    {
        if (i == DrumsSection) continue;   // drums keep their kit
        pendingSynth[(size_t) i] = sp;
        if (name.isNotEmpty()) sectionSynthNames[(size_t) i] = name;
    }
    synthDirty = true;
    if (name.isNotEmpty()) synthPresetName = name;
    updateAutoPrograms();
}

void ChordpeggioProcessor::setSectionSynth (int section, const SynthParams& sp, const juce::String& name)
{
    const juce::SpinLock::ScopedLockType sl (synthLock);
    section = juce::jlimit (0, NumSections - 1, section);
    if (section == DrumsSection)
    {
        // the Drums section plays a drum kit; a plain sound name is kept only if it is a kit
        const int k = findDrumKit (name.trimCharactersAtEnd ("*").toStdString());
        if (k >= 0) { pendingKit = k; sectionSynthNames[DrumsSection] = drumKits()[(size_t) k].name; }
        updateAutoPrograms();
        return;
    }
    pendingSynth[(size_t) section] = sp;
    if (name.isNotEmpty()) { sectionSynthNames[(size_t) section] = name; synthPresetName = name.trimCharactersAtEnd ("*"); }
    synthDirty = true;
    updateAutoPrograms();
}

juce::String ChordpeggioProcessor::preferredSound (const juce::String& name) const
{
    auto* on = apvts.getRawParameterValue ("preferModal");
    if (on != nullptr && on->load() < 0.5f) return name;
    const char* mv = modalVersionOf (name.trimCharactersAtEnd ("*").toStdString());
    return mv != nullptr ? juce::String (mv) : name;
}

bool ChordpeggioProcessor::setSectionSynthByName (int section, const juce::String& nameIn)
{
    const auto name = section == DrumsSection ? nameIn : preferredSound (nameIn);
    if (section == DrumsSection)
    {
        if (findDrumKit (name.toStdString()) < 0) return false;
        setSectionSynth (DrumsSection, {}, name);
        return true;
    }
    for (auto& sp : synthPresets())
        if (name == sp.name)
        {
            if (section < 0) setSynthParams (sp.params, name);
            else setSectionSynth (section, sp.params, name);
            return true;
        }
    return false;
}

juce::String ChordpeggioProcessor::suggestedFileName (const juce::String& suffix) const
{
    auto s = buildSettings();
    juce::String scale = scaleNames()[(size_t) juce::jlimit (0, (int) scaleNames().size() - 1, s.scale)];
    juce::String name = styleName.trim().isEmpty() ? juce::String ("Fantasy") : styleName.trim();
    name << " - " << keyNames()[(size_t) juce::jlimit (0, 11, s.key)] << " " << scale
         << " - " << juce::roundToInt (getCurrentBpm()) << " BPM";
    if (suffix.isNotEmpty()) name << " - " << suffix;
    return juce::File::createLegalFileName (name);
}

// ---------------------------------------------------------------------------
std::unique_ptr<juce::XmlElement> ChordpeggioProcessor::createStateXml (bool includeInstrument)
{
    auto xml = std::make_unique<juce::XmlElement> ("ChordpeggioState");
    xml->setAttribute ("version", 12);
    {
        const std::lock_guard<std::mutex> lock (sfMutex);
        if (soundFontPath.isNotEmpty()) xml->setAttribute ("soundFont", soundFontPath);
    }
    xml->setAttribute ("savedAt", (double) juce::Time::currentTimeMillis());
    xml->setAttribute ("sharedVst", sharedVstFlags());
    xml->setAttribute ("theme", themeIndex);
    xml->setAttribute ("editorW", editorWidth);
    xml->setAttribute ("editorH", editorHeight);
    xml->setAttribute ("synth", juce::String (getSynthParams (ArpSection).toString()));
    xml->setAttribute ("synthPreset", synthPresetName);
    xml->setAttribute ("style", styleName);
    for (int i = 0; i < NumSections; ++i)
    {
        xml->setAttribute ("synth" + juce::String (i), juce::String (getSynthParams (i).toString()));
        xml->setAttribute ("synthPreset" + juce::String (i), sectionSynthNames[(size_t) i]);
    }
    if (auto st = apvts.copyState().createXml()) xml->addChildElement (st.release());
    for (int s = 0; s < NumSections; ++s)
    {
        auto* pe = xml->createNewChildElement ("Pattern");
        pe->setAttribute ("index", s);
        pe->setAttribute ("data", juce::String (getPattern (s).toString()));
    }
    writePatternExtras (*xml);
    if (includeInstrument)
    {
        xml->addChildElement (instrument.toXml().release());
        for (int i = 0; i < NumSections; ++i)
            if (sectionInstruments[(size_t) i]->isLoaded())
            {
                auto si = sectionInstruments[(size_t) i]->toXml();
                si->setTagName ("SectionInstrument");
                si->setAttribute ("index", i);
                xml->addChildElement (si.release());
            }
    }
    return xml;
}

void ChordpeggioProcessor::restoreStateXml (const juce::XmlElement& xml)
{
    if (! xml.hasTagName ("ChordpeggioState")) return;
    setSharedVstFlags (xml.getStringAttribute ("sharedVst"));   // older sessions: every section on the shared VST
    themeIndex = xml.getIntAttribute ("theme", themeIndex);
    editorWidth = xml.getIntAttribute ("editorW", editorWidth);
    editorHeight = xml.getIntAttribute ("editorH", editorHeight);
    if (xml.hasAttribute ("synth"))
        setSynthParams (SynthParams::fromString (xml.getStringAttribute ("synth").toStdString()),
                        xml.getStringAttribute ("synthPreset", synthPresetName));
    const auto sharedName = xml.getStringAttribute ("synthPreset", synthPresetName);
    for (int i = 0; i < NumSections; ++i)
        if (xml.hasAttribute ("synth" + juce::String (i)))
            setSectionSynth (i, SynthParams::fromString (xml.getStringAttribute ("synth" + juce::String (i)).toStdString()),
                             xml.getStringAttribute ("synthPreset" + juce::String (i), sectionSynthNames[(size_t) i]));
    synthPresetName = sharedName;   // the shared sound menu shows the shared sound, not the last section's
    styleName = xml.getStringAttribute ("style", styleName);
    {
        // v10: a session made with another SoundFont loads it again (none named = the factory bank)
        const auto wanted = xml.getStringAttribute ("soundFont");
        if (wanted != getSoundFontPath()) loadSoundFont (wanted);
    }
    bool clearCounter = false;
    if (auto* st = xml.getChildByName (apvts.state.getType()))
    {
        apvts.replaceState (juce::ValueTree::fromXml (*st));
        // v5 and older: the Follow switch is now Thru (Follow on = chords through the arp)
        bool hasThru = false; int oldFollow = -1;
        for (auto* pe : st->getChildIterator())
        {
            auto id = pe->getStringAttribute ("id");
            if (id == "thru") hasThru = true;
            if (id == "follow") oldFollow = pe->getDoubleAttribute ("value") > 0.5 ? 1 : 0;
        }
        if (! hasThru && oldFollow >= 0)
            if (auto* t = apvts.getParameter ("thru")) t->setValueNotifyingHost (t->convertTo0to1 (oldFollow ? (float) Thru::Arp : 0.0f));
        if (! hasThru)
            if (auto* e = apvts.getParameter (PID::sec (DrumsSection, "enabled"))) e->setValueNotifyingHost (0.0f);   // v5 had no Drums
        bool hasV9 = false; std::array<int, NumSections> oldVar {};
        for (auto* pe : st->getChildIterator())
        {
            auto id = pe->getStringAttribute ("id");
            if (id == PID::sec (ArpSection, "var2")) hasV9 = true;
            for (int i = 0; i < NumSections; ++i)
                if (id == PID::sec (i, "varLoop")) oldVar[(size_t) i] = pe->getDoubleAttribute ("value") > 0.5 ? 1 : 0;
        }
        if (! hasV9)
            for (int i = 0; i < NumSections; ++i)
                for (int k = 2; k <= 4; ++k)
                    if (auto* prm = apvts.getParameter (PID::sec (i, "var" + juce::String (k))))
                        prm->setValueNotifyingHost (oldVar[(size_t) i] ? 1.0f : 0.0f);
        bool hasV7 = false; int oldThru = -1;
        for (auto* pe : st->getChildIterator())
        {
            auto id = pe->getStringAttribute ("id");
            if (id == "thruSrc") hasV7 = true;
            if (id == "thru") oldThru = juce::roundToInt (pe->getDoubleAttribute ("value"));
        }
        if (! hasV7)
        {
            // v6: Thru "All" moved one place (Chord is a target now); Pads became Counter
            if (oldThru == 5)
                if (auto* t = apvts.getParameter ("thru")) t->setValueNotifyingHost (t->convertTo0to1 ((float) Thru::All));
            if (auto* e = apvts.getParameter (PID::sec (CounterSection, "enabled"))) e->setValueNotifyingHost (0.0f);
            clearCounter = true;
        }
    }
    for (auto* pe : xml.getChildWithTagNameIterator ("Pattern"))
    {
        int s = pe->getIntAttribute ("index", -1);
        if (s >= 0 && s < NumSections && ! (s == CounterSection && clearCounter))   // a v6 Pads pattern means nothing to Counter
            setPattern (s, Pattern::fromString (pe->getStringAttribute ("data").toStdString()));
    }
    if (clearCounter) setPattern (CounterSection, {});
    readPatternExtras (xml);
    if (clearCounter && xml.hasAttribute ("synth" + juce::String (CounterSection)))
        setSectionSynthByName (CounterSection, "French Horns");
    if (auto* inst = xml.getChildByName ("Instrument"))
    {
        auto copy = std::make_shared<juce::XmlElement> (*inst);
        std::array<std::shared_ptr<juce::XmlElement>, NumSections> own;
        for (auto* si : xml.getChildWithTagNameIterator ("SectionInstrument"))
        {
            int i = si->getIntAttribute ("index", -1);
            if (i >= 0 && i < NumSections) own[(size_t) i] = std::make_shared<juce::XmlElement> (*si);
        }
        auto apply = [this, copy, own]
        {
            instrument.fromXml (*copy);
            for (int i = 0; i < NumSections; ++i)
            {
                if (own[(size_t) i] != nullptr) sectionInstruments[(size_t) i]->fromXml (*own[(size_t) i]);
                else sectionInstruments[(size_t) i]->unload();
            }
            stateChanged = true;
        };
        if (juce::MessageManager::getInstance()->isThisTheMessageThread()) apply();
        else juce::MessageManager::callAsync (apply);
    }
    // v10: sessions from before the SoundFont player: real instruments move to the SoundFont, with FX
    if (xml.getIntAttribute ("version", 0) < 10) applyAutoSoundSources();
    // v11: older sessions keep their sound: the master Sound Enhancer starts off for them
    if (xml.getIntAttribute ("version", 0) < 11)
        if (auto* prm = apvts.getParameter ("mEnhOn")) prm->setValueNotifyingHost (0.0f);
    // v12: older sessions keep each section moving through its patterns on its own
    if (xml.getIntAttribute ("version", 0) < 12)
        if (auto* prm = apvts.getParameter ("songSync")) prm->setValueNotifyingHost (0.0f);
    stateChanged = true;
}

void ChordpeggioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = createStateXml()) copyXmlToBinary (*xml, destData);
}

void ChordpeggioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        // the stand-alone app reloads its own copy at start: keep the newer last session instead
        if (remembersLastSession() && lastSessionTime > 0 && xml->getDoubleAttribute ("savedAt", 0.0) < lastSessionTime) return;
        restoreStateXml (*xml);
    }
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
    const float playing = p ("play");
    restoreStateXml (*xml);
    editorWidth = w; editorHeight = h;   // presets don't resize the window
    if (auto* pp = apvts.getParameter ("play"))      // loading a preset doesn't stop the PLAY preview
        pp->setValueNotifyingHost (pp->convertTo0to1 (playing));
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
    // A template is the whole sound setup: the shared VST, every section's own VST (each with its
    // current state, so the preset it was using comes back) and the built-in sounds.
    juce::XmlElement xml ("ChordpeggioTemplate");
    xml.setAttribute ("kind", "full");
    xml.setAttribute ("synth", juce::String (getSynthParams (ArpSection).toString()));
    xml.setAttribute ("synthPreset", synthPresetName);
    xml.setAttribute ("sharedVst", sharedVstFlags());
    for (int i = 0; i < NumSections; ++i)
    {
        xml.setAttribute ("synth" + juce::String (i), juce::String (getSynthParams (i).toString()));
        xml.setAttribute ("synthPreset" + juce::String (i), sectionSynthNames[(size_t) i]);
    }
    if (instrument.isLoaded()) xml.addChildElement (instrument.toXml().release());
    for (int i = 0; i < NumSections; ++i)
        if (sectionInstruments[(size_t) i]->isLoaded())
        {
            auto si = sectionInstruments[(size_t) i]->toXml();
            si->setTagName ("SectionInstrument");
            si->setAttribute ("index", i);
            xml.addChildElement (si.release());
        }
    return xml.writeTo (getUserFolder ("Templates").getChildFile (juce::File::createLegalFileName (name) + ".cpgtemplate"));
}

bool ChordpeggioProcessor::loadTemplate (const juce::String& name, juce::String& error)
{
    auto xml = juce::XmlDocument::parse (getUserFolder ("Templates").getChildFile (name + ".cpgtemplate"));
    if (xml == nullptr) { error = "Template not found"; return false; }
    const auto kind = xml->getStringAttribute ("kind");

    // built-in sounds (all template kinds but the old VST-only one store them)
    if (xml->hasAttribute ("synth"))
        setSynthParams (SynthParams::fromString (xml->getStringAttribute ("synth").toStdString()),
                        xml->getStringAttribute ("synthPreset", name));
    for (int i = 0; i < NumSections; ++i)
        if (xml->hasAttribute ("synth" + juce::String (i)))
        {
            auto nm = xml->getStringAttribute ("synthPreset" + juce::String (i), name);
            if (i == DrumsSection) { if (findDrumKit (nm.toStdString()) >= 0) setSectionSynthByName (i, nm); continue; }
            setSectionSynth (i, SynthParams::fromString (xml->getStringAttribute ("synth" + juce::String (i)).toStdString()), nm);
        }

    setSharedVstFlags (xml->getStringAttribute ("sharedVst"));
    juce::StringArray failed;
    if (auto* inst = xml->getChildByName ("Instrument"))
    {
        instrument.fromXml (*inst);
        if (! instrument.isLoaded()) failed.add (inst->getStringAttribute ("name", "shared VST"));
    }
    else if (kind != "vst")
        instrument.unload();

    if (kind == "full")
    {
        std::array<const juce::XmlElement*, NumSections> own {};
        for (auto* si : xml->getChildWithTagNameIterator ("SectionInstrument"))
        {
            int i = si->getIntAttribute ("index", -1);
            if (i >= 0 && i < NumSections) own[(size_t) i] = si;
        }
        for (int i = 0; i < NumSections; ++i)
        {
            if (own[(size_t) i] != nullptr)
            {
                sectionInstruments[(size_t) i]->fromXml (*own[(size_t) i]);
                if (! sectionInstruments[(size_t) i]->isLoaded())
                    failed.add (sectionName (i) + ": " + own[(size_t) i]->getStringAttribute ("name", "VST"));
            }
            else sectionInstruments[(size_t) i]->unload();
        }
    }
    stateChanged = true;
    if (! failed.isEmpty())
    {
        error = "Could not load " + failed.joinIntoString (", ") + ". Has it been scanned?";
        return false;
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
        {
            TimedNote t { n.start * sq, n.length * sq * s.section[RecordSection].gate,
                          juce::jlimit (0, 127, n.row + 12 * s.section[RecordSection].octave),
                          juce::jlimit (1, 127, (int) std::lround (n.velocity * s.section[RecordSection].velocity * 127.0f)) };
            t.source = n.source >= 0 ? n.source : RecordSection;   // recorded notes keep their section
            if (t.source != RecordSection) { auto c = s.section[(size_t) t.source].channel; t.channel = c >= 1 ? c : s.outChannel; }
            else { auto c = s.section[RecordSection].channel; t.channel = c >= 1 ? c : s.outChannel; }
            notes.push_back (t);
        }
        return notes;
    }

    // Run every section the way it plays (the chords give Melody, Bass and a Follow arp their
    // harmony) and keep only this section's notes.
    // long enough for this section's whole cycle of patterns and Var loop variations
    auto& own = s.section[(size_t) section];
    double bars = cycleBarsOf (own);
    if (s.section[ChordSection].enabled && section != ChordSection)
        bars = std::max (bars, (double) s.section[ChordSection].bars);
    if (s.songSync && songArranged (s))   // v12: the whole song, so the section comes in and drops out on time
        bars = std::max (bars, s.songPartQuarters() * s.songLength() / s.timeSig.quartersPerBar());
    bars = std::min (bars, 64.0);
    s.section[(size_t) section].enabled = true;
    s.section[RecordSection].enabled = false;
    s.recordPlayback = false;
    s.bpm = getCurrentBpm();
    auto user = userPatternSet();
    auto all = renderNotes (s, pats, Engine::defaultTriad (s), bars * qpb, false, &user);
    std::vector<TimedNote> notes;
    for (auto& n : all) if (n.source == section) notes.push_back (n);
    return notes;
}

juce::File ChordpeggioProcessor::writeSectionMidi (int section, const juce::File& target)
{
    auto notes = renderSectionNotes (section);
    auto s = buildSettings();
    int ch = s.section[(size_t) juce::jlimit (0, NumSections - 1, section)].channel;
    auto bytes = writeMidiFile (notes, getCurrentBpm(), s.timeSig, ch >= 1 ? ch : s.outChannel);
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
    const int bars = juce::jlimit (1, kMaxBars, (int) std::ceil (endQ / qpb - 1e-6));
    const double sq = rateToQuarters (s.section[(size_t) section].rate);
    const double total = bars * stepsPerBar (s.timeSig, s.section[(size_t) section].rate);

    Pattern pat;
    if (section == RecordSection)
    {
        pat = notesToRecordPattern (notes, sq);
    }
    else if (section == MelodySection || section == BassSection)
    {
        // pitches -> scale degrees from the key's tonic (Melody) or from the tonic as the root (Bass)
        const bool mel = section == MelodySection;
        int tonic = (mel ? 60 : 36) + s.key - (s.key > 6 ? 12 : 0);
        const int offset = mel ? kMelodyRowOffset : kBassRowOffset;
        const int rows = mel ? kMelodyRows : kBassRows;
        for (auto& n : notes)
        {
            int snapped = snapToScale (n.note, s.key, s.scale);
            int best = 0, bestDist = 999;
            for (int d = -offset; d < rows - offset; ++d)
            {
                int dist = std::abs (degreeToNote (tonic, s.scale, d) - snapped);
                if (dist < bestDist) { bestDist = dist; best = d; }
            }
            SeqNote sn;
            sn.start = std::round (n.startQ / sq);
            sn.length = std::max (1.0, std::round (n.lengthQ / sq));
            sn.row = juce::jlimit (0, rows - 1, best + offset);
            sn.velocity = n.velocity / 127.0f;
            pat.addOrReplace (sn);
        }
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
static bool recordHasSong (const EngineSettings& s, const Pattern& rec)
{
    return ! rec.empty() && s.section[RecordSection].enabled;
}

double ChordpeggioProcessor::songQuarters() const
{
    auto s = buildSettings();
    const double qpb = s.timeSig.quartersPerBar();
    if (recordHasSong (s, const_cast<ChordpeggioProcessor*> (this)->getPattern (RecordSection)))
        return s.section[RecordSection].bars * qpb;
    // v12: an arrangement (a song length, or tracks switched off in some song patterns): one pass, intro to ending
    if (s.songSync && songArranged (s))
        return juce::jmin (s.songPartQuarters() * s.songLength(), 64.0 * qpb);
    // long enough for every section's whole cycle of patterns and Var Loop variations
    // (with song patterns every section moves on once per song pattern, the longest loop)
    const int partBars = juce::jmax (1, (int) std::lround (s.songPartQuarters() / qpb));
    int bars = 1;
    for (int i : { (int) ArpSection, (int) ChordSection, (int) MelodySection, (int) BassSection, (int) CounterSection, (int) DrumsSection })
    {
        auto& ss = s.section[(size_t) i];
        if (! ss.enabled) continue;
        auto t = ss; if (s.songSync && ss.patternCount() > 1) t.bars = partBars;
        bars = std::max (bars, cycleBarsOf (t));
    }
    return juce::jmin (bars, 64) * qpb;
}

std::array<std::vector<TimedNote>, NumSections> ChordpeggioProcessor::renderAllSections()
{
    std::array<std::vector<TimedNote>, NumSections> res;
    auto s = buildSettings();
    s.bpm = getCurrentBpm();
    std::array<Pattern, NumSections> pats;
    for (int i = 0; i < NumSections; ++i) pats[(size_t) i] = getPattern (i);
    const double quarters = songQuarters();

    if (recordHasSong (s, pats[RecordSection]))
    {
        // the recording is the song: each recorded note goes back to the section that played it
        for (auto& n : renderSectionNotes (RecordSection))
            res[(size_t) juce::jlimit (0, NumSections - 1, n.source)].push_back (n);
        return res;
    }
    s.section[RecordSection].enabled = false;
    s.recordPlayback = false;
    auto user = const_cast<ChordpeggioProcessor*> (this)->userPatternSet();
    for (auto& n : renderNotes (s, pats, Engine::defaultTriad (s), quarters, false, &user))
        if (n.source >= 0 && n.source < NumSections) res[(size_t) n.source].push_back (n);
    return res;
}

juce::File ChordpeggioProcessor::writeSongMidi (const juce::File& target)
{
    auto all = renderAllSections();
    auto s = buildSettings();
    std::vector<MidiTrack> tracks;
    for (int sec : { (int) MelodySection, (int) ArpSection, (int) ChordSection, (int) BassSection, (int) CounterSection,
                     (int) DrumsSection, (int) RecordSection })
    {
        if (all[(size_t) sec].empty()) continue;
        juce::String name = sectionName (sec);
        if (sectionUsesVst (sec)) name << " (" << sectionSoundLabel (sec).fromFirstOccurrenceOf (": ", false, false) << ")";
        else name << " (" << sectionSynthNames[(size_t) sec] << ")";
        tracks.push_back ({ name.toStdString(), all[(size_t) sec] });
    }
    if (tracks.empty()) return {};
    auto bytes = writeMidiTracks (tracks, getCurrentBpm(), s.timeSig, suggestedFileName().toStdString());
    target.deleteFile();
    if (target.replaceWithData (bytes.data(), bytes.size())) return target;
    return {};
}

std::vector<std::unique_ptr<ChordpeggioProcessor::AudioJob>>
ChordpeggioProcessor::prepareStemJobs (const juce::File& folder, int& midiWritten, juce::String& error)
{
    std::vector<std::unique_ptr<AudioJob>> jobs;
    folder.createDirectory();
    auto all = renderAllSections();
    auto s = buildSettings();
    const auto base = suggestedFileName();
    midiWritten = 0;
    for (int sec = 0; sec < NumSections; ++sec)
    {
        if (all[(size_t) sec].empty()) continue;
        auto bytes = writeMidiFile (all[(size_t) sec], getCurrentBpm(), s.timeSig, 1, true);
        auto mid = folder.getChildFile (base + " - " + sectionName (sec) + ".mid");
        mid.deleteFile();
        if (mid.replaceWithData (bytes.data(), bytes.size())) ++midiWritten;
        jobs.push_back (prepareAudioJob (folder.getChildFile (base + " - " + sectionName (sec) + ".wav"), sec));
    }
    if (midiWritten == 0) error = "Nothing to export: no section plays any notes.";
    return jobs;
}

int ChordpeggioProcessor::exportStems (const juce::File& folder, bool withAudio, juce::String& error)
{
    int written = 0;
    auto jobs = prepareStemJobs (folder, written, error);
    if (withAudio)
        for (auto& j : jobs)
        {
            juce::String err;
            if (j->run (err).existsAsFile()) ++written;
            else if (error.isEmpty()) error = err;
        }
    return written;
}

juce::File ChordpeggioProcessor::exportAudio (const juce::File& target, juce::String& error, int onlySection)
{
    return prepareAudioJob (target, onlySection)->run (error);
}

std::unique_ptr<ChordpeggioProcessor::AudioJob> ChordpeggioProcessor::prepareAudioJob (const juce::File& target, int onlySection)
{
    auto job = std::make_unique<AudioJob>();
    job->target = target;
    job->onlySection = onlySection;
    job->notes = renderAllSections();
    job->quarters = songQuarters();
    job->bpm = getCurrentBpm();
    bool any = false;
    for (int i = 0; i < NumSections; ++i)
        if ((onlySection < 0 || onlySection == i) && ! job->notes[(size_t) i].empty()) any = true;
    job->empty = ! any;
    if (! any) return job;

    auto st = buildSettings();
    job->mix = buildMixer();
    if (onlySection >= 0) job->mix.volumeDb[(size_t) onlySection] = juce::jmax (job->mix.volumeDb[(size_t) onlySection], -40.0f);
    for (int i = 0; i < NumSections; ++i)
    {
        job->synth[(size_t) i] = getSynthParams (i);
        job->behavior[(size_t) i] = (int) st.section[(size_t) i].behavior;
    }
    job->drumKit = juce::jmax (0, findDrumKit (getDrumKitName().toStdString()));
    job->tracks = buildTrackSetup();

    // the same instruments as live: a section's own VST, else the shared VST, else its built-in sound.
    // Offline copies are made here (message thread) so the render thread never touches the live plug-ins.
    const double sr = 44100.0;
    const int block = 512;
    bool needShared = false;
    for (int i = 0; i < NumSections; ++i)
    {
        if (onlySection >= 0 && i != onlySection) continue;
        if (sectionInstruments[(size_t) i]->isLoaded()) job->own[(size_t) i] = sectionInstruments[(size_t) i]->createOfflineCopy (sr, block, job->prepError);
        else if (sectionOnSharedVst (i)) { needShared = true; job->onShared[(size_t) i] = true; }
    }
    if (needShared) job->shared = instrument.createOfflineCopy (sr, block, job->prepError);
    return job;
}

juce::File ChordpeggioProcessor::AudioJob::run (juce::String& error)
{
    if (empty) { error = "Nothing to export: record something or enable a section."; return {}; }
    const double sr = 44100.0;
    const double samplesPerQ = sr * 60.0 / bpm;
    const int total = (int) (quarters * samplesPerQ + sr * 3.5);   // v10: room for the reverb / delay tails
    const int block = 512;

    struct Ev { int pos; MidiEvent e; };
    std::array<std::vector<Ev>, NumSections> evs;
    for (int sec = 0; sec < NumSections; ++sec)
    {
        if (onlySection >= 0 && sec != onlySection) continue;
        for (auto& nt : notes[(size_t) sec])
        {
            int on = (int) (nt.startQ * samplesPerQ);
            int off = (int) ((nt.startQ + nt.lengthQ) * samplesPerQ);
            auto eOn = MidiEvent::noteOn (nt.channel, nt.note, nt.velocity, 0);
            auto eOff = MidiEvent::noteOff (nt.channel, nt.note, 0);
            eOn.source = eOff.source = (int8_t) sec;
            evs[(size_t) sec].push_back ({ on, eOn });
            evs[(size_t) sec].push_back ({ std::max (on + 1, off), eOff });
        }
        std::stable_sort (evs[(size_t) sec].begin(), evs[(size_t) sec].end(), [] (const Ev& a, const Ev& b)
        { return a.pos < b.pos || (a.pos == b.pos && ! a.e.isNoteOn() && b.e.isNoteOn()); });
    }

    auto offline = std::make_unique<std::array<HybridSynth, NumSections>>();
    for (int i = 0; i < NumSections; ++i)
    {
        (*offline)[(size_t) i].prepare (sr, block);
        (*offline)[(size_t) i].params = synth[(size_t) i];
        (*offline)[(size_t) i].behavior = behavior[(size_t) i];
    }
    auto kit = std::make_unique<DrumKitSynth>();
    kit->prepare (sr, block);
    kit->setKit (drumKit);
    kit->behavior = behavior[DrumsSection];
    MasterBus bus;
    bus.prepare (sr);
    TrackRack rack;   // v10: SoundFont players and the FX of every track
    rack.prepare (tracks, sr, block);
    rack.bpm = bpm;

    juce::AudioBuffer<float> out (2, total), tmp (16, block);
    out.clear();
    std::array<size_t, NumSections> ei {};
    std::vector<MidiEvent> blockEvents;
    std::vector<float> tl ((size_t) block), tr ((size_t) block);
    juce::MidiBuffer mb, sharedMb;
    auto toMidi = [] (juce::MidiBuffer& m, const MidiEvent& e, int vel)
    {
        uint8_t bytes[3] = { e.status, e.data1, (uint8_t) vel };
        m.addEvent (bytes, 3, e.sampleOffset);
    };
    for (int pos = 0; pos < total; pos += block)
    {
        const int n = std::min (block, total - pos);
        float* L = out.getWritePointer (0, pos);
        float* R = out.getWritePointer (1, pos);
        sharedMb.clear();
        for (int sec = 0; sec < NumSections; ++sec)
        {
            if (onlySection >= 0 && sec != onlySection) continue;
            blockEvents.clear();
            auto& list = evs[(size_t) sec];
            while (ei[(size_t) sec] < list.size() && list[ei[(size_t) sec]].pos < pos + n)
            {
                auto e = list[ei[(size_t) sec]].e;
                e.sampleOffset = std::max (0, list[ei[(size_t) sec]].pos - pos);
                blockEvents.push_back (e);
                ++ei[(size_t) sec];
            }
            float gl, gr;
            sectionGains (mix, sec, gl, gr);
            if (own[(size_t) sec] != nullptr)
            {
                mb.clear();
                for (auto& e : blockEvents) toMidi (mb, e, e.data2);
                auto& vst = *own[(size_t) sec];
                juce::AudioBuffer<float> view (tmp.getArrayOfWritePointers(), juce::jlimit (2, 16, juce::jmax (vst.getTotalNumOutputChannels(), vst.getTotalNumInputChannels())), n);
                view.clear();
                vst.processBlock (view, mb);
                rack.fx[(size_t) sec].process (rack.fxSettings[(size_t) sec], view.getWritePointer (0), view.getWritePointer (1), n, bpm);
                for (int i = 0; i < n; ++i) { L[i] += view.getSample (0, i) * gl; R[i] += view.getSample (1, i) * gr; }
            }
            else if (shared != nullptr && onShared[(size_t) sec])
            {
                float g = dbToGain (mix.volumeDb[(size_t) sec]);
                for (auto& e : blockEvents)
                {
                    if (e.isNoteOn() && g <= 0) continue;
                    toMidi (sharedMb, e, e.isNoteOn() ? juce::jlimit (1, 127, juce::roundToInt (e.data2 * juce::jmin (g, 1.6f))) : e.data2);
                }
            }
            else
            {
                if (rack.sf[(size_t) sec] != nullptr) rack.sf[(size_t) sec]->render (blockEvents, tl.data(), tr.data(), n);
                else if (sec == DrumsSection) kit->render (blockEvents, tl.data(), tr.data(), n);
                else (*offline)[(size_t) sec].render (blockEvents, tl.data(), tr.data(), n);
                rack.fx[(size_t) sec].process (rack.fxSettings[(size_t) sec], tl.data(), tr.data(), n, bpm);
                for (int i = 0; i < n; ++i) { L[i] += tl[(size_t) i] * gl; R[i] += tr[(size_t) i] * gr; }
            }
        }
        if (shared != nullptr)
        {
            juce::AudioBuffer<float> view (tmp.getArrayOfWritePointers(), juce::jlimit (2, 16, juce::jmax (shared->getTotalNumOutputChannels(), shared->getTotalNumInputChannels())), n);
            view.clear();
            shared->processBlock (view, sharedMb);
            for (int i = 0; i < n; ++i) { L[i] += view.getSample (0, i); R[i] += view.getSample (1, i); }
        }
        bus.process (mix, L, R, n);
    }
    if (shared != nullptr) shared->releaseResources();
    for (auto& o : own) if (o != nullptr) o->releaseResources();

    auto mag = out.getMagnitude (0, total);   // master FX off: never write a clipped file
    if (mag > 0.99f) out.applyGain (0.99f / mag);
    auto written = AudioExport::write (target, out, sr, error);
    if (error.isEmpty() && prepError.isNotEmpty()) error = prepError;
    return written;
}

// ---------------------------------------------------------------------------
void ChordpeggioProcessor::changeAllBars (int delta)
{
    auto s = buildSettings();
    for (int sec = 0; sec < NumSections; ++sec)
    {
        const int b = juce::jlimit (1, kMaxBars, s.section[(size_t) sec].bars);
        const int nb = juce::jlimit (1, kMaxBars, b + delta);
        if (nb == b) continue;
        const int perBar = stepsPerBar (s.timeSig, s.section[(size_t) sec].rate);
        editPattern (sec, [&] (Pattern& pat)
        {
            if (nb > b)
            {
                // keep the music going: the new bars repeat the loop
                std::vector<SeqNote> add;
                for (int k = b; k < nb; ++k)
                {
                    const int src = k % b;
                    for (auto& n : pat.notes)
                        if (n.start >= src * perBar - 1e-9 && n.start < (src + 1) * perBar - 1e-9)
                        {
                            SeqNote c = n;
                            c.start += (k - src) * perBar;
                            add.push_back (c);
                        }
                }
                pat.notes.insert (pat.notes.end(), add.begin(), add.end());
            }
            else pat.trimTo ((double) nb * perBar);
        });
        if (auto* bp = apvts.getParameter (PID::sec (sec, "bars")))
            bp->setValueNotifyingHost (bp->convertTo0to1 ((float) nb));
    }
}

// ---------------------------------------------------------------------------
juce::String ChordpeggioProcessor::undoStateString()
{
    juce::XmlElement x ("Undo");
    auto* params = x.createNewChildElement ("Params");
    for (auto* prm : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm))
        {
            auto id = rp->getParameterID();
            if (id == "play" || id == "latch" || id == "sound") continue;   // transport-ish: not undone
            params->setAttribute (id, rp->getValue());
        }
    for (int i = 0; i < NumSections; ++i)
    {
        x.setAttribute ("p" + juce::String (i), juce::String (getPattern (i).toString()));
        x.setAttribute ("s" + juce::String (i), juce::String (getSynthParams (i).toString()));
        x.setAttribute ("n" + juce::String (i), sectionSynthNames[(size_t) i]);
    }
    x.setAttribute ("style", styleName);
    x.setAttribute ("sharedVst", sharedVstFlags());
    writePatternExtras (x, "u");
    return x.toString (juce::XmlElement::TextFormat().singleLine().withoutHeader());
}

void ChordpeggioProcessor::applyUndoState (const juce::String& state)
{
    auto x = juce::XmlDocument::parse (state);
    if (x == nullptr) return;
    applyingUndo = true;
    if (auto* params = x->getChildByName ("Params"))
        for (auto* prm : getParameters())
            if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm))
                if (params->hasAttribute (rp->getParameterID()))
                {
                    float v = (float) params->getDoubleAttribute (rp->getParameterID());
                    if (std::abs (rp->getValue() - v) > 1e-6f) rp->setValueNotifyingHost (v);
                }
    for (int i = 0; i < NumSections; ++i)
    {
        setPattern (i, Pattern::fromString (x->getStringAttribute ("p" + juce::String (i)).toStdString()));
        setSectionSynth (i, SynthParams::fromString (x->getStringAttribute ("s" + juce::String (i)).toStdString()),
                         x->getStringAttribute ("n" + juce::String (i)));
    }
    styleName = x->getStringAttribute ("style", styleName);
    if (x->hasAttribute ("sharedVst")) setSharedVstFlags (x->getStringAttribute ("sharedVst"));
    readPatternExtras (*x, "u");
    applyingUndo = false;
    stateChanged = true;
}

void ChordpeggioProcessor::pushUndoSnapshot()
{
    auto st = undoStateString();
    if (undoIndex >= 0 && undoIndex < (int) undoHistory.size() && undoHistory[(size_t) undoIndex] == st) return;
    undoHistory.resize ((size_t) (undoIndex + 1));
    undoHistory.push_back (st);
    if (undoHistory.size() > 100) undoHistory.erase (undoHistory.begin());
    undoIndex = (int) undoHistory.size() - 1;
}

void ChordpeggioProcessor::captureUndoIfChanged()
{
    if (applyingUndo) return;
    const int before = undoIndex;
    const size_t n = undoHistory.size();
    pushUndoSnapshot();
    if (undoIndex != before || undoHistory.size() != n) lastSessionDirty = true;
}

bool ChordpeggioProcessor::undo()
{
    if (! canUndo()) return false;
    --undoIndex;
    applyUndoState (undoHistory[(size_t) undoIndex]);
    undoHistory[(size_t) undoIndex] = undoStateString();   // as it reads back, so it isn't seen as a new change
    return true;
}

bool ChordpeggioProcessor::redo()
{
    if (! canRedo()) return false;
    ++undoIndex;
    applyUndoState (undoHistory[(size_t) undoIndex]);
    undoHistory[(size_t) undoIndex] = undoStateString();
    return true;
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ChordpeggioProcessor(); }
