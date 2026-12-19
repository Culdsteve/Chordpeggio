#pragma once
#include "PluginProcessor.h"
#include <random>

struct FactoryPreset
{
    juce::String name;
    std::function<void (ChordpeggioProcessor&)> apply;
};

const std::vector<FactoryPreset>& getFactoryPresets();
void resetToDefaults (ChordpeggioProcessor&);

/** Small die: a random preset, sound and settings for one section (Melody, Arp, Chord or Bass). */
juce::String randomizeSection (ChordpeggioProcessor&, int section, std::mt19937& rng);
/** Large die: random key, tempo and harmony, then every section's die at once. */
juce::String randomizeAll (ChordpeggioProcessor&, std::mt19937& rng);
