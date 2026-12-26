#pragma once
#include <JuceHeader.h>
#include "dsp/DroneEngine.h"

namespace reverie
{
// Identifiants stables : ne jamais les renommer (automation et projets existants).
inline juce::String sourceId (int source)
{
    return "note_" + juce::String (source / 2 + 1).paddedLeft ('0', 2) + (source % 2 ? "_micro_gain" : "_gain");
}

inline juce::String levelText (float v)
{
    return v <= 0.0f ? juce::String ("-inf dB") : juce::String (60.0f * std::log10 (v), 1) + " dB";
}

inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using P = juce::AudioParameterFloat;
    using A = juce::AudioParameterFloatAttributes;
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    for (int i = 0; i < kNumSources; ++i)
    {
        const juce::String name = juce::String (kNotes[(size_t) (i / 2)].name) + (i % 2 ? " +50" : "");
        layout.add (std::make_unique<P> (juce::ParameterID { sourceId (i), 1 }, name,
            juce::NormalisableRange<float> (0.0f, 1.0f), 0.0f,
            A().withStringFromValueFunction ([] (float v, int) { return levelText (v); })));
    }

    layout.add (std::make_unique<P> (juce::ParameterID { "master_gain", 1 }, "MASTER",
        juce::NormalisableRange<float> (-60.0f, 6.0f, 0.0f, 2.0f), 0.0f,
        A().withStringFromValueFunction ([] (float v, int) { return v <= -60.0f ? juce::String ("-inf dB") : juce::String (v, 1) + " dB"; })));

    const auto percent = [&layout] (const char* id, const char* name, float def)
    {
        layout.add (std::make_unique<P> (juce::ParameterID { id, 1 }, name,
            juce::NormalisableRange<float> (0.0f, 1.0f), def,
            A().withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; })));
    };
    percent ("space", "SPACE", 0.30f);
    percent ("warmth", "WARMTH", 0.35f);
    percent ("brightness", "BRIGHTNESS", 0.50f);
    percent ("drift", "DRIFT", 0.50f);
    return layout;
}
}
