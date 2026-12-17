#pragma once
#include <JuceHeader.h>

namespace AudioExport
{
/** Writes `buffer` to `target`. A .mp3 target is encoded with Windows Media Foundation
    (or a `lame` executable on other systems); otherwise, or if that fails, a .wav is
    written next to it. Returns the file actually written, or {} with `error` set. */
juce::File write (const juce::File& target, const juce::AudioBuffer<float>& buffer,
                  double sampleRate, juce::String& error);
}
