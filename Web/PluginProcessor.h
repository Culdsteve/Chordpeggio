#pragma once
// The web version's ChordpeggioProcessor. It has the same parameters, patterns, sounds and preset /
// dice functions as the plug-in (most function bodies are taken from Source/Plugin/PluginProcessor.cpp
// by Web/extract.py when the web version is built), without VST hosting, files or a JUCE editor.
#include <JuceHeader.h>
#include "Engine/Engine.h"
#include "Engine/HybridSynth.h"
#include "Engine/OfflineRender.h"
#include "Engine/Mixer.h"
#include "Engine/SoundFont.h"
#include "Engine/TrackFx.h"
#include <array>
#include <atomic>
#include <memory>

namespace PID
{
inline juce::String sec (int section, const char* name)
{
    static const char* prefixes[] = { "arp", "chd", "rec", "mel", "bas", "cnt", "drm" };
    return juce::String (prefixes[section]) + "_" + name;
}
inline juce::String sec (int section, const juce::String& name) { return sec (section, name.toRawUTF8()); }
}

inline juce::String sectionName (int section)
{
    static const char* names[] = { "Arp", "Chord", "Record", "Melody", "Bass", "Counter", "Drums" };
    return names[juce::jlimit (0, cp::NumSections - 1, section)];
}

/** No VSTs on the web: the shared instrument is always empty. */
struct WebNoInstrument
{
    void unload() {}
    bool isLoaded() const { return false; }
    juce::String getName() const { return {}; }
};

class ChordpeggioProcessor : public juce::AudioProcessor
{
public:
    ChordpeggioProcessor();
    ~ChordpeggioProcessor();

    void prepare (double sampleRate, int maxBlock);
    /** Renders one block: `in` are incoming MIDI events (keyboard), the audio is written to L/R. */
    void processBlock (const std::vector<cp::MidiEvent>& in, float* left, float* right, int n);

    juce::AudioProcessorValueTreeState apvts;
    cp::Engine engine;
    WebNoInstrument instrument;
    std::vector<juce::RangedAudioParameter*> getParameters() const
    {
        std::vector<juce::RangedAudioParameter*> v;
        for (auto& p : apvts.params) v.push_back (p.get());
        return v;
    }

    bool sectionUsesVst (int) const { return false; }
    bool sectionOnSharedVst (int) const { return false; }
    juce::String sectionSoundLabel (int section) const;

    // SoundFont + FX (as in the plug-in)
    std::shared_ptr<const cp::SoundFontBank> getSoundFontBank() const { return sfBank; }
    /** Loads a .sf2 the page downloaded (bytes in WebAssembly memory). */
    bool loadSoundFontMemory (const void* data, size_t size, const std::string& name, std::string& error);
    int soundFontProgram (int section) const;
    int autoSoundFontProgram (int section) const { return autoProgram[(size_t) juce::jlimit (0, cp::NumSections - 1, section)].load(); }
    bool sectionUsesSoundFont (int section) const;
    bool sectionWantsSoundFont (int section) const;
    void setSectionSource (int section, bool soundFont, int program = -1);
    cp::FxSettings getFx (int section) const;
    void setFx (int section, const cp::FxSettings& fx);
    void applyAutoSoundSources();
    void applyAutoSoundSource (int section);
    cp::TrackSetup buildTrackSetup() const;

    cp::MixerSettings buildMixer() const;
    cp::MixerMeters meters;

    cp::Pattern getPattern (int section);
    void setPattern (int section, const cp::Pattern& p);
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
    void resetPatternN (int section, int k);
    void clearPatternExtras (int section = -1);
    bool getPatternVar (int section, int k) const;
    void setPatternVar (int section, int k, bool on);
    juce::String getOrderText (int section) const;
    void setOrderText (int section, const juce::String& text);
    static std::vector<int> parseOrder (const juce::String& text);
    cp::UserPatternSet userPatternSet();
    std::array<int, cp::NumSections> viewPattern {};
    template <typename Fn> void editPattern (int section, Fn&& fn)
    {
        fn (engine.patterns[(size_t) section]);
        engine.patterns[(size_t) section].sortByTime();
    }

    cp::EngineSettings buildSettings() const;
    cp::SynthParams getSynthParams (int section = cp::ArpSection);
    void setSynthParams (const cp::SynthParams& p, const juce::String& presetName = {});
    void setSectionSynth (int section, const cp::SynthParams& p, const juce::String& presetName = {});
    juce::String preferredSound (const juce::String& name) const;
    bool setSectionSynthByName (int section, const juce::String& presetName);
    juce::String getSectionSynthName (int section) const { return sectionSynthNames[(size_t) juce::jlimit (0, cp::NumSections - 1, section)]; }
    juce::String synthPresetName { "Concert Harp" };
    juce::String styleName { "Fantasy" };
    juce::String getDrumKitName() const { return sectionSynthNames[cp::DrumsSection]; }

    std::vector<cp::TimedNote> renderSectionNotes (int section);
    double songQuarters() const;
    std::array<std::vector<cp::TimedNote>, cp::NumSections> renderAllSections();
    void changeAllBars (int delta);

    std::atomic<bool> stateChanged { false };
    double getCurrentBpm() const { return lastBpm.load(); }
    void stopPlayback();
    /** Sample rate the page's audio runs at. */
    double sampleRate = 48000.0;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    float p (const juce::String& id) const;

    std::array<std::atomic<uint64_t>, cp::NumSections> orderPacked {};
    static uint64_t packOrder (const std::vector<int>& order);
    static void unpackOrder (uint64_t v, cp::SectionSettings& ss);
    juce::SpinLock engineLock, synthLock;

    struct SfRack
    {
        std::shared_ptr<const cp::SoundFontBank> bank;
        std::array<std::unique_ptr<cp::SoundFontPlayer>, cp::NumSections> players;
    };
    std::unique_ptr<SfRack> sfActive;
    std::shared_ptr<const cp::SoundFontBank> sfBank;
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
    std::vector<float> synthTmpL, synthTmpR;
    std::vector<cp::MidiEvent> outEvents;
    cp::MasterBus master;
    std::atomic<double> lastBpm { 120.0 };
};
