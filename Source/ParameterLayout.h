#pragma once
#include <JuceHeader.h>
#include "dsp/DroneEngine.h"

namespace reverie
{
// Identifiants stables : ne jamais les renommer (automation et projets existants).
// Numéros 01 à 07 pour la rangée grave, 09 à 15 pour l'aiguë : 08 et 16 étaient les toniques en double de la 1.1.
inline juce::String noteId (int note)
{
    return "note_" + juce::String (8 * (note / kNotesPerRow) + note % kNotesPerRow + 1).paddedLeft ('0', 2);
}
inline juce::String bendId (int note) { return noteId (note) + "_bend"; }

inline juce::String sourceId (int source)
{
    return noteId (source / 2) + (source % 2 ? "_micro_gain" : "_gain");
}

// Le nom ne dépend pas de la gamme : FL Studio affiche « Grave 3 », l'interface affiche la note réelle.
inline juce::String sourceName (int source)
{
    const int note = source / 2;
    return juce::String (note < kNotesPerRow ? "Grave " : "Aigu ") + juce::String (note % kNotesPerRow + 1) + (source % 2 ? " +50" : "");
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

    const auto addSource = [&layout] (int i)
    {
        layout.add (std::make_unique<P> (juce::ParameterID { sourceId (i), 1 }, sourceName (i),
            juce::NormalisableRange<float> (0.0f, 1.0f), 0.0f,
            A().withStringFromValueFunction ([] (float v, int) { return levelText (v); })));
    };
    constexpr int firstRow = 2 * kNotesPerRow;
    for (int i = 0; i < firstRow; ++i) addSource (i);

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

    // Ajouts de la 1.1
    for (int i = firstRow; i < kNumSources; ++i) addSource (i);
    juce::StringArray scales, sounds;
    for (const auto& s : kScales) scales.add (juce::String::fromUTF8 (s.name));
    for (const auto& s : kSounds) sounds.add (juce::String::fromUTF8 (s.name));
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "scale", 1 }, "GAMME", scales, kDefaultScale));
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "sound", 1 }, "SON", sounds, 0));

    // Ajouts de la 1.2
    for (int n = 0; n < kNumNotes; ++n)
        layout.add (std::make_unique<P> (juce::ParameterID { bendId (n), 1 }, sourceName (2 * n) + " bend",
            juce::NormalisableRange<float> ((float) -kBendCents, (float) kBendCents), 0.0f,
            A().withStringFromValueFunction ([] (float v, int)
            {
                const int c = juce::roundToInt (v);
                return (c > 0 ? "+" : "") + juce::String (c) + " cents";
            })));

    // Ajout de la 1.3
    layout.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "octave", 1 }, "OCTAVE", kMinOctave, kMaxOctave, 0,
        juce::AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return (v > 0 ? "+" : "") + juce::String (v); })));
    return layout;
}
}
