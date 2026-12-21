#pragma once
#include <JuceHeader.h>
#include "../Engine/Engine.h"
#include "../Engine/HybridSynth.h"
#include "../Engine/OfflineRender.h"
#include "../Engine/Mixer.h"
#include "../Engine/SoundFont.h"
#include "../Engine/TrackFx.h"
#include <mutex>
#include "InstrumentHost.h"

/** Parameter id helpers: section params are "<prefix>_<name>", prefixes arp/chd/rec/mel/bas. */
namespace PID
{
inline juce::String sec (int section, const char* name)
{
    static const char* prefixes[] = { "arp", "chd", "rec", "mel", "bas", "cnt", "drm" };
    return juce::String (prefixes[section]) + "_" + name;
}
inline juce::String sec (int section, const juce::String& name) { return sec (section, name.toRawUTF8()); }
}

/** Display name of a section ("Melody", "Arp", ...). */
inline juce::String sectionName (int section)
{
    static const char* names[] = { "Arp", "Chord", "Record", "Melody", "Bass", "Counter", "Drums" };
    return names[juce::jlimit (0, cp::NumSections - 1, section)];
}

class ChordpeggioProcessor : public juce::AudioProcessor
{
public:
    ChordpeggioProcessor();
    ~ChordpeggioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Chordpeggio"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // ------------------------------------------------------------------
    juce::AudioProcessorValueTreeState apvts;
    cp::Engine engine;
    InstrumentHost instrument;   // shared VST: plays every section that has no VST of its own
    /** Each section's own VST (empty = use the shared VST, else the built-in sound). */
    std::array<std::unique_ptr<InstrumentSlot>, cp::NumSections> sectionInstruments;
    std::array<std::atomic<bool>, cp::NumSections> useSharedVst;
    InstrumentSlot& sectionInstrument (int section) { return *sectionInstruments[(size_t) juce::jlimit (0, cp::NumSections - 1, section)]; }
    /** True when a VST (the section's own or the shared one) plays this section. */
    bool sectionUsesVst (int section) const;
    /** v8: whether a section without its own VST plays the shared VST (true) or its built-in sound.
        Each section decides for itself, so changing one section never changes the others. */
    bool sectionWantsShared (int section) const { return useSharedVst[(size_t) juce::jlimit (0, cp::NumSections - 1, section)].load(); }
    void setSectionWantsShared (int section, bool on) { useSharedVst[(size_t) juce::jlimit (0, cp::NumSections - 1, section)] = on; stateChanged = true; }
    /** The section plays the shared VST right now. */
    bool sectionOnSharedVst (int section) const;
    juce::String sharedVstFlags() const;
    void setSharedVstFlags (const juce::String& flags);
    /** What plays a section: "VST: name", "Shared VST: name" or the built-in sound's name. */
    juce::String sectionSoundLabel (int section) const;

    // v10: SoundFont player and per-track FX ------------------------------------------------
    /** The loaded SoundFont bank (null while loading or when none was found). Message thread. */
    std::shared_ptr<const cp::SoundFontBank> getSoundFontBank() const;
    /** "GeneralUser-GS.sf2 (287 instruments)", "Loading...", or why none is loaded. */
    juce::String soundFontStatus() const;
    /** Loads a .sf2 in the background ("" = the factory bank, GeneralUser GS). */
    void loadSoundFont (const juce::String& path);
    juce::String getSoundFontPath() const { return soundFontPath; }
    /** Waits until the bank finished loading (tests, offline renders). */
    bool waitForSoundFont (int timeoutMs);
    juce::File findFactorySoundFont() const;
    /** Program a section plays from the bank (Drums: GS kit), -1 when it plays the built-in synth. */
    int soundFontProgram (int section) const;
    /** What Auto picks for the section's current sound (-1 = no real-instrument match). */
    int autoSoundFontProgram (int section) const { return autoProgram[(size_t) juce::jlimit (0, cp::NumSections - 1, section)].load(); }
    /** The section wants the SoundFont and the bank has an instrument for it. */
    bool sectionUsesSoundFont (int section) const;
    bool sectionWantsSoundFont (int section) const;
    void setSectionSource (int section, bool soundFont, int program = -1);
    cp::FxSettings getFx (int section) const;
    void setFx (int section, const cp::FxSettings& fx);
    /** v10 defaults: real instruments play the SoundFont with a matching FX preset,
        synth / fantasy / FX sounds keep the built-in synth. */
    void applyAutoSoundSources();
    void applyAutoSoundSource (int section);
    cp::TrackSetup buildTrackSetup() const;
    std::atomic<int> soundFontLoads { 0 };

    // Mixer
    cp::MixerSettings buildMixer() const;
    cp::MixerMeters meters;
    juce::MidiKeyboardState keyboardState;

    cp::Pattern getPattern (int section);
    void setPattern (int section, const cp::Pattern& p);

