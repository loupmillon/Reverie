#pragma once
#include <array>
#include <cmath>

// Modifier ce fichier pour changer de gamme ou ajouter des octaves.
// Les sources sont rangées par paires : [2*n] = note, [2*n+1] = variante.
namespace reverie
{
struct Note { const char* name; int midi; bool accidental; };

inline constexpr std::array<Note, 8> kNotes {{
    { "D3", 50, false }, { "E3", 52, false }, { "F3", 53, false }, { "G3", 55, false },
    { "A3", 57, false }, { "Bb3", 58, true }, { "C4", 60, false }, { "D4", 62, false } }};

inline constexpr int    kNumNotes   = static_cast<int> (kNotes.size());
inline constexpr int    kNumSources = 2 * kNumNotes;
inline constexpr double kMicroCents = 50.0;

inline double midiToHz (int midi) { return 440.0 * std::pow (2.0, (midi - 69.0) / 12.0); }

inline double sourceFrequency (int source)
{
    const double base = midiToHz (kNotes[static_cast<size_t> (source / 2)].midi);
    return (source % 2 == 0) ? base : base * std::pow (2.0, kMicroCents / 1200.0);
}
}
