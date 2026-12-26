#pragma once
#include <array>
#include <cstddef>

// Sons préfaits. Tous les réglages sont continus : passer d'un son à l'autre est un fondu, sans clic.
namespace reverie
{
struct Sound
{
    static constexpr int numPartials = 8;

    // couche analogique
    float saw = 0.45f, pulse = 0.30f, body = 0.25f;  // body = sinus
    float triangle = 0, ensemble = 0;                // ensemble = deux scies désaccordées autour de la note
    float bell = 0, bellIndex = 0;                   // modulation de fréquence, rapport 3,5
    float air = 0;                                   // souffle filtré
    float width = 0.46f, widthMotion = 0.035f;
    float cutoff = 0, damping = 1.35f;               // cutoff en octaves ; damping faible = résonance
    float fold = 0;                                  // repliement d'onde

    float analogMix = 0.55f, organMix = 0.45f;
    std::array<float, numPartials> organ { 0.10f, 1.0f, 0.48f, 0.25f, 0.18f, 0.08f, 0.06f, 0.04f }; // 0.5x 1x 2x 3x 4x 5x 6x 8x

    float swell = 0;                                 // respiration lente du volume
    float chorus = 0, chorusDepth = 2.0f;            // mélange, profondeur en ms
    float trim = 1.0f;                               // égalise le volume perçu entre les sons

