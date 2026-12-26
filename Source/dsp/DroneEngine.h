#pragma once
#include <array>
#include "Chorus.h"
#include "Decimator.h"
#include "DroneVoice.h"
#include "MicrotonalScale.h"
#include "OutputProtection.h"
#include "StereoReverb.h"

namespace reverie
{
struct EngineParams
{
    std::array<float, kNumSources> level {};   // positions 0..1
    std::array<float, kNumNotes> bend {};      // cents, pour la note seule (pas sa variante)
    float masterDb = 0, space = 0.3f, warmth = 0.35f, brightness = 0.5f, drift = 0.5f;
    int scale = kDefaultScale, sound = 0;
};

// Courbe cubique : précision aux faibles volumes, silence exact à 0.
inline float levelToGain (float v) noexcept { return v <= 0.0f ? 0.0f : v >= 1.0f ? 1.0f : v * v * v; }

class DroneEngine
{
public:
    static constexpr float headroom = 0.2f;

    void prepare (double sampleRate, const EngineParams& p)
    {
        sr = sampleRate;
        factor = sr < 80000.0 ? 2 : 1;
        scale = std::clamp (p.scale, 0, kNumScales - 1);
        targetSound = std::clamp (p.sound, 0, kNumSounds - 1);
        sound = fromSound = sounds[(size_t) targetSound]; morphLeft = 0; morphCounter = 0;
        morphLength = std::max (1, (int) (morphSeconds * sr / morphInterval));
        for (int i = 0; i < kNumSources; ++i)
        {
            voices[(size_t) i].prepare (sr * factor, sr, sourceFrequency (i, scale), 16 * (i / (2 * kNotesPerRow)) + i % (2 * kNotesPerRow),
                                        bendOf (p, i));
            const int note = (i / 2) % kNotesPerRow;
            const float pan = 0.22f * (((note + i / (2 * kNotesPerRow)) & 1) ? 1.0f : -1.0f)
                              * (0.4f + 0.6f * (float) note / 7.0f);
            const double angle = (pan + 1.0) * kPi / 4.0;
            panL[(size_t) i] = (float) (std::cos (angle) * std::sqrt (2.0));
            panR[(size_t) i] = (float) (std::sin (angle) * std::sqrt (2.0));
        }
        decL.reset(); decR.reset(); chorus.prepare (sr); reverb.prepare (sr); limiter.prepare (sr);
        for (auto* r : { &master, &space, &warmth, &brightness, &drift }) r->prepare (sr, 0.03);
        master.snap (dbToGain (p.masterDb)); space.snap (p.space); warmth.snap (p.warmth);
        brightness.snap (p.brightness); drift.snap (p.drift);
        dcL = dcR = 0;
        dcCoef = 1.0f - std::exp (-2.0f * (float) kPi * 20.0f / (float) sr);
    }

    int getLatency() const noexcept { return limiter.getLatency() + (factor == 2 ? 16 : 0); }
    const DroneVoice& voice (int i) const noexcept { return voices[(size_t) i]; }

    void process (float* left, float* right, int numSamples, const EngineParams& p) noexcept
    {
        for (int i = 0; i < kNumSources; ++i)
        {
            voices[(size_t) i].setGain (levelToGain (finiteOrZero (p.level[(size_t) i])));
            voices[(size_t) i].setBend (bendOf (p, i));
        }
        if (const int s = std::clamp (p.scale, 0, kNumScales - 1); s != scale)
        {
            scale = s;
            for (int i = 0; i < kNumSources; ++i) voices[(size_t) i].setFrequency (sourceFrequency (i, scale));
        }
        if (const int s = std::clamp (p.sound, 0, kNumSounds - 1); s != targetSound)
        {
            targetSound = s; fromSound = sound; morphLeft = morphLength;
        }
        master.set (dbToGain (p.masterDb)); space.set (p.space); warmth.set (p.warmth);
        brightness.set (p.brightness); drift.set (p.drift);

        for (int n = 0; n < numSamples; ++n)
        {
            const Timbre t { warmth.next(), brightness.next(), drift.next() };
            if (--morphCounter < 0) { morphCounter = morphInterval - 1; advanceMorph(); }
            float l = 0, r = 0;
            for (int o = 0; o < factor; ++o)
            {
                l = r = 0;
                for (int i = 0; i < kNumSources; ++i)
                {
                    const float x = voices[(size_t) i].next (t, sound, sine);
                    l += x * panL[(size_t) i]; r += x * panR[(size_t) i];
                }
                l = finiteOrZero (l) * headroom; r = finiteOrZero (r) * headroom;
                if (factor == 2) { decL.push (l); decR.push (r); }
            }
            if (factor == 2) { l = decL.read(); r = decR.read(); }

            // blocage du continu (saturation asymétrique)
            dcL = flush (dcL + dcCoef * (l - dcL)); l -= dcL;
            dcR = flush (dcR + dcCoef * (r - dcR)); r -= dcR;
            if (std::abs (l) < 1.0e-7f && std::abs (r) < 1.0e-7f && allSilent()) { l = r = 0; dcL = dcR = 0; }

            chorus.process (l, r, sound.chorus, sound.chorusDepth, sine);

            float wl, wr;
            reverb.process (l, r, wl, wr, sine);
            const float s = space.next(), m = master.next();
            l = (l * (1.0f - 0.5f * s) + wl * s) * m;
            r = (r * (1.0f - 0.5f * s) + wr * s) * m;
            limiter.process (l, r);
            left[n] = l; right[n] = r;
        }
    }

private:
    static constexpr int morphInterval = 8;
    static constexpr double morphSeconds = 0.25;

    // Fondu d'un son à l'autre : tous les réglages glissent ensemble.
    void advanceMorph() noexcept
    {
        if (morphLeft == 0) return;
        const auto& to = sounds[(size_t) targetSound];
        if (--morphLeft == 0) { sound = to; return; }
        const float x = 1.0f - (float) morphLeft / (float) morphLength;
        Sound::forEach (sound, fromSound, to, [x] (float a, float b) { return a + (b - a) * x; });
    }

    static float bendOf (const EngineParams& p, int source) noexcept
    {
        return source % 2 ? 0.0f : std::clamp (finiteOrZero (p.bend[(size_t) (source / 2)]), (float) -kBendCents, (float) kBendCents);
    }
    static float dbToGain (float db) noexcept { return db <= -60.0f ? 0.0f : std::pow (10.0f, db / 20.0f); }
    bool allSilent() const noexcept
    {
        for (const auto& v : voices) if (! v.isSilent()) return false;
        return true;
    }

    double sr = 48000; int factor = 2;
    SineTable sine;
    std::array<DroneVoice, kNumSources> voices;
    std::array<float, kNumSources> panL {}, panR {};
    const std::array<Sound, kNumSounds> sounds = makeSounds();
    Sound sound, fromSound;
    int scale = kDefaultScale, targetSound = 0, morphLeft = 0, morphLength = 1, morphCounter = 0;
    Decimator decL, decR;
    Chorus chorus;
    StereoReverb reverb;
    OutputProtection limiter;
    Ramp master, space, warmth, brightness, drift;
    float dcL = 0, dcR = 0, dcCoef = 0.002f;
};
}