    // v9: patterns 1..4 of a section (k = 0..3). Pattern 1 is the generated / drawn one; 2..4 are
    // made from it until the user edits them, then they keep the user's notes.
    cp::Pattern getPatternN (int section, int k);
    void setPatternN (int section, int k, const cp::Pattern& p);
    template <typename Fn> void editPatternN (int section, int k, Fn&& fn)
    {
        if (k <= 0) { editPattern (section, fn); return; }
        auto pat = getPatternN (section, k);
        fn (pat);
        setPatternN (section, k, pat);
    }
    bool isPatternOwned (int section, int k);
    void resetPatternN (int section, int k);          // back to "made from pattern 1"
    void clearPatternExtras (int section = -1);       // user patterns 2..4 and the order (-1 = all)
    bool getPatternVar (int section, int k) const;
    void setPatternVar (int section, int k, bool on);
    /** The order the patterns play in, as text ("1 2 1 3"); empty = 1, 2, .. Patterns. */
    juce::String getOrderText (int section) const;
    void setOrderText (int section, const juce::String& text);
    static std::vector<int> parseOrder (const juce::String& text);
    cp::UserPatternSet userPatternSet();
    /** Which square the grid shows (0..3), per section; the panel and grid share it. */
    std::array<int, cp::NumSections> viewPattern {};
    template <typename Fn> void editPattern (int section, Fn&& fn)
    {
        const juce::SpinLock::ScopedLockType sl (engineLock);
        fn (engine.patterns[(size_t) section]);
        engine.patterns[(size_t) section].sortByTime();
    }

    /** Engine settings built from the parameters (message or audio thread). */
    cp::EngineSettings buildSettings() const;

    /** Built-in synth sound of one section (each section plays its own sound). */
    cp::SynthParams getSynthParams (int section = cp::ArpSection);
    /** Sets every section's sound. */
    void setSynthParams (const cp::SynthParams& p, const juce::String& presetName = {});
    void setSectionSynth (int section, const cp::SynthParams& p, const juce::String& presetName = {});
    /** v13: with "Modal Bells & Plucks" on, the modal version of a bell / pluck / bright percussion sound. */
    juce::String preferredSound (const juce::String& name) const;
    /** Loads a synth preset by name into one section (-1 = every section). */
    bool setSectionSynthByName (int section, const juce::String& presetName);
    juce::String getSectionSynthName (int section) const { return sectionSynthNames[(size_t) juce::jlimit (0, cp::NumSections - 1, section)]; }
    juce::String synthPresetName { "Concert Harp" };   // the sound chosen last (used to name templates)

    /** Style shown in file names: the last factory preset or progression category loaded. */
    juce::String styleName { "Fantasy" };
    /** "Style - Key Scale - 120 BPM" (+ " - suffix"), safe to use as a file name. */
    juce::String suggestedFileName (const juce::String& suffix = {}) const;

    // Presets & files
    std::unique_ptr<juce::XmlElement> createStateXml (bool includeInstrument = true);
    void restoreStateXml (const juce::XmlElement& xml);
    bool savePresetFile (const juce::File& f);
    bool loadPresetFile (const juce::File& f);
    juce::File getUserFolder (const juce::String& sub) const;

    // Instrument templates (internal synth or VST state)
    juce::StringArray getTemplateNames() const;
    bool saveTemplate (const juce::String& name);
    bool loadTemplate (const juce::String& name, juce::String& error);

    // MIDI export / import
    std::vector<cp::TimedNote> renderSectionNotes (int section);
    juce::File writeSectionMidi (int section, const juce::File& target);
    /** One MIDI file with a named track (and channel) per section, as long as the longest loop. */
    juce::File writeSongMidi (const juce::File& target);
    /** Song length used by the song / stem exports, in quarter notes. */
    double songQuarters() const;
    /** Writes "<name> - Melody.mid/.wav", ... into `folder`. Returns how many files were written. */
    int exportStems (const juce::File& folder, bool withAudio, juce::String& error);
    /** Notes of every section that plays (Record notes keep their section), for the song exports. */
    std::array<std::vector<cp::TimedNote>, cp::NumSections> renderAllSections();
    bool importMidi (int section, const juce::File& file, juce::String& error);

    /** Renders the Record clip (or current sequence) to MP3/WAV, through the mixer.
        `onlySection` >= 0 renders just that section (a stem). Blocks until written. */
    juce::File exportAudio (const juce::File& target, juce::String& error, int onlySection = -1);

    /** An audio export prepared on the message thread (notes, sounds, offline VST copies) and
        rendered on a background thread, so playback and the UI keep running. */
    struct AudioJob
    {
        juce::File target;
        int onlySection = -1;
        bool empty = false;
        double quarters = 0, bpm = 120;
        std::array<std::vector<cp::TimedNote>, cp::NumSections> notes;
        std::array<cp::SynthParams, cp::NumSections> synth;
        std::array<int, cp::NumSections> behavior {};
        int drumKit = 0;
        cp::MixerSettings mix;
        cp::TrackSetup tracks;
        std::unique_ptr<juce::AudioPluginInstance> shared;
        std::array<bool, cp::NumSections> onShared {};
        std::array<std::unique_ptr<juce::AudioPluginInstance>, cp::NumSections> own;
        juce::String prepError;
        /** Renders and writes the file (any thread). Returns the file written, or {} and `error`. */
        juce::File run (juce::String& error);
    };
    std::unique_ptr<AudioJob> prepareAudioJob (const juce::File& target, int onlySection = -1);
    /** Song MIDI + stems as jobs: MIDI files are written now, audio jobs are returned. */
    std::vector<std::unique_ptr<AudioJob>> prepareStemJobs (const juce::File& folder, int& midiWritten, juce::String& error);
    std::atomic<bool> exportBusy { false };

