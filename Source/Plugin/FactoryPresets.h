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

/** v12: song arrangements: which song patterns each section plays in (and Song Patterns on). */
juce::StringArray arrangementNames();
void applyArrangement (ChordpeggioProcessor&, int index);
/** Which song patterns 1-6 a section plays in: "101111" (null = all). */
void setPlaysIn (ChordpeggioProcessor&, int section, const char* mask);
/** Every section (Record aside) gets 6 patterns (2-6 made from pattern 1 until edited). */
void giveSixPatterns (ChordpeggioProcessor&);
