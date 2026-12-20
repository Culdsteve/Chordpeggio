#pragma once
#include <JuceHeader.h>

/** One hosted VST3 instrument (the shared slot, or one section's own). */
class InstrumentSlot
{
public:
    explicit InstrumentSlot (juce::AudioPluginFormatManager& fm) : formats (fm) {}
    virtual ~InstrumentSlot() { unload(); }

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
    /** Scanned plug-ins, used to find a VST whose file moved. Set by the owner. */
    const juce::KnownPluginList* knownList = nullptr;

private:
    juce::AudioPluginFormatManager& formats;
    std::unique_ptr<juce::AudioPluginInstance> instance;
    juce::PluginDescription currentDesc;
    juce::CriticalSection lock;
    juce::AudioBuffer<float> scratch;
    double sampleRate = 44100;
    int blockSize = 512;
};

/** The plug-in catalogue (scanning, known list) plus the shared instrument slot. */
class InstrumentHost : public InstrumentSlot
{
public:
    InstrumentHost();
    ~InstrumentHost() override;

    juce::AudioPluginFormatManager formatManager;
    juce::KnownPluginList knownPlugins;

    juce::File getAppDataFolder() const;
    /** The out-of-process scanner helper (ChordpeggioScanner.exe), or a non-existent file. */
    static juce::File findScannerHelper();
    /** True for Chordpeggio's own plug-in files, which the scanner skips. */
    static bool isOwnPlugin (const juce::String& fileOrName);
    juce::PropertiesFile& getProperties() { return *props; }
    void saveKnownList();
    juce::Array<juce::PluginDescription> getInstruments() const;

private:
    std::unique_ptr<juce::PropertiesFile> props;
};
