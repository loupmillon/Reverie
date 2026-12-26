#pragma once
#include "OrganicDrift.h"

namespace reverie
{
struct Timbre { float warmth = 0.35f, brightness = 0.5f, drift = 0.5f; };

// Une source permanente : couche analogique + couche orgue + saturation.
class DroneVoice
{
public:
    static constexpr int controlInterval = 32;
    static constexpr int numPartials = 8;

    void prepare (double internalRate, double outputRate, double frequency, int index, float gainRampSeconds = 0.010f)
    {
        rate = internalRate; nyquistLimit = 0.45 * outputRate; hz = frequency;
        Random r; r.s = 7919u * (uint32_t) (index + 1);
        for (int i = 0; i < 8; ++i) r.next();
        phase = r.next() + 1.0;                       // [0, 2) cycles
        for (auto& o : partialOffset) o = 0.04f * r.next();
        pitchDrift.reset ((uint32_t) index * 4u + 11u);
        ampDrift.reset   ((uint32_t) index * 4u + 12u);
        widthDrift.reset ((uint32_t) index * 4u + 13u);
        toneDrift.reset  ((uint32_t) index * 4u + 14u);
        gain.prepare (rate, gainRampSeconds); gain.snap (0.0f);
        ic1 = ic2 = 0.0f; counter = 0;
        increment = hz / rate;
    }

    void setGain (float g) noexcept { gain.set (g); }
    bool isSilent() const noexcept { return gain.silent(); }
    double getPhase() const noexcept { return phase; }
    double getCurrentHz() const noexcept { return increment * rate; }

    float next (const Timbre& t, const SineTable& sine) noexcept
    {
        if (counter == 0) updateControls (t, sine);
        if (--counter < 0) counter = 0;

        phase += increment;
        if (phase >= 2.0) phase -= 2.0;

        if (gain.silent()) { ic1 = ic2 = 0.0f; return 0.0f; } // la phase continue

        const double p = phase >= 1.0 ? phase - 1.0 : phase;
        const double dt = increment;

        const float saw = (float) (2.0 * p - 1.0) - polyBlep (p, dt);
        double p2 = p - width; if (p2 < 0.0) p2 += 1.0;
        const float pulse = (p < width ? 1.0f : -1.0f) + polyBlep (p, dt) - polyBlep (p2, dt)
                            - (float) (2.0 * width - 1.0);
        const float body = sine (p);
        const float analog = 0.45f * saw + 0.30f * pulse + 0.25f * body;

        // passe-bas TPT 12 dB/octave
        const float v3 = analog - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = flush (2.0f * v1 - ic1);
        ic2 = flush (2.0f * v2 - ic2);

        float organ = 0.0f;
        for (int i = 0; i < activePartials; ++i)
            organ += partialAmp[i] * sine (ratios[i] * phase + 1.0 + partialOffset[i]);

        const float x = 0.55f * v2 + 0.45f * organ * organNorm;
        const float y = (std::tanh (drive * (x + bias)) - biasOut) * satNorm;
        return y * amp * gain.next();
    }

private:
    static float polyBlep (double t, double dt) noexcept
    {
        if (t < dt)       { const double x = t / dt;         return (float) (x + x - x * x - 1.0); }
        if (t > 1.0 - dt) { const double x = (t - 1.0) / dt; return (float) (x * x + x + x + 1.0); }
        return 0.0f;
    }

    void updateControls (const Timbre& t, const SineTable& sine) noexcept
    {
        counter = controlInterval;
        const double seconds = controlInterval / rate;
        const float d = t.drift;
        const float pitch = pitchDrift.advance (seconds, sine);
        const float level = ampDrift.advance (seconds, sine);
        const float pw    = widthDrift.advance (seconds, sine);
        const float tone  = toneDrift.advance (seconds, sine);

        increment = hz * std::pow (2.0, (double) (2.0f * d * pitch) / 1200.0) / rate;
        amp = 1.0f + 0.05f * d * level;
        width = 0.46 + 0.035 * (double) pw * (0.3 + 0.7 * d);

        const double cutoff = std::min (600.0 * std::pow (2.0, 4.0 * t.brightness) * (1.0 + 0.12 * d * tone),
                                        nyquistLimit);
        const float g = (float) std::tan (kPi * cutoff / rate);
        const float k = 1.35f;
        a1 = 1.0f / (1.0f + g * (g + k)); a2 = g * a1; a3 = g * a2;

        float sum = 0.0f;
        activePartials = 0;
        for (int i = 0; i < numPartials; ++i)
        {
            if (ratios[i] * hz >= nyquistLimit) break;
            float a = amps[i];
            if (ratios[i] >= 2.0)
                a *= (0.4f + 1.2f * t.brightness) * (1.0f + 0.12f * d * ((i & 1) ? tone : -tone));
            partialAmp[i] = a; sum += amps[i];
            activePartials = i + 1;
        }
        organNorm = sum > 0.0f ? 1.25f / sum : 0.0f;

        // saturation asymétrique, gain unitaire en petit signal
        drive = 0.6f + 2.4f * t.warmth;
        biasOut = std::tanh (drive * bias);
        satNorm = 1.0f / (drive * (1.0f - biasOut * biasOut));
    }

    static constexpr double ratios[numPartials] { 0.5, 1, 2, 3, 4, 5, 6, 8 };
    static constexpr float  amps[numPartials]   { 0.10f, 1.0f, 0.48f, 0.25f, 0.18f, 0.08f, 0.06f, 0.04f };
    static constexpr float  bias = 0.12f;

    double rate = 96000, nyquistLimit = 20000, hz = 220, phase = 0, increment = 0, width = 0.46;
    float partialOffset[numPartials] {}, partialAmp[numPartials] {};
    int activePartials = 0, counter = 0;
    float organNorm = 0, amp = 1, a1 = 0, a2 = 0, a3 = 0, ic1 = 0, ic2 = 0, drive = 1, biasOut = 0, satNorm = 1;
    OrganicDrift pitchDrift, ampDrift, widthDrift, toneDrift;
    Ramp gain;
};
}
