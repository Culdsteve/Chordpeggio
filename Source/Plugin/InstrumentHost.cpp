#include "InstrumentHost.h"

InstrumentHost::InstrumentHost()
{
    formatManager.addDefaultFormats();

    juce::PropertiesFile::Options o;
    o.applicationName = "Chordpeggio";
    o.filenameSuffix = ".settings";
    o.folderName = "Chordpeggio";
    o.osxLibrarySubFolder = "Application Support";
    props = std::make_unique<juce::PropertiesFile> (o);

    if (auto xml = props->getXmlValue ("knownPlugins"))
        knownPlugins.recreateFromXml (*xml);
}

InstrumentHost::~InstrumentHost()
{
    saveKnownList();
    unload();
}

juce::File InstrumentHost::getAppDataFolder() const
{
    auto f = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Chordpeggio");
    f.createDirectory();
    return f;
}

void InstrumentHost::saveKnownList()
{
    if (auto xml = knownPlugins.createXml())
        props->setValue ("knownPlugins", xml.get());
    props->saveIfNeeded();
}

juce::Array<juce::PluginDescription> InstrumentHost::getInstruments() const
{
    juce::Array<juce::PluginDescription> list;
    for (auto& d : knownPlugins.getTypes())
        if (d.isInstrument && ! d.name.containsIgnoreCase ("Chordpeggio"))
            list.add (d);
    return list;
}

bool InstrumentHost::load (const juce::PluginDescription& desc, juce::String& error)
{
    auto inst = formatManager.createPluginInstance (desc, sampleRate, blockSize, error);
    if (inst == nullptr) return false;

    inst->enableAllBuses();
    inst->setPlayConfigDetails (0, juce::jmax (2, inst->getTotalNumOutputChannels()), sampleRate, blockSize);
    inst->prepareToPlay (sampleRate, blockSize);

    std::unique_ptr<juce::AudioPluginInstance> old;
    {
        const juce::ScopedLock sl (lock);
        old = std::move (instance);
        instance = std::move (inst);
        currentDesc = desc;
        scratch.setSize (juce::jmax (2, instance->getTotalNumOutputChannels(), instance->getTotalNumInputChannels()), blockSize);
    }
    if (old != nullptr) old->releaseResources();
    return true;
}

void InstrumentHost::unload()
{
    std::unique_ptr<juce::AudioPluginInstance> old;
    {
        const juce::ScopedLock sl (lock);
        old = std::move (instance);
        currentDesc = {};
    }
    if (old != nullptr) old->releaseResources();
}

void InstrumentHost::prepare (double sr, int bs)
{
    const juce::ScopedLock sl (lock);
    sampleRate = sr; blockSize = bs;
    if (instance != nullptr)
    {
        instance->setPlayConfigDetails (0, juce::jmax (2, instance->getTotalNumOutputChannels()), sr, bs);
        instance->prepareToPlay (sr, bs);
        scratch.setSize (juce::jmax (2, instance->getTotalNumOutputChannels(), instance->getTotalNumInputChannels()), bs);
    }
}

void InstrumentHost::releaseResources()
{
    const juce::ScopedLock sl (lock);
    if (instance != nullptr) instance->releaseResources();
}

bool InstrumentHost::process (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    const juce::ScopedTryLock sl (lock);
    if (! sl.isLocked() || instance == nullptr) return false;

    const int n = buffer.getNumSamples();
    if (scratch.getNumSamples() < n)
        return false; // host gave a larger block than announced; skip rather than allocate
    juce::AudioBuffer<float> view (scratch.getArrayOfWritePointers(), scratch.getNumChannels(), n);
    view.clear();
    instance->processBlock (view, midi);
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        buffer.copyFrom (ch, 0, view, juce::jmin (ch, view.getNumChannels() - 1), 0, n);
    return true;
}

juce::MemoryBlock InstrumentHost::getState() const
{
    juce::MemoryBlock mb;
    if (instance != nullptr) instance->getStateInformation (mb);
    return mb;
}

void InstrumentHost::setState (const juce::MemoryBlock& state)
{
    if (instance != nullptr && state.getSize() > 0)
        instance->setStateInformation (state.getData(), (int) state.getSize());
}

std::unique_ptr<juce::AudioPluginInstance> InstrumentHost::createOfflineCopy (double sr, int bs, juce::String& error)
{
    if (instance == nullptr) { error = "No instrument loaded"; return nullptr; }
    auto inst = formatManager.createPluginInstance (currentDesc, sr, bs, error);
    if (inst == nullptr) return nullptr;
    inst->enableAllBuses();
    auto state = getState();
    if (state.getSize() > 0) inst->setStateInformation (state.getData(), (int) state.getSize());
    inst->setNonRealtime (true);
    inst->setPlayConfigDetails (0, juce::jmax (2, inst->getTotalNumOutputChannels()), sr, bs);
    inst->prepareToPlay (sr, bs);
    return inst;
}

std::unique_ptr<juce::XmlElement> InstrumentHost::toXml() const
{
    auto xml = std::make_unique<juce::XmlElement> ("Instrument");
    if (instance != nullptr)
    {
        xml->addChildElement (currentDesc.createXml().release());
        xml->setAttribute ("state", getState().toBase64Encoding());
    }
    return xml;
}

void InstrumentHost::fromXml (const juce::XmlElement& xml)
{
    if (auto* d = xml.getChildByName ("PLUGIN"))
    {
        juce::PluginDescription desc;
        if (desc.loadFromXml (*d))
        {
            juce::String err;
            if (load (desc, err))
            {
                juce::MemoryBlock mb;
                mb.fromBase64Encoding (xml.getStringAttribute ("state"));
                setState (mb);
            }
        }
    }
    else
    {
        unload();
    }
}
