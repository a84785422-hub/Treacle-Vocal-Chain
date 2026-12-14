#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Params.h"

namespace tc
{
using ValueList = std::vector<std::pair<juce::String, float>>;

struct PresetDef { juce::String name, category, description; ValueList values; std::vector<int> order; };
struct ModPreset { int module; juce::String name; ValueList values; };

const std::vector<PresetDef>& factoryPresets();
const std::vector<ModPreset>& modulePresets();
juce::StringArray presetCategories();

// ---- Dino : assistant de configuration (local, déterministe, aucun audio envoyé)
struct DinoChange { juce::String id; float oldV = 0.f, newV = 0.f; };
struct DinoResult
{
    bool ok = false;
    juce::String message;
    juce::StringArray notes;
    std::vector<DinoChange> changes;
};
DinoResult dinoBuild(const juce::String& prompt, juce::AudioProcessorValueTreeState& apvts, int lockMask);
juce::StringArray dinoSuggestions();
} // namespace tc
