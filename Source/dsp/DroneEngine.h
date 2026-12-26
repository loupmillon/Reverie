#pragma once
#include <array>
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
    float masterDb = 0, space = 0.3f, warmth = 0.35f, brightness = 0.5f, drift = 0.5f;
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
        for (int i = 0; i < kNumSources; ++i)
        {
            voices[(size_t) i].prepare (sr * factor, sr, sourceFrequency (i), i);
            const int note = i / 2;
            const float pan = 0.22f * ((note & 1) ? 1.0f : -1.0f) * (0.4f + 0.6f * (float) note / (kNumNotes - 1));
            const double angle = (pan + 1.0) * kPi / 4.0;
            panL[(size_t) i] = (float) (std::cos (angle) * std::sqrt (2.0));
            panR[(size_t) i] = (float) (std::sin (angle) * std::sqrt (2.0));
        }
        decL.reset(); decR.reset(); reverb.prepare (sr); limiter.prepare (sr);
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
            voices[(size_t) i].setGain (levelToGain (finiteOrZero (p.level[(size_t) i])));
        master.set (dbToGain (p.masterDb)); space.set (p.space); warmth.set (p.warmth);
        brightness.set (p.brightness); drift.set (p.drift);

        for (int n = 0; n < numSamples; ++n)
        {
            const Timbre t { warmth.next(), brightness.next(), drift.next() };
            float l = 0, r = 0;
            for (int o = 0; o < factor; ++o)
            {
                l = r = 0;
                for (int i = 0; i < kNumSources; ++i)
                {
                    const float x = voices[(size_t) i].next (t, sine);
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
    Decimator decL, decR;
    StereoReverb reverb;
    OutputProtection limiter;
    Ramp master, space, warmth, brightness, drift;
    float dcL = 0, dcR = 0, dcCoef = 0.002f;
};
}
