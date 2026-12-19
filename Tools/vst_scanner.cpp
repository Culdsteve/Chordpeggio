// ChordpeggioScanner: scans ONE plug-in file in its own process and writes what it found
// as XML. Chordpeggio runs this helper for every file during "Scan VSTs", so a plug-in that
// crashes or hangs while being scanned only takes this little process down, never the
// plug-in / DAW / standalone app.
//
//   ChordpeggioScanner --scan <plugin file or identifier> <output.xml>
//
// Exit code 0 = scanned (the XML may list zero plug-ins), anything else = failed.
#include <JuceHeader.h>

int main (int argc, char** argv)
{
    if (argc < 4 || juce::String (argv[1]) != "--scan")
    {
        std::fprintf (stderr, "usage: ChordpeggioScanner --scan <plugin> <out.xml>\n");
        return 2;
    }
    juce::ScopedJuceInitialiser_GUI init;
    const juce::String target = juce::CharPointer_UTF8 (argv[2]);
    const juce::File out { juce::String (juce::CharPointer_UTF8 (argv[3])) };

    juce::AudioPluginFormatManager formats;
    formats.addDefaultFormats();

    juce::OwnedArray<juce::PluginDescription> found;
    for (auto* format : formats.getFormats())
        if (format->fileMightContainThisPluginType (target))
            format->findAllTypesForFile (found, target);

    juce::XmlElement xml ("CHORDPEGGIO_SCAN");
    for (auto* d : found)
        xml.addChildElement (d->createXml().release());
    return xml.writeTo (out) ? 0 : 3;
}
