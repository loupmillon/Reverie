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
    float detune = 9;                                // en cents, de part et d'autre
    float bell = 0, bellIndex = 0;                   // porteuse FM ; modulation de rapport 3,5
    float fm1 = 0, fm2 = 0, tine = 0;                // modulations de rapport 1, 2 et 14
    float air = 0;                                   // souffle filtré
    float width = 0.46f, widthMotion = 0.035f;
    float cutoff = 0, damping = 1.35f;               // cutoff en octaves ; damping faible = résonance
    float tracking = 0, filterMotion = 0;            // le filtre suit la note ; balayage lent, en octaves
    float hiss = 0, crackle = 0;                     // bruit blanc et craquements, après le filtre
    float fold = 0;                                  // repliement d'onde
    float res = 0, resRatio = 3, resMotion = 0;      // onde résonante : sinus au rapport resRatio, relancé à chaque période ; balayage en octaves
    float bloom = 0, bloomHz = 0.1f;                 // chaque note éclot et s'efface à son propre rythme

    float analogMix = 0.55f, organMix = 0.45f;
    std::array<float, numPartials> organ { 0.10f, 1.0f, 0.48f, 0.25f, 0.18f, 0.08f, 0.06f, 0.04f }; // 0.5x 1x 2x 3x 4x 5x 6x 8x

    float swell = 0;                                 // respiration lente du volume
    float chorus = 0, chorusDepth = 2.0f;            // mélange, profondeur en ms
    float wobble = 0, vibrato = 0;                   // pleurage de bande et vibrato, en cents
    float tremolo = 0, tremoloHz = 4.0f;
    float crush = 0;                                 // grain d'échantillonneur
    float formant = 0, formantA = 700, formantB = 1200; // dosage, puis deux résonances en Hz
    float formantMotion = 0;                         // les résonances se déplacent, en octaves : la voyelle change
    float phaser = 0, phaserHz = 0.2f;
    float delay = 0, delayFeedback = 0.4f;
    float reverb = 1, shimmer = 0;                   // reverb multiplie SPACE
    float trim = 1.0f;                               // égalise le volume perçu entre les sons

    template <typename Fn> static void forEach (Sound& out, const Sound& a, const Sound& b, Fn&& f)
    {
        for (auto m : { &Sound::saw, &Sound::pulse, &Sound::body, &Sound::triangle, &Sound::ensemble, &Sound::detune, &Sound::bell,
                        &Sound::fm1, &Sound::fm2, &Sound::tine, &Sound::tracking, &Sound::filterMotion, &Sound::hiss,
                        &Sound::crackle, &Sound::wobble, &Sound::vibrato, &Sound::tremolo, &Sound::tremoloHz, &Sound::crush,
                        &Sound::formant, &Sound::formantA, &Sound::formantB, &Sound::delay, &Sound::delayFeedback,
                        &Sound::reverb, &Sound::shimmer, &Sound::res, &Sound::resRatio, &Sound::resMotion, &Sound::bloom,
                        &Sound::bloomHz, &Sound::formantMotion, &Sound::phaser, &Sound::phaserHz,
                        &Sound::bellIndex, &Sound::air, &Sound::width, &Sound::widthMotion, &Sound::cutoff, &Sound::damping,
                        &Sound::fold, &Sound::analogMix, &Sound::organMix, &Sound::swell, &Sound::chorus,
                        &Sound::chorusDepth, &Sound::trim })
            out.*m = f (a.*m, b.*m);
        for (size_t i = 0; i < out.organ.size(); ++i) out.organ[i] = f (a.organ[i], b.organ[i]);
    }
};

struct SoundInfo { const char* name; const char* family; };

