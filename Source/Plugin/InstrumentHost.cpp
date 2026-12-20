#include "InstrumentHost.h"

namespace
{
/** Runs the ChordpeggioScanner helper for each plug-in file, so a plug-in that crashes or
    hangs while being scanned can't take Chordpeggio (or the DAW) down with it. Chordpeggio's
    own files are skipped: loading the plug-in inside itself is a common cause of scan crashes. */
class HelperScanner : public juce::KnownPluginList::CustomScanner
{
public:
    bool findPluginTypesFor (juce::AudioPluginFormat& format, juce::OwnedArray<juce::PluginDescription>& result,
                             const juce::String& fileOrIdentifier) override
    {
        if (InstrumentHost::isOwnPlugin (fileOrIdentifier))
            return true;   // "scanned fine, nothing in it"

        auto helper = InstrumentHost::findScannerHelper();
        if (! helper.existsAsFile())
        {
            format.findAllTypesForFile (result, fileOrIdentifier);   // fall back to scanning in-process
            return true;
        }

        auto out = juce::File::getSpecialLocation (juce::File::tempDirectory)
                       .getNonexistentChildFile ("chordpeggio_scan", ".xml", false);
        juce::ChildProcess child;
        if (! child.start (juce::StringArray { helper.getFullPathName(), "--scan", fileOrIdentifier, out.getFullPathName() }, 0))
        {
            format.findAllTypesForFile (result, fileOrIdentifier);
            return true;
        }

        const auto started = juce::Time::getMillisecondCounter();
        while (child.isRunning())
        {
            if (shouldExit() || juce::Time::getMillisecondCounter() - started > timeoutMs)
            {
                child.kill();
                out.deleteFile();
                return false;   // hung: goes on the failed list instead of freezing the scan
            }
            juce::Thread::sleep (20);
        }

        const bool ok = child.getExitCode() == 0;
        if (ok)
            if (auto xml = juce::XmlDocument::parse (out))
                for (auto* e : xml->getChildIterator())
                {
                    auto d = std::make_unique<juce::PluginDescription>();
                    if (d->loadFromXml (*e) && ! InstrumentHost::isOwnPlugin (d->name))
                        result.add (d.release());
                }
        out.deleteFile();
        return ok;   // false = crashed: Chordpeggio keeps running and lists the file as failed
    }

private:
    static constexpr juce::uint32 timeoutMs = 60000;
};
} // namespace

juce::File InstrumentHost::findScannerHelper()
{
   #if JUCE_WINDOWS
    const char* exeName = "ChordpeggioScanner.exe";
   #else
    const char* exeName = "ChordpeggioScanner";
   #endif
    // next to the plug-in binary (Chordpeggio.vst3/Contents/x86_64-win/) or the standalone exe
    auto here = juce::File::getSpecialLocation (juce::File::currentExecutableFile).getParentDirectory();
    for (auto dir : { here, here.getParentDirectory(), here.getParentDirectory().getParentDirectory().getParentDirectory() })
    {
        auto f = dir.getChildFile (exeName);
        if (f.existsAsFile()) return f;
    }
    return {};
}

bool InstrumentHost::isOwnPlugin (const juce::String& fileOrName)
{
    return juce::File::createFileWithoutCheckingPath (fileOrName).getFileNameWithoutExtension().containsIgnoreCase ("Chordpeggio")
        || fileOrName.containsIgnoreCase ("Chordpeggio.vst3");
}

InstrumentHost::InstrumentHost() : InstrumentSlot (formatManager)
{
    formatManager.addDefaultFormats();

    juce::PropertiesFile::Options o;
    o.applicationName = "Chordpeggio";
    o.filenameSuffix = ".settings";
    o.folderName = "Chordpeggio";
    o.osxLibrarySubFolder = "Application Support";
    props = std::make_unique<juce::PropertiesFile> (o);

    knownList = &knownPlugins;
    if (auto xml = props->getXmlValue ("knownPlugins"))
        knownPlugins.recreateFromXml (*xml);
    knownPlugins.setCustomScanner (std::make_unique<HelperScanner>());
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

bool InstrumentSlot::load (const juce::PluginDescription& desc, juce::String& error)
{
    auto inst = formats.createPluginInstance (desc, sampleRate, blockSize, error);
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

void InstrumentSlot::unload()
{
    std::unique_ptr<juce::AudioPluginInstance> old;
    {
        const juce::ScopedLock sl (lock);
        old = std::move (instance);
        currentDesc = {};
    }
    if (old != nullptr) old->releaseResources();
}

void InstrumentSlot::prepare (double sr, int bs)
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

void InstrumentSlot::releaseResources()
{
    const juce::ScopedLock sl (lock);
    if (instance != nullptr) instance->releaseResources();
}

bool InstrumentSlot::process (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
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

juce::MemoryBlock InstrumentSlot::getState() const
{
    juce::MemoryBlock mb;
    if (instance != nullptr) instance->getStateInformation (mb);
    return mb;
}

void InstrumentSlot::setState (const juce::MemoryBlock& state)
{
    if (instance != nullptr && state.getSize() > 0)
        instance->setStateInformation (state.getData(), (int) state.getSize());
}

std::unique_ptr<juce::AudioPluginInstance> InstrumentSlot::createOfflineCopy (double sr, int bs, juce::String& error)
{
    if (instance == nullptr) { error = "No instrument loaded"; return nullptr; }
    auto inst = formats.createPluginInstance (currentDesc, sr, bs, error);
    if (inst == nullptr) return nullptr;
    inst->enableAllBuses();
    auto state = getState();
    if (state.getSize() > 0) inst->setStateInformation (state.getData(), (int) state.getSize());
    inst->setNonRealtime (true);
    inst->setPlayConfigDetails (0, juce::jmax (2, inst->getTotalNumOutputChannels()), sr, bs);
    inst->prepareToPlay (sr, bs);
    return inst;
}

std::unique_ptr<juce::XmlElement> InstrumentSlot::toXml() const
{
    auto xml = std::make_unique<juce::XmlElement> ("Instrument");
    if (instance != nullptr)
    {
        xml->addChildElement (currentDesc.createXml().release());
        xml->setAttribute ("name", currentDesc.name);
        xml->setAttribute ("state", getState().toBase64Encoding());
    }
    return xml;
}

void InstrumentSlot::fromXml (const juce::XmlElement& xml)
{
    if (auto* d = xml.getChildByName ("PLUGIN"))
    {
        juce::PluginDescription desc;
        if (desc.loadFromXml (*d))
        {
            juce::String err;
            bool ok = load (desc, err);
            // the file may have moved since the session or template was saved: try the scanned copy
            if (! ok && knownList != nullptr)
                for (auto& k : knownList->getTypes())
                    if (k.name == desc.name && k.pluginFormatName == desc.pluginFormatName
                        && k.fileOrIdentifier != desc.fileOrIdentifier && load (k, err)) { ok = true; break; }
            if (ok)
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
