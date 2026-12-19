#pragma once
#include <JuceHeader.h>
#include "../Engine/Engine.h"
#include "../Engine/HybridSynth.h"
#include "../Engine/OfflineRender.h"
#include "InstrumentHost.h"

/** Parameter id helpers: section params are "<prefix>_<name>", prefixes arp/chd/rec/mel/bas. */
namespace PID
{
inline juce::String sec (int section, const char* name)
{
    static const char* prefixes[] = { "arp", "chd", "rec", "mel", "bas" };
    return juce::String (prefixes[section]) + "_" + name;
}
}

/** Display name of a section ("Melody", "Arp", ...). */
inline juce::String sectionName (int section)
{
    static const char* names[] = { "Arp", "Chord", "Record", "Melody", "Bass" };
    return names[juce::jlimit (0, 4, section)];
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
    InstrumentHost instrument;
    juce::MidiKeyboardState keyboardState;

    cp::Pattern getPattern (int section);
    void setPattern (int section, const cp::Pattern& p);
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
    bool importMidi (int section, const juce::File& file, juce::String& error);

    /** Renders the Record clip (or current sequence) to MP3/WAV. */
    juce::File exportAudio (const juce::File& target, juce::String& error);

    // UI state
    int themeIndex = 1;   // Obsidian Rune
    int editorWidth = 1580, editorHeight = 1010;
    std::atomic<bool> stateChanged { false };   // tells the editor to refresh after a preset load

    double getCurrentBpm() const { return lastBpm.load(); }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    float p (const juce::String& id) const;

    juce::SpinLock engineLock, synthLock;
    std::unique_ptr<std::array<cp::HybridSynth, cp::NumSections>> synths;
    std::array<cp::SynthParams, cp::NumSections> pendingSynth;
    std::array<juce::String, cp::NumSections> sectionSynthNames;
    bool synthDirty = true;
    std::vector<cp::MidiEvent> synthScratch;
    std::vector<float> synthTmpL, synthTmpR, monoTmp;
    std::vector<cp::MidiEvent> inEvents, outEvents;
    juce::MidiBuffer instrumentMidi;
    std::atomic<double> lastBpm { 120.0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChordpeggioProcessor)
};