// Ordre stable (automation et projets existants) : ajouter à la fin seulement.
inline constexpr std::array<SoundInfo, 71> kSounds {{
    { "Reverie", "ORIGINE" },
    { "Velours", "ROND" },          { "Flûte de brume", "ROND" },   { "Abysses", "ROND" },
    { "Rasoir", "TRANCHANT" },      { "Néon", "TRANCHANT" },        { "Fil de fer", "TRANCHANT" },
    { "Nébuleuse", "PLANANT" },     { "Aurore", "PLANANT" },        { "Cathédrale", "PLANANT" },
    { "Carillon", "CRÉATIF" },      { "Méduse", "CRÉATIF" },
    // 1.3
    { "Tine fanée", "KEYS" },       { "Piano de verre", "KEYS" },   { "Anche cassette", "KEYS" },
    { "Orgue 88", "KEYS" },         { "Feutre", "KEYS" },           { "Clavier opale", "KEYS" },
    { "Lames de nuit", "KEYS" },    { "Célesta poussière", "KEYS" },
    { "Lead solaire", "LEAD" },     { "Ruban", "LEAD" },            { "Onde de minuit", "LEAD" },
    { "Cuivre lent", "LEAD" },      { "Hautbois perdu", "LEAD" },   { "Lead horizon", "LEAD" },
    { "Chorus d'hiver", "ANALOGIQUE" }, { "Cordes fatiguées", "ANALOGIQUE" }, { "Cire chaude", "ANALOGIQUE" },
    { "Velours rouge", "ANALOGIQUE" },  { "Braise", "ANALOGIQUE" },           { "Polysynthé 82", "ANALOGIQUE" },
    { "Poussière", "TEXTURE" },     { "Souffle", "TEXTURE" },       { "Cassette", "TEXTURE" },
    { "Circuit plié", "TEXTURE" },  { "Essaim", "TEXTURE" },        { "Voix de synthèse", "TEXTURE" },
    { "Boréal", "PLANANT" },        { "Glacier", "PLANANT" },       { "Océan lent", "PLANANT" },
    { "Constellation", "PLANANT" },
    { "Clavier de cire", "KEYS" }, { "Piano sous la neige", "KEYS" }, { "Tine liquide", "KEYS" },
    { "Orgue de poche", "KEYS" }, { "Fil d'or", "LEAD" }, { "Chant profond", "LEAD" },
    { "Sirène douce", "LEAD" }, { "Comète", "LEAD" }, { "Phase ambrée", "ANALOGIQUE" },
    { "Lampes tièdes", "ANALOGIQUE" }, { "Cordes 76", "ANALOGIQUE" }, { "Sous-bois", "ANALOGIQUE" },
    { "Marée", "PLANANT" }, { "Lucioles", "PLANANT" }, { "Aube polaire", "PLANANT" },
    { "Grande nef", "PLANANT" }, { "Galet", "ROND" }, { "Bulle", "ROND" },
    { "Ouate", "ROND" }, { "Givre", "TRANCHANT" }, { "Lame de phase", "TRANCHANT" },
    { "Éclat", "TRANCHANT" }, { "Vinyle sous la pluie", "TEXTURE" }, { "Moteur lent", "TEXTURE" },
    { "Radio lointaine", "TEXTURE" }, { "Bouche d'ombre", "CRÉATIF" }, { "Balancier", "CRÉATIF" },
    { "Cristal liquide", "CRÉATIF" }, { "Horloges", "CRÉATIF" } }};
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

    const auto fx = [] (Sound& s, float chorus, float depth, float delay, float feedback, float reverb, float shimmer)
    {
        s.chorus = chorus; s.chorusDepth = depth; s.delay = delay; s.delayFeedback = feedback; s.reverb = reverb; s.shimmer = shimmer;
    };

    // KEYS : le corps tenu d'un clavier, jamais l'attaque
    { auto& s = all[12]; analog (s, 0, 0, 0.35f, 0.15f); mix (s, 0.85f); s.bell = 0.7f; s.fm1 = 0.10f; s.tine = 0.014f; s.cutoff = -0.5f;
      s.organ = { 0, 1.0f, 0.18f, 0.06f, 0, 0, 0, 0 }; s.hiss = 0.006f; s.wobble = 5; s.tremolo = 0.45f; s.tremoloHz = 3.2f; fx (s, 0.25f, 1.5f, 0, 0.4f, 1.2f, 0); }
    { auto& s = all[13]; analog (s, 0, 0, 0.2f, 0); mix (s, 0.9f); s.bell = 0.9f; s.fm1 = 0.13f; s.tine = 0.045f; s.cutoff = 1.2f;
      s.organ = { 0, 1.0f, 0.3f, 0, 0.12f, 0, 0, 0.05f }; fx (s, 0.65f, 1.8f, 0, 0.4f, 1.5f, 0); }
    { auto& s = all[14]; analog (s, 0, 0.30f, 0.3f, 0); mix (s, 0.85f); s.width = 0.5f; s.bell = 0.5f; s.fm2 = 0.17f; s.cutoff = -0.9f; s.damping = 1.0f;
      s.organ = { 0, 1.0f, 0, 0.35f, 0, 0.12f, 0, 0 }; s.hiss = 0.012f; s.crackle = 0.30f; s.crush = 0.35f; s.wobble = 9; s.tremolo = 0.6f; s.tremoloHz = 5.4f; }
    { auto& s = all[15]; analog (s, 0, 0, 1.0f, 0); mix (s, 0.25f); s.fm1 = 0.05f; s.bell = 0.3f; s.organ = { 0.45f, 1.0f, 0.8f, 0.75f, 0.1f, 0, 0.35f, 0.25f };
      s.crush = 0.25f; fx (s, 0.3f, 1.0f, 0.12f, 0.3f, 1.2f, 0); }
    { auto& s = all[16]; analog (s, 0, 0, 0.4f, 0.6f); mix (s, 0.8f); s.cutoff = -1.9f; s.damping = 1.7f; s.organ = { 0.12f, 1.0f, 0.35f, 0.10f, 0.04f, 0, 0, 0 };
      s.hiss = 0.018f; s.crackle = 0.12f; s.wobble = 7; fx (s, 0.15f, 1.5f, 0.12f, 0.3f, 1.6f, 0); }
    { auto& s = all[17]; analog (s, 0, 0, 0.1f, 0.2f); mix (s, 0.85f); s.bell = 0.8f; s.fm1 = 0.07f; s.fm2 = 0.13f; s.fold = 0.35f; s.cutoff = 0.3f; s.filterMotion = 0.6f;
      s.organ = { 0.2f, 1.0f, 0.1f, 0.25f, 0, 0.1f, 0, 0 }; s.hiss = 0.008f; fx (s, 0.5f, 2.4f, 0.15f, 0.35f, 1.4f, 0); }
    { auto& s = all[18]; analog (s, 0, 0, 1.0f, 0); mix (s, 0.55f); s.organ = { 0, 1.0f, 0, 0, 0.55f, 0, 0, 0.12f }; s.cutoff = -0.5f;
      s.tremolo = 0.75f; s.tremoloHz = 4.6f; s.wobble = 3; fx (s, 0, 2.0f, 0.2f, 0.35f, 2.0f, 0); }
    { auto& s = all[19]; analog (s, 0, 0, 0.6f, 0); mix (s, 0.45f); s.bell = 0.5f; s.bellIndex = 0.08f; s.organ = { 0, 0.7f, 0.15f, 0, 0.8f, 0, 0, 0.55f };
      s.crackle = 0.35f; s.hiss = 0.010f; s.wobble = 6; s.crush = 0.2f; fx (s, 0.2f, 1.5f, 0.3f, 0.45f, 1.8f, 0.15f); }

    // LEAD : longues notes
    { auto& s = all[20]; analog (s, 0.55f, 0.15f, 0, 0); s.ensemble = 0.5f; s.detune = 7; mix (s, 0.92f); s.cutoff = 0.4f; s.damping = 0.45f; s.tracking = 0.4f; s.filterMotion = 0.7f;
      s.vibrato = 4; fx (s, 0.35f, 1.8f, 0.35f, 0.5f, 1.6f, 0); }
    { auto& s = all[21]; analog (s, 0, 0.1f, 0.2f, 0.8f); mix (s, 0.95f); s.cutoff = -0.7f; s.tracking = 0.5f; s.damping = 0.8f; s.wobble = 12; s.hiss = 0.012f; s.fold = 0.15f;
      fx (s, 0.2f, 1.5f, 0.45f, 0.55f, 1.5f, 0); }
    { auto& s = all[22]; analog (s, 0, 0, 1.0f, 0.1f); mix (s, 0.9f); s.cutoff = -0.6f; s.tracking = 0.6f; s.vibrato = 14; s.air = 0.05f; s.swell = 0.2f;
      fx (s, 0, 2.0f, 0.25f, 0.45f, 2.4f, 0.1f); }
    { auto& s = all[23]; analog (s, 0.5f, 0, 0, 0); s.ensemble = 0.25f; s.bell = 0.4f; s.fm1 = 0.22f; mix (s, 0.92f); s.cutoff = -0.8f; s.damping = 0.9f; s.tracking = 0.3f; s.filterMotion = 1.1f;
      s.swell = 0.25f; s.vibrato = 5; fx (s, 0.3f, 1.5f, 0.15f, 0.4f, 1.5f, 0); }
    { auto& s = all[24]; analog (s, 0, 1.0f, 0, 0); mix (s, 0.95f); s.width = 0.14f; s.widthMotion = 0.05f; s.cutoff = 0.2f; s.formant = 0.55f; s.formantA = 1050; s.formantB = 2700;
      s.vibrato = 8; s.air = 0.06f; fx (s, 0, 2.0f, 0.25f, 0.45f, 2.0f, 0); }
    { auto& s = all[25]; analog (s, 0.3f, 0, 0.2f, 0); s.ensemble = 0.8f; s.detune = 13; mix (s, 0.9f); s.cutoff = 0.7f; s.filterMotion = 0.8f; s.swell = 0.2f;
      fx (s, 0.5f, 2.5f, 0.4f, 0.55f, 2.2f, 0.35f); }

    // ANALOGIQUE : chaud, large
    { auto& s = all[26]; analog (s, 0.35f, 0.6f, 0.1f, 0); mix (s, 0.85f); s.width = 0.4f; s.widthMotion = 0.15f; s.cutoff = -0.5f; s.damping = 1.0f; s.filterMotion = 0.4f;
      s.organ = { 0.9f, 1.0f, 0, 0, 0, 0, 0, 0 }; s.hiss = 0.008f; fx (s, 1.0f, 2.6f, 0, 0.4f, 1.3f, 0); }
    { auto& s = all[27]; analog (s, 0.2f, 0, 0, 0); s.ensemble = 0.85f; s.detune = 15; mix (s, 0.92f); s.cutoff = 0.1f; s.formant = 0.3f; s.formantA = 480; s.formantB = 1600; s.wobble = 8;
      s.hiss = 0.010f; s.swell = 0.2f; fx (s, 0.8f, 3.2f, 0, 0.4f, 1.7f, 0); }
    { auto& s = all[28]; analog (s, 0.7f, 0.2f, 0, 0.2f); mix (s, 0.75f); s.cutoff = -1.7f; s.damping = 0.6f; s.tracking = 0.4f; s.filterMotion = 0.5f; s.fold = 0.2f;
      s.organ = { 1.0f, 0.8f, 0, 0, 0, 0, 0, 0 }; s.wobble = 3; }
    { auto& s = all[29]; analog (s, 0, 1.0f, 0, 0); mix (s, 0.85f); s.width = 0.35f; s.widthMotion = 0.28f; s.cutoff = -1.1f; s.damping = 0.45f; s.filterMotion = 0.9f;
      s.organ = { 0.3f, 1.0f, 0.2f, 0, 0, 0, 0, 0 }; fx (s, 0.4f, 2.0f, 0.12f, 0.35f, 1.4f, 0); }
    { auto& s = all[30]; analog (s, 0.8f, 0, 0, 0.2f); s.ensemble = 0.2f; mix (s, 0.85f); s.fold = 0.55f; s.cutoff = -1.0f; s.damping = 0.7f; s.air = 0.25f; s.filterMotion = 0.6f;
      s.organ = { 0.5f, 1.0f, 0.2f, 0.1f, 0, 0, 0, 0 }; s.crackle = 0.15f; fx (s, 0.2f, 1.5f, 0, 0.4f, 1.3f, 0); }
    { auto& s = all[31]; analog (s, 0.5f, 0.35f, 0, 0); s.ensemble = 0.45f; s.detune = 11; mix (s, 0.8f); s.cutoff = 0.5f; s.damping = 1.1f;
      s.organ = { 0.4f, 1.0f, 0.6f, 0, 0.2f, 0, 0, 0 }; fx (s, 0.55f, 2.2f, 0.18f, 0.4f, 1.5f, 0); }

    // TEXTURE : souffle, craquements, grain
    { auto& s = all[32]; analog (s, 0, 0, 0.3f, 0.6f); mix (s, 0.75f); s.air = 0.6f; s.cutoff = -1.2f; s.crackle = 0.8f; s.hiss = 0.020f; s.wobble = 8;
      s.organ = { 0.2f, 1.0f, 0.2f, 0, 0.1f, 0, 0, 0 }; fx (s, 0.2f, 2.0f, 0.35f, 0.5f, 1.8f, 0); }
    { auto& s = all[33]; analog (s, 0, 0, 0.10f, 0); s.air = 0.8f; mix (s, 0.97f); s.cutoff = -3.45f; s.tracking = 1; s.damping = 0.05f; s.swell = 0.35f;
      fx (s, 0.3f, 3.0f, 0.2f, 0.45f, 2.3f, 0); }
    { auto& s = all[34]; analog (s, 0.4f, 0.1f, 0, 0.5f); mix (s, 0.8f); s.cutoff = -0.9f; s.crush = 0.7f; s.wobble = 18; s.hiss = 0.030f; s.crackle = 0.2f;
      fx (s, 0.25f, 1.2f, 0.12f, 0.3f, 1.1f, 0); }
    { auto& s = all[35]; analog (s, 0, 0.15f, 0.4f, 0.4f); s.bell = 0.5f; s.fm2 = 0.12f; s.bellIndex = 0.10f; mix (s, 0.95f); s.fold = 0.95f; s.cutoff = 0.2f; s.damping = 0.3f; s.filterMotion = 1.4f;
      s.crush = 0.3f; fx (s, 0.2f, 2.0f, 0.2f, 0.45f, 1.3f, 0); }
    { auto& s = all[36]; analog (s, 0.2f, 0, 0, 0); s.ensemble = 1.0f; s.detune = 28; mix (s, 0.97f); s.cutoff = 0.3f; s.damping = 0.6f; s.filterMotion = 1.0f; s.formant = 0.35f; s.formantA = 900; s.formantB = 2200;
      s.air = 0.12f; s.swell = 0.4f; fx (s, 0.6f, 4.0f, 0.2f, 0.45f, 1.6f, 0); }
    { auto& s = all[37]; analog (s, 0.7f, 0.2f, 0, 0); s.ensemble = 0.3f; mix (s, 0.92f); s.cutoff = 0.6f; s.formant = 0.85f; s.formantA = 640; s.formantB = 1150; s.vibrato = 6; s.air = 0.10f; s.swell = 0.25f;
      fx (s, 0.7f, 2.5f, 0.12f, 0.4f, 1.8f, 0); }

    // PLANANT : grands espaces
    { auto& s = all[38]; analog (s, 0.15f, 0, 0.4f, 0.4f); s.ensemble = 0.25f; mix (s, 0.65f); s.cutoff = -0.6f; s.organ = { 0.2f, 1.0f, 0.5f, 0.1f, 0.25f, 0, 0, 0.1f }; s.swell = 0.35f;
      fx (s, 0.6f, 3.0f, 0.15f, 0.45f, 2.8f, 0.5f); }
    { auto& s = all[39]; analog (s, 0, 0, 0.4f, 0); s.bell = 0.6f; s.bellIndex = 0.16f; s.tine = 0.02f; mix (s, 0.75f); s.cutoff = 0.9f; s.organ = { 0, 1.0f, 0, 0.3f, 0.2f, 0, 0, 0.3f }; s.swell = 0.45f;
      fx (s, 0.4f, 2.5f, 0.3f, 0.5f, 2.6f, 0.4f); }
    { auto& s = all[40]; analog (s, 0.1f, 0, 0.3f, 0.4f); s.air = 0.75f; mix (s, 0.8f); s.cutoff = -1.0f; s.damping = 0.8f; s.filterMotion = 1.6f; s.swell = 0.6f; s.organ = { 0.6f, 1.0f, 0.2f, 0, 0, 0, 0, 0 };
      fx (s, 0.5f, 4.0f, 0, 0.4f, 2.4f, 0.15f); }
    { auto& s = all[41]; analog (s, 0, 0, 0.7f, 0.1f); mix (s, 0.35f); s.organ = { 0.5f, 1.0f, 0.9f, 0, 0.8f, 0, 0, 0.6f }; s.tremolo = 0.4f; s.tremoloHz = 0.6f; s.swell = 0.55f; s.vibrato = 2;
      fx (s, 0.4f, 3.0f, 0.45f, 0.6f, 2.5f, 0.4f); }

    // 1.4 : onde résonante, éclosion, phaser et voyelles mouvantes
    const auto resonant = [] (Sound& s, float level, float ratio, float motion) { s.res = level; s.resRatio = ratio; s.resMotion = motion; };
    const auto blooming = [] (Sound& s, float depth, float hz) { s.bloom = depth; s.bloomHz = hz; };
    const auto phased = [] (Sound& s, float amount, float hz) { s.phaser = amount; s.phaserHz = hz; };
    const auto vowel = [] (Sound& s, float amount, float a, float b, float motion) { s.formant = amount; s.formantA = a; s.formantB = b; s.formantMotion = motion; };

    { auto& s = all[42]; analog (s, 0, 0.35f, 0.3f, 0); mix (s, 0.9f); s.width = 0.22f; resonant (s, 0.55f, 3.0f, 0.3f); s.cutoff = -0.8f; s.tracking = 0.3f;
      s.organ = { 0, 1.0f, 0.2f, 0.1f, 0, 0, 0, 0 }; s.hiss = 0.006f; phased (s, 0.7f, 0.35f); fx (s, 0, 2.0f, 0.08f, 0.3f, 1.2f, 0); }
    { auto& s = all[43]; analog (s, 0, 0, 0.55f, 0.35f); mix (s, 0.75f); s.bell = 0.25f; s.fm1 = 0.05f; s.tine = 0.01f; s.cutoff = -1.2f; s.damping = 1.6f;
      s.organ = { 0, 1.0f, 0.25f, 0, 0.12f, 0, 0, 0 }; s.hiss = 0.022f; s.wobble = 6; blooming (s, 0.35f, 0.16f); fx (s, 0.2f, 2.0f, 0.15f, 0.4f, 2.4f, 0.25f); }
    { auto& s = all[44]; analog (s, 0, 0, 0.25f, 0); mix (s, 0.92f); s.bell = 0.85f; s.fm1 = 0.15f; s.tine = 0.02f; s.cutoff = 0.4f; phased (s, 0.9f, 0.22f);
      s.organ = { 0, 1.0f, 0.2f, 0, 0, 0, 0, 0 }; s.tremolo = 0.25f; s.tremoloHz = 2.4f; fx (s, 0.15f, 1.6f, 0.12f, 0.35f, 1.5f, 0); }
    { auto& s = all[45]; analog (s, 0, 0.4f, 0, 0.2f); mix (s, 0.55f); s.width = 0.5f; resonant (s, 0.25f, 4.0f, 0); s.cutoff = -0.3f; s.crush = 0.55f;
      s.organ = { 0, 1.0f, 0.5f, 0.35f, 0.3f, 0, 0, 0.15f }; s.vibrato = 7; s.hiss = 0.010f; s.wobble = 4; fx (s, 0.35f, 1.0f, 0, 0.3f, 1.0f, 0); }

    { auto& s = all[46]; analog (s, 0.15f, 0, 0.35f, 0); mix (s, 0.95f); resonant (s, 0.75f, 4.5f, 0.9f); s.cutoff = 0.6f; s.tracking = 0.4f; s.vibrato = 5;
      fx (s, 0.25f, 1.6f, 0.4f, 0.55f, 1.8f, 0); }
    { auto& s = all[47]; analog (s, 0.25f, 0, 0.7f, 0.1f); mix (s, 0.95f); s.cutoff = -0.2f; s.tracking = 0.4f; vowel (s, 0.7f, 420, 950, 0.8f); s.vibrato = 10; s.wobble = 10; s.swell = 0.3f;
      fx (s, 0.2f, 2.5f, 0.35f, 0.55f, 2.8f, 0.1f); }
    { auto& s = all[48]; analog (s, 0, 0, 0.9f, 0.15f); mix (s, 0.9f); resonant (s, 0.20f, 2.0f, 0.4f); s.cutoff = 0; s.tracking = 0.7f; s.vibrato = 18; s.air = 0.08f; blooming (s, 0.4f, 0.12f);
      s.organ = { 0, 1.0f, 0.15f, 0, 0, 0, 0, 0 }; fx (s, 0.3f, 2.0f, 0.3f, 0.5f, 2.4f, 0.15f); }
    { auto& s = all[49]; analog (s, 0.2f, 0, 0, 0); s.ensemble = 0.7f; s.detune = 10; mix (s, 0.95f); resonant (s, 0.35f, 6.0f, 1.0f); s.cutoff = 0.9f; s.damping = 0.8f; s.filterMotion = 0.9f;
      phased (s, 0.4f, 0.08f); fx (s, 0.35f, 2.2f, 0.45f, 0.6f, 2.2f, 0.4f); }

    { auto& s = all[50]; analog (s, 0.5f, 0.2f, 0, 0); s.ensemble = 0.45f; s.detune = 8; mix (s, 0.88f); s.cutoff = -0.2f; s.damping = 0.8f; phased (s, 1.0f, 0.11f); s.filterMotion = 0.4f;
      s.organ = { 0.6f, 1.0f, 0, 0, 0, 0, 0, 0 }; s.hiss = 0.006f; fx (s, 0.3f, 2.4f, 0, 0.4f, 1.4f, 0); }
    { auto& s = all[51]; analog (s, 0.3f, 0, 0.2f, 0.5f); mix (s, 0.7f); s.fold = 0.4f; s.cutoff = -1.3f; s.damping = 0.9f; s.organ = { 0.8f, 1.0f, 0.3f, 0.15f, 0, 0, 0, 0 };
      s.hiss = 0.012f; s.crackle = 0.06f; s.wobble = 4; blooming (s, 0.2f, 0.3f); fx (s, 0.25f, 1.8f, 0, 0.4f, 1.2f, 0); }
    { auto& s = all[52]; analog (s, 0.4f, 0, 0, 0); s.ensemble = 0.9f; s.detune = 12; mix (s, 0.75f); s.cutoff = 0.6f; s.damping = 1.2f; s.organ = { 0, 0.5f, 1.0f, 0, 0.6f, 0, 0, 0 };
      phased (s, 0.65f, 0.16f); s.wobble = 4; s.hiss = 0.010f; fx (s, 0.9f, 2.8f, 0, 0.4f, 1.6f, 0); }
    { auto& s = all[53]; analog (s, 0.4f, 0.4f, 0.2f, 0); mix (s, 0.7f); s.width = 0.42f; s.widthMotion = 0.12f; s.cutoff = -1.8f; s.damping = 0.4f; s.filterMotion = 1.2f; s.tracking = 0.3f;
      s.organ = { 1.0f, 0.9f, 0.1f, 0, 0, 0, 0, 0 }; s.air = 0.3f; s.crackle = 0.10f; blooming (s, 0.25f, 0.09f); fx (s, 0.3f, 3.0f, 0.1f, 0.35f, 1.5f, 0); }

    { auto& s = all[54]; analog (s, 0.2f, 0, 0.3f, 0.3f); s.ensemble = 0.35f; s.detune = 11; mix (s, 0.7f); s.cutoff = -0.5f; s.air = 0.35f; s.filterMotion = 0.8f; blooming (s, 0.9f, 0.07f);
      s.organ = { 0.5f, 1.0f, 0.4f, 0, 0.15f, 0, 0, 0 }; fx (s, 0.6f, 3.5f, 0.15f, 0.45f, 2.6f, 0.2f); }
    { auto& s = all[55]; analog (s, 0, 0, 0.45f, 0); s.bell = 0.6f; s.bellIndex = 0.10f; s.tine = 0.012f; mix (s, 0.7f); s.cutoff = 0.8f; blooming (s, 0.9f, 0.23f);
      s.organ = { 0, 1.0f, 0.2f, 0, 0.5f, 0, 0, 0.3f }; fx (s, 0.3f, 2.4f, 0.5f, 0.6f, 2.6f, 0.35f); }
    { auto& s = all[56]; analog (s, 0, 0, 0.4f, 0.3f); s.ensemble = 0.2f; mix (s, 0.55f); s.air = 0.4f; s.cutoff = 0.1f; s.damping = 0.7f; vowel (s, 0.35f, 700, 2400, 0.6f);
      s.organ = { 0, 1.0f, 0.7f, 0.2f, 0.4f, 0, 0.15f, 0.3f }; s.swell = 0.4f; blooming (s, 0.4f, 0.05f); fx (s, 0.7f, 3.4f, 0.1f, 0.45f, 2.8f, 0.45f); }
    { auto& s = all[57]; analog (s, 0.3f, 0, 0.4f, 0); mix (s, 0.35f); s.cutoff = -0.8f; s.organ = { 1.0f, 1.0f, 0.5f, 0.6f, 0.4f, 0.1f, 0.4f, 0.2f }; phased (s, 0.35f, 0.05f); blooming (s, 0.3f, 0.06f);
      fx (s, 0.4f, 2.6f, 0, 0.4f, 3.0f, 0.2f); }

    { auto& s = all[58]; analog (s, 0, 0, 0.8f, 0.4f); mix (s, 0.85f); s.cutoff = -1.0f; s.damping = 1.6f; s.bell = 0.2f; s.fm1 = 0.06f; s.organ = { 0.35f, 1.0f, 0.08f, 0, 0, 0, 0, 0 };
      blooming (s, 0.2f, 0.2f); fx (s, 0.15f, 1.6f, 0.08f, 0.3f, 1.4f, 0); }
    { auto& s = all[59]; analog (s, 0, 0, 0.7f, 0); mix (s, 0.92f); resonant (s, 0.45f, 2.2f, 0.8f); s.cutoff = -0.6f; s.damping = 1.2f; blooming (s, 0.55f, 0.35f);
      s.organ = { 0.2f, 1.0f, 0, 0, 0, 0, 0, 0 }; fx (s, 0.35f, 2.8f, 0.25f, 0.45f, 1.8f, 0); }
    { auto& s = all[60]; analog (s, 0.1f, 0, 0.4f, 0.6f); mix (s, 0.8f); s.cutoff = -1.6f; s.damping = 1.5f; s.air = 0.7f; s.organ = { 0.3f, 1.0f, 0.15f, 0, 0, 0, 0, 0 }; s.swell = 0.2f; s.wobble = 5;
      fx (s, 0.8f, 3.2f, 0, 0.4f, 1.8f, 0); }

    { auto& s = all[61]; analog (s, 0.15f, 0, 0.3f, 0); mix (s, 0.92f); resonant (s, 0.6f, 9.0f, 0.5f); s.cutoff = 1.6f; s.organ = { 0, 1.0f, 0.2f, 0.2f, 0, 0.2f, 0, 0.4f }; s.air = 0.10f;
      fx (s, 0.45f, 1.8f, 0.2f, 0.45f, 1.8f, 0.15f); }
    { auto& s = all[62]; analog (s, 0.2f, 0.9f, 0, 0); mix (s, 0.95f); s.width = 0.25f; s.widthMotion = 0.15f; s.cutoff = 1.1f; s.damping = 0.7f; phased (s, 1.0f, 0.27f); fx (s, 0, 1.5f, 0.15f, 0.4f, 1.2f, 0); }
    { auto& s = all[63]; analog (s, 0.35f, 0, 0, 0); s.ensemble = 0.3f; mix (s, 0.9f); resonant (s, 0.5f, 5.0f, 1.2f); s.fold = 0.35f; s.cutoff = 1.0f; s.damping = 0.6f; s.organ = { 0.2f, 1.0f, 0.3f, 0.5f, 0, 0.4f, 0, 0 };
      fx (s, 0.25f, 1.4f, 0.12f, 0.35f, 1.2f, 0); }

    { auto& s = all[64]; analog (s, 0, 0, 0.4f, 0.4f); s.ensemble = 0.15f; mix (s, 0.75f); s.cutoff = -1.0f; s.crackle = 0.9f; s.hiss = 0.045f; s.wobble = 14; blooming (s, 0.6f, 0.11f); s.crush = 0.3f;
      s.organ = { 0.2f, 1.0f, 0.3f, 0, 0.15f, 0, 0, 0 }; fx (s, 0.3f, 2.0f, 0.2f, 0.45f, 2.0f, 0); }
    { auto& s = all[65]; analog (s, 0.6f, 0, 0.2f, 0); mix (s, 0.85f); s.cutoff = -1.2f; s.damping = 0.5f; s.fold = 0.5f; s.air = 0.35f; s.tremolo = 0.5f; s.tremoloHz = 7.5f; blooming (s, 0.7f, 1.6f);
      s.organ = { 1.0f, 0.7f, 0, 0.2f, 0, 0, 0, 0 }; phased (s, 0.5f, 0.06f); fx (s, 0, 2.0f, 0.15f, 0.4f, 1.4f, 0); }
    { auto& s = all[66]; analog (s, 0.5f, 0.3f, 0, 0); mix (s, 0.75f); s.cutoff = 0.4f; s.crush = 0.85f; vowel (s, 0.95f, 850, 1700, 0.35f); s.hiss = 0.050f; s.crackle = 0.25f; s.wobble = 16;
      s.organ = { 0, 1.0f, 0.4f, 0.3f, 0.2f, 0, 0, 0 }; fx (s, 0.15f, 1.5f, 0.25f, 0.45f, 1.7f, 0); }

    { auto& s = all[67]; analog (s, 0.8f, 0.2f, 0, 0); mix (s, 0.95f); s.cutoff = 0.7f; vowel (s, 1.0f, 520, 1300, 1.3f); s.vibrato = 4; s.swell = 0.2f; fx (s, 0.45f, 2.4f, 0.15f, 0.45f, 1.8f, 0); }
    { auto& s = all[68]; analog (s, 0.3f, 0, 0.2f, 0.4f); mix (s, 0.85f); s.cutoff = -0.4f; s.tracking = 0.3f; blooming (s, 1.0f, 0.9f); s.organ = { 0.3f, 1.0f, 0.3f, 0, 0, 0, 0, 0 };
      fx (s, 0.3f, 2.2f, 0.35f, 0.5f, 1.8f, 0); }
    { auto& s = all[69]; analog (s, 0, 0, 0.3f, 0); mix (s, 0.92f); resonant (s, 0.55f, 5.5f, 1.4f); s.bell = 0.35f; s.bellIndex = 0.12f; s.cutoff = 0.9f; phased (s, 0.8f, 0.13f); s.swell = 0.25f;
      s.organ = { 0, 1.0f, 0, 0, 0.2f, 0, 0, 0.3f }; fx (s, 0.4f, 2.6f, 0.3f, 0.5f, 2.0f, 0.25f); }
    { auto& s = all[70]; analog (s, 0, 0, 0.3f, 0.2f); s.bell = 0.6f; s.bellIndex = 0.18f; s.fm1 = 0.05f; mix (s, 0.88f); s.cutoff = 0.5f; blooming (s, 1.0f, 0.55f); s.crackle = 0.15f; s.wobble = 4;
      s.organ = { 0, 1.0f, 0, 0.15f, 0.2f, 0, 0, 0.2f }; fx (s, 0.15f, 2.0f, 0.5f, 0.55f, 1.8f, 0); }

    // égalisation mesurée en LUFS sur un accord de quatre notes
    constexpr float trims[kNumSounds] { 1.0f, 0.65f, 0.60f, 0.85f, 0.89f, 0.69f, 0.52f, 1.28f, 0.85f, 1.06f, 0.645f, 0.745f,
                                             0.847f, 0.774f, 0.657f, 0.847f, 0.796f, 0.827f, 0.903f, 0.762f,
                                             1.003f, 0.643f, 0.707f, 1.616f, 1.106f, 0.739f, 0.851f, 1.018f,
                                             0.943f, 0.619f, 0.838f, 1.317f, 0.794f, 0.705f, 1.326f, 0.561f,
                                             0.878f, 1.294f, 0.60f, 0.57f, 1.066f, 0.807f, 1.070f, 0.878f,
                                             1.163f, 0.821f, 0.887f, 1.35f, 0.84f, 0.876f, 1.75f, 0.898f,
                                             1.337f, 1.212f, 1.35f, 0.844f, 1.205f, 1.75f, 0.724f, 1.213f,
                                             0.865f, 1.05f, 0.892f, 0.723f, 0.95f, 1.75f, 2.40f, 1.079f,
                                             1.80f, 1.119f, 0.927f };
    for (size_t i = 0; i < all.size(); ++i) all[i].trim = trims[i];
    return all;
}
}