    /** Drums: built-in kit (by name) for the Drums section. */
    juce::String getDrumKitName() const { return sectionSynthNames[cp::DrumsSection]; }

    // Bars: + / - on every section at once. + repeats the loop into the new bar.
    void changeAllBars (int delta);

    // Undo / redo: snapshots of the parameters, patterns and sounds
    void pushUndoSnapshot();                 // call after a change (the editor's timer does this)
    bool undo();
    bool redo();
    bool canUndo() const { return undoIndex > 0; }
    bool canRedo() const { return undoIndex + 1 < (int) undoHistory.size(); }
    /** Compares the current state with the last snapshot and records it when it changed. */
    void captureUndoIfChanged();

    // UI state
    int themeIndex = 1;   // Obsidian Rune
    int editorWidth = 1580, editorHeight = 1010;
    int bottomTab = -1;   // -1 hidden, 0 Record, 1 Mixer
    std::atomic<bool> stateChanged { false };   // tells the editor to refresh after a preset load

    double getCurrentBpm() const { return lastBpm.load(); }

    // v7: the stand-alone app reopens with the settings it had when it closed
    void loadLastSession();
    void saveLastSession();
    void saveLastSessionIfDirty();   // the editor calls this: writes at most every 2 s after a change
    juce::File lastSessionFile() const;
    bool remembersLastSession() const;
    bool forceLastSession = false;   // tests: behave like the stand-alone app
    /** Stops PLAY and every note (saving and exporting do this). */
    void stopPlayback();

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    juce::String undoStateString();
    void applyUndoState (const juce::String& state);
    std::vector<juce::String> undoHistory;
    int undoIndex = -1;
    bool applyingUndo = false;

    // audio routing
    enum class Route { Internal, Shared, Own };
    std::array<Route, cp::NumSections> lastRoute {};
    cp::MasterBus master;
    juce::AudioBuffer<float> vstBuf, mixBuf;
    juce::MidiBuffer vstMidi;
    float p (const juce::String& id) const;

    std::array<std::atomic<uint64_t>, cp::NumSections> orderPacked {};
    static uint64_t packOrder (const std::vector<int>& order);
    static void unpackOrder (uint64_t v, cp::SectionSettings& ss);
    void writePatternExtras (juce::XmlElement& x, const juce::String& prefix = {});
    void readPatternExtras (const juce::XmlElement& x, const juce::String& prefix = {});
    juce::SpinLock engineLock, synthLock;
    // v10 SoundFont racks: built by the loader thread, swapped in by the audio thread
    struct SfRack
    {
        std::shared_ptr<const cp::SoundFontBank> bank;
        std::array<std::unique_ptr<cp::SoundFontPlayer>, cp::NumSections> players;
    };
    std::unique_ptr<SfRack> sfActive, sfPending, sfRetired;
    std::shared_ptr<const cp::SoundFontBank> sfBank;
    mutable std::mutex sfMutex;
    juce::String sfStatus { "Loading SoundFont..." }, soundFontPath;
    std::atomic<bool> sfLoading { false };
    class SfLoader;
    std::unique_ptr<SfLoader> sfLoader;
    void loadSoundFontNow (const juce::String& path);
    std::array<std::atomic<int>, cp::NumSections> autoProgram;
    void updateAutoPrograms();
    std::array<bool, cp::NumSections> lastSf {};
    std::array<cp::TrackFx, cp::NumSections> trackFx;
    struct FxRaw { std::atomic<float>* v[21] {}; };
    std::array<FxRaw, cp::NumSections> fxRaw;
    std::array<std::atomic<float>*, cp::NumSections> srcRaw {}, progRaw {};
    cp::FxSettings readFx (int section) const;
    std::unique_ptr<std::array<cp::HybridSynth, cp::NumSections>> synths;
    cp::DrumKitSynth drumKit;
    std::atomic<int> pendingKit { 0 };
    std::array<cp::SynthParams, cp::NumSections> pendingSynth;
    std::array<juce::String, cp::NumSections> sectionSynthNames;
    bool synthDirty = true;
    std::vector<cp::MidiEvent> synthScratch;
    std::vector<float> synthTmpL, synthTmpR, monoTmp;
    std::vector<cp::MidiEvent> inEvents, outEvents;
    juce::MidiBuffer instrumentMidi;
    std::atomic<double> lastBpm { 120.0 };
    bool lastSessionDirty = false, lastSessionReady = false;
    double lastSessionSavedMs = 0, lastSessionTime = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChordpeggioProcessor)
};
