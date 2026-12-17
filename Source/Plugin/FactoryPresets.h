#pragma once
#include "PluginProcessor.h"

struct FactoryPreset
{
    juce::String name;
    std::function<void (ChordpeggioProcessor&)> apply;
};

const std::vector<FactoryPreset>& getFactoryPresets();
void resetToDefaults (ChordpeggioProcessor&);
