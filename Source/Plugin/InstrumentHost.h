#pragma once
#include <JuceHeader.h>

/** Scans, loads and runs a hosted VST3 instrument that Chordpeggio plays. */
class InstrumentHost
{
public:
    InstrumentHost();
    ~InstrumentHost();

    juce::AudioPluginFormatManager formatManager;
    juce::KnownPluginList knownPlugins;

    juce::File getAppDataFolder() const;
    juce::PropertiesFile& getProperties() { return *props; }
    void saveKnownList();
    juce::Array<juce::PluginDescription> getInstruments() const;

    /** Message thread only. Replaces the current instrument. */
    bool load (const juce::PluginDescription& desc, juce::String& error);
    void unload();
    bool isLoaded() const { return instance != nullptr; }
    juce::String getName() const { return instance != nullptr ? currentDesc.name : juce::String(); }
    juce::AudioPluginInstance* getInstance() const { return instance.get(); }
    const juce::PluginDescription& getDescription() const { return currentDesc; }

    void prepare (double sampleRate, int blockSize);
    void releaseResources();

    /** Audio thread. Returns false if no instrument ran (caller renders the internal synth). */
    bool process (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi);

    juce::MemoryBlock getState() const;
    void setState (const juce::MemoryBlock& state);

    /** Creates a separate instance with the same state, for offline rendering. */
    std::unique_ptr<juce::AudioPluginInstance> createOfflineCopy (double sampleRate, int blockSize, juce::String& error);

    std::unique_ptr<juce::XmlElement> toXml() const;
    void fromXml (const juce::XmlElement& xml);

private:
    std::unique_ptr<juce::PropertiesFile> props;
    std::unique_ptr<juce::AudioPluginInstance> instance;
    juce::PluginDescription currentDesc;
    juce::CriticalSection lock;
    juce::AudioBuffer<float> scratch;
    double sampleRate = 44100;
    int blockSize = 512;
};
