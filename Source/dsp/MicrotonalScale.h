#pragma once
#include <array>
#include <cmath>
#include <string>

// Gammes, notes et intervalle microtonal.
// Les sources sont rangées par paires : [2*n] = note, [2*n+1] = variante.
// Notes 0 à 6 : première rangée ; notes 7 à 13 : seconde rangée, une octave plus haut. Aucun doublon.
namespace reverie
{
inline constexpr int    kNotesPerRow = 7;
inline constexpr int    kNumRows     = 2;
inline constexpr int    kNumNotes    = kNotesPerRow * kNumRows;
inline constexpr int    kNumSources  = 2 * kNumNotes;
inline constexpr double kMicroCents  = 50.0;
inline constexpr double kBendCents   = 200.0; // course du levier, de part et d'autre

struct Scale { const char* name; int tonic; bool minor; bool flats; }; // tonic : 0 = Do ... 11 = Si

// Ordre stable (automation et projets existants) : ajouter à la fin seulement.
inline constexpr std::array<Scale, 24> kScales {{
    { "Do mineur", 0, true, true },         { "Ré bémol mineur", 1, true, true },  { "Ré mineur", 2, true, true },
    { "Mi bémol mineur", 3, true, true },   { "Mi mineur", 4, true, false },       { "Fa mineur", 5, true, true },
    { "Sol bémol mineur", 6, true, true },  { "Sol mineur", 7, true, true },       { "La bémol mineur", 8, true, true },
    { "La mineur", 9, true, false },        { "Si bémol mineur", 10, true, true }, { "Si mineur", 11, true, false },
    { "Do majeur", 0, false, false },       { "Do dièse majeur", 1, false, false }, { "Ré majeur", 2, false, false },
    { "Ré dièse majeur", 3, false, false }, { "Mi majeur", 4, false, false },      { "Fa majeur", 5, false, true },
    { "Fa dièse majeur", 6, false, false }, { "Sol majeur", 7, false, false },     { "Sol dièse majeur", 8, false, false },
    { "La majeur", 9, false, false },       { "La dièse majeur", 10, false, false }, { "Si majeur", 11, false, false } }};

inline constexpr int kNumScales = (int) kScales.size();
inline constexpr int kDefaultScale = 2; // Ré mineur

inline constexpr int kMinOctave = -2, kMaxOctave = 3; // décalage commun aux deux rangées

inline int noteMidi (int scale, int note, int octave = 0)
{
    static constexpr int minorSteps[kNotesPerRow] { 0, 2, 3, 5, 7, 8, 10 };
    static constexpr int majorSteps[kNotesPerRow] { 0, 2, 4, 5, 7, 9, 11 };
    const auto& s = kScales[(size_t) scale];
    return 48 + 12 * octave + s.tonic + (s.minor ? minorSteps : majorSteps)[note % kNotesPerRow] + 12 * (note / kNotesPerRow);
}

inline bool isBlackKey (int midi)
{
    const int c = midi % 12;
    return c == 1 || c == 3 || c == 6 || c == 8 || c == 10;
}

// Nom de touche de piano : une altération simple, jamais de double bémol.
inline std::string noteName (int scale, int note, int octave = 0)
{
    static constexpr const char* flat[12]  { "C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B" };
    static constexpr const char* sharp[12] { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    const int m = noteMidi (scale, note, octave);
    return (kScales[(size_t) scale].flats ? flat : sharp)[m % 12] + std::to_string (m / 12 - 1);
}

inline double midiToHz (int midi) { return 440.0 * std::pow (2.0, (midi - 69.0) / 12.0); }

inline double sourceFrequency (int source, int scale = kDefaultScale, int octave = 0)
{
    const double base = midiToHz (noteMidi (scale, source / 2, octave));
    return (source % 2 == 0) ? base : base * std::pow (2.0, kMicroCents / 1200.0);
}
}