    template <typename Fn> static void forEach (Sound& out, const Sound& a, const Sound& b, Fn&& f)
    {
        for (auto m : { &Sound::saw, &Sound::pulse, &Sound::body, &Sound::triangle, &Sound::ensemble, &Sound::bell,
                        &Sound::bellIndex, &Sound::air, &Sound::width, &Sound::widthMotion, &Sound::cutoff, &Sound::damping,
                        &Sound::fold, &Sound::analogMix, &Sound::organMix, &Sound::swell, &Sound::chorus,
                        &Sound::chorusDepth, &Sound::trim })
            out.*m = f (a.*m, b.*m);
        for (size_t i = 0; i < out.organ.size(); ++i) out.organ[i] = f (a.organ[i], b.organ[i]);
    }
};

struct SoundInfo { const char* name; const char* family; };

// Ordre stable (automation et projets existants) : ajouter à la fin seulement.
inline constexpr std::array<SoundInfo, 12> kSounds {{
    { "Reverie", "ORIGINE" },
    { "Velours", "ROND" },          { "Flûte de brume", "ROND" },   { "Abysses", "ROND" },
    { "Rasoir", "TRANCHANT" },      { "Néon", "TRANCHANT" },        { "Fil de fer", "TRANCHANT" },
    { "Nébuleuse", "PLANANT" },     { "Aurore", "PLANANT" },        { "Cathédrale", "PLANANT" },
    { "Carillon", "CRÉATIF" },      { "Méduse", "CRÉATIF" } }};
inline constexpr int kNumSounds = (int) kSounds.size();

inline std::array<Sound, kNumSounds> makeSounds()
{
    std::array<Sound, kNumSounds> all;
    const auto analog = [] (Sound& s, float saw, float pulse, float sine, float tri) { s.saw = saw; s.pulse = pulse; s.body = sine; s.triangle = tri; };
    const auto mix = [] (Sound& s, float a) { s.analogMix = a; s.organMix = 1.0f - a; };

    { auto& s = all[1]; analog (s, 0, 0, 0.35f, 0.65f); mix (s, 0.7f); s.cutoff = -1.3f; s.damping = 1.6f;
      s.organ = { 0.25f, 1.0f, 0.22f, 0.05f, 0.02f, 0, 0, 0 }; }
    { auto& s = all[2]; analog (s, 0, 0, 0.8f, 0.2f); mix (s, 0.75f); s.air = 0.55f; s.cutoff = -0.9f; s.damping = 0.9f;
      s.organ = { 0, 1.0f, 0.10f, 0.16f, 0, 0.03f, 0, 0 }; s.swell = 0.12f; }
    { auto& s = all[3]; analog (s, 0.25f, 0, 0.45f, 0.3f); mix (s, 0.4f); s.cutoff = -2.0f; s.damping = 1.2f;
      s.organ = { 1.0f, 0.8f, 0.12f, 0.04f, 0, 0, 0, 0 }; s.swell = 0.15f; }

    { auto& s = all[4]; analog (s, 0.55f, 0, 0, 0); s.ensemble = 0.45f; mix (s, 0.9f); s.cutoff = 1.3f; s.damping = 0.7f;
      s.organ = { 0, 1.0f, 0.7f, 0.6f, 0.5f, 0.4f, 0.35f, 0.3f }; }
    { auto& s = all[5]; analog (s, 0.1f, 0.9f, 0, 0); mix (s, 0.85f); s.width = 0.30f; s.widthMotion = 0.18f; s.cutoff = 0.8f;
      s.damping = 0.6f; s.organ = { 0.1f, 1.0f, 0, 0.6f, 0, 0.4f, 0, 0 }; s.chorus = 0.35f; s.chorusDepth = 1.2f; }
    { auto& s = all[6]; analog (s, 0.3f, 0.2f, 0.5f, 0); mix (s, 0.8f); s.fold = 0.75f; s.cutoff = 0.9f; s.damping = 0.5f;
      s.organ = { 0, 0.7f, 0.3f, 0.6f, 0.2f, 0.6f, 0.2f, 0.5f }; }

    { auto& s = all[7]; analog (s, 0.2f, 0, 0.1f, 0); s.ensemble = 0.7f; mix (s, 0.75f); s.cutoff = -0.6f; s.damping = 1.1f;
      s.organ = { 0.35f, 1.0f, 0.5f, 0.15f, 0.2f, 0, 0, 0.05f }; s.swell = 0.30f; s.chorus = 0.7f; s.chorusDepth = 3.0f; }
    { auto& s = all[8]; analog (s, 0, 0, 0.5f, 0.5f); mix (s, 0.45f); s.air = 0.30f; s.cutoff = 0.2f; s.damping = 0.8f;
      s.organ = { 0, 1.0f, 0.55f, 0.1f, 0.35f, 0, 0.12f, 0.22f }; s.swell = 0.45f; s.chorus = 0.8f; s.chorusDepth = 3.5f; }
    { auto& s = all[9]; analog (s, 0.2f, 0, 0.8f, 0); mix (s, 0.15f); s.cutoff = -0.3f;
      s.organ = { 0.8f, 1.0f, 0.9f, 0.45f, 0.65f, 0.15f, 0.3f, 0.45f }; s.chorus = 0.5f; s.chorusDepth = 1.6f; }

    { auto& s = all[10]; analog (s, 0, 0, 0.25f, 0); s.bell = 0.75f; s.bellIndex = 0.28f; mix (s, 0.8f); s.cutoff = 1.2f;
      s.organ = { 0, 1.0f, 0, 0.2f, 0.1f, 0, 0, 0.3f }; s.swell = 0.25f; s.chorus = 0.3f; s.chorusDepth = 2.0f; }
    { auto& s = all[11]; analog (s, 0, 0.35f, 0.3f, 0.35f); mix (s, 0.8f); s.width = 0.38f; s.widthMotion = 0.22f; s.fold = 0.35f;
      s.bell = 0.2f; s.bellIndex = 0.12f; s.cutoff = -0.4f; s.damping = 0.35f;
      s.organ = { 0.6f, 1.0f, 0, 0.35f, 0, 0.2f, 0, 0 }; s.swell = 0.35f; s.chorus = 0.9f; s.chorusDepth = 4.5f; }

    // égalisation mesurée en LUFS sur un accord de quatre notes
    constexpr float trims[kNumSounds] { 1.0f, 0.65f, 0.60f, 0.85f, 0.89f, 0.69f, 0.52f, 1.28f, 0.85f, 1.06f, 0.645f, 0.745f };
    for (size_t i = 0; i < all.size(); ++i) all[i].trim = trims[i];
    return all;
}
}
