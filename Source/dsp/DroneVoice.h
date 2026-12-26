#pragma once
#include "OrganicDrift.h"
#include "Sounds.h"

namespace reverie
{
struct Timbre { float warmth = 0.35f, brightness = 0.5f, drift = 0.5f, pitch = 0; }; // pitch : cents, commun à toutes les voix

// Une source permanente : couche analogique + couche orgue + saturation.
class DroneVoice
{
public:
    static constexpr int controlInterval = 32;
    static constexpr int numPartials = Sound::numPartials;

    void prepare (double internalRate, double outputRate, double frequency, int index, double bendCents = 0.0)
    {
        rate = internalRate; nyquistLimit = 0.45 * outputRate; hz = targetHz = frequency; glideLeft = 0;
        gain.prepare (rate, 0.010); gain.snap (0.0f);
        bend.prepare (rate / controlInterval, 0.04); bend.snap ((float) bendCents);
        ic1 = ic2 = 0.0f; counter = 0; stale = true;
        increment = hz / rate;
        if (started) return;                          // phases et drift conservés
        started = true;
        Random r; r.s = 7919u * (uint32_t) (index + 1);
        for (int i = 0; i < 8; ++i) r.next();
        phase = r.next() + 1.0;                       // [0, 2) cycles
        for (int i = 0; i < numPartials; ++i)
        {
            const double offset = 2.0 * kPi * 0.04 * r.next();
            offsetCos[i] = (float) std::cos (offset); offsetSin[i] = (float) std::sin (offset);
        }
        pitchDrift.reset ((uint32_t) index * 4u + 11u);
        ampDrift.reset   ((uint32_t) index * 4u + 12u);
        widthDrift.reset ((uint32_t) index * 4u + 13u);
        toneDrift.reset  ((uint32_t) index * 4u + 14u);
        for (auto& p : sidePhase) p = 0.5 * (r.next() + 1.0);
        noise.s = r.s;
        bloomPhase = 0.5 * (r.next() + 1.0); bloomRate = 0.75 + 0.25 * (r.next() + 1.0); // un rythme propre à chaque note
    }

    void setGain (float g) noexcept { gain.set (g); }

    void setBend (float cents) noexcept { bend.set (cents); }

    // Changement de gamme : glissement court, la phase ne saute jamais.
    void setFrequency (double newHz) noexcept
    {
        if (newHz == targetHz) return;
        targetHz = newHz;
        glideLeft = std::max (1, (int) (0.06 * rate / controlInterval));
        glideRatio = std::pow (targetHz / hz, 1.0 / glideLeft);
    }
    bool isSilent() const noexcept { return gain.silent(); }
    double getPhase() const noexcept { return phase; }
    double getCurrentHz() const noexcept { return increment * rate; }

    float next (const Timbre& t, const Sound& s, const SineTable& sine) noexcept
    {
        if (counter == 0) updatePitch (t, s, sine);
        if (--counter < 0) counter = 0;

        phase += increment;
        if (phase >= 2.0) phase -= 2.0;
        sidePhase[0] += increment * detuneUp;  if (sidePhase[0] >= 1.0) sidePhase[0] -= 1.0;
        sidePhase[1] += increment * detuneDown; if (sidePhase[1] >= 1.0) sidePhase[1] -= 1.0;

        if (gain.silent()) { ic1 = ic2 = 0.0f; stale = true; return 0.0f; } // la phase continue
        if (stale) updateTone (t, s);

        const double p = phase >= 1.0 ? phase - 1.0 : phase;
        const double dt = increment;

        const float saw = (float) (2.0 * p - 1.0) - polyBlep (p, dt);
        double p2 = p - width; if (p2 < 0.0) p2 += 1.0;
        const float pulse = (p < width ? 1.0f : -1.0f) + polyBlep (p, dt) - polyBlep (p2, dt)
                            - (float) (2.0 * width - 1.0);
        float analog = s.saw * saw + s.pulse * pulse + s.body * sine (p);
        if (s.triangle > 0.0f) analog += s.triangle * (float) (4.0 * std::abs (p < 0.75 ? p - 0.25 : p - 1.25) - 1.0) * -1.0f;
        if (s.ensemble > 0.0f)
            for (const double q : sidePhase) analog += 0.6f * s.ensemble * ((float) (2.0 * q - 1.0) - polyBlep (q, dt));
        if (s.bell > 0.0f)
        {
            float m = bellIndex * sine (3.5 * phase);
            if (s.fm1 > 0.0f)  m += s.fm1 * sine (p);
            if (s.fm2 > 0.0f)  m += s.fm2 * sine (2.0 * p);
            if (tineIndex > 0.0f) m += tineIndex * sine (14.0 * p);
            analog += s.bell * sine (p + 4.0 + (double) m);
        }
        if (s.res > 0.0f) analog += s.res * (float) (1.0 - p) * sine (resRatio * p); // nul au raccord : pas de saut
        if (s.air > 0.0f)  analog += s.air * noise.next();

        // passe-bas TPT 12 dB/octave
        const float v3 = analog - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = flush (2.0f * v1 - ic1);
        ic2 = flush (2.0f * v2 - ic2);

        float x = s.analogMix * v2 + s.organMix * organ (sine) * organNorm;
        if (s.fold > 0.0f) x += s.fold * (sine (0.6 * (double) x + 16.0) - x);
        if (s.hiss > 0.0f) x += s.hiss * noise.next();
        if (s.crackle > 0.0f)
        {
            if (noise.next() > 1.0f - crackleOdds) spark = noise.next();
            spark = flush (spark * 0.96f);
            x += s.crackle * spark;
        }
        const float y = (std::tanh (drive * (x + bias)) - biasOut) * satNorm;
        bloomGain += bloomStep;
        return y * amp * bloomGain * gain.next();
    }

private:
    static float polyBlep (double t, double dt) noexcept
    {
        if (t < dt)       { const double x = t / dt;         return (float) (x + x - x * x - 1.0); }
        if (t > 1.0 - dt) { const double x = (t - 1.0) / dt; return (float) (x * x + x + x + 1.0); }
        return 0.0f;
    }

    // Partiels 0.5x 1x 2x 3x 4x 5x 6x 8x, tirés d'un seul couple sinus / cosinus par produits complexes.
    float organ (const SineTable& sine) const noexcept
    {
        struct Z { float c, s; Z operator* (Z o) const noexcept { return { c * o.c - s * o.s, c * o.s + s * o.c }; } };
        const double half = 0.5 * phase;
        const Z z1 { sine (half + 0.25), sine (half) };
        const Z z2 = z1 * z1, z4 = z2 * z2, z6 = z4 * z2, z8 = z4 * z4;
        const Z z[numPartials] { z1, z2, z4, z6, z8, z8 * z2, z6 * z6, z8 * z8 };
        float sum = 0.0f;
        for (int i = 0; i < activePartials; ++i)
            sum += partialAmp[i] * (z[i].s * offsetCos[i] + z[i].c * offsetSin[i]);
        return sum;
    }

    void updatePitch (const Timbre& t, const Sound& s, const SineTable& sine) noexcept
    {
        counter = controlInterval;
        const double seconds = controlInterval / rate;
        const float pitch = pitchDrift.advance (seconds, sine);
        level = ampDrift.advance (seconds, sine);
        pw    = widthDrift.advance (seconds, sine);
        tone  = toneDrift.advance (seconds, sine);

        bloomPhase += s.bloomHz * bloomRate * seconds; if (bloomPhase >= 1.0) bloomPhase -= 1.0;
        const float open = 0.5f + 0.5f * sine (bloomPhase);
        const float target = 1.0f - s.bloom * (1.0f - open * open * (3.0f - 2.0f * open));
        bloomStep = (target - bloomGain) / (float) controlInterval;
        if (s.bloom <= 0.0f && std::abs (target - bloomGain) < 1.0e-4f) { bloomGain = 1.0f; bloomStep = 0; }

        if (glideLeft > 0) hz = --glideLeft == 0 ? targetHz : hz * glideRatio;
        increment = hz * std::pow (2.0, (double) (2.0f * t.drift * pitch + bend.next() + t.pitch) / 1200.0) / rate;
        stale = true;
    }

    void updateTone (const Timbre& t, const Sound& s) noexcept
    {
        stale = false;
        const float d = t.drift;
        amp = (1.0f + 0.05f * d * level) * (1.0f + s.swell * pw) * s.trim;
        width = std::clamp ((double) s.width + (double) s.widthMotion * (double) pw * (0.3 + 0.7 * d), 0.05, 0.95);

        const double cutoff = std::min (600.0 * std::pow (2.0, 4.0 * t.brightness + s.cutoff + s.filterMotion * level
                                                         + s.tracking * std::log2 (hz / 220.0)) * (1.0 + 0.12 * d * tone),
                                        nyquistLimit);
        const float g = (float) std::tan (kPi * cutoff / rate);
        a1 = 1.0f / (1.0f + g * (g + s.damping)); a2 = g * a1; a3 = g * a2;

        const double cents = s.detune / 1200.0;
        detuneUp = std::pow (2.0, cents); detuneDown = 1.0 / detuneUp;
        // la modulation s'efface quand ses harmoniques approchent de la limite
        bellIndex = s.bellIndex * (float) std::clamp (1.5 - 7.0 * hz / nyquistLimit, 0.0, 1.0);
        tineIndex = s.tine * (float) std::clamp (1.5 - 14.0 * hz / nyquistLimit, 0.0, 1.0);
        resRatio = std::min ((double) s.resRatio * std::pow (2.0, (double) (s.resMotion * level)), 0.5 * nyquistLimit / hz);
        crackleOdds = (float) (10.0 / rate);

        float sum = 0.0f;
        activePartials = 0;
        for (int i = 0; i < numPartials; ++i)
        {
            if (ratios[i] * hz >= nyquistLimit) break;
            float a = s.organ[(size_t) i];
            sum += a;
            if (ratios[i] >= 2.0)
                a *= (0.4f + 1.2f * t.brightness) * (1.0f + 0.12f * d * ((i & 1) ? tone : -tone));
            partialAmp[i] = a;
            activePartials = i + 1;
        }
        organNorm = sum > 0.0f ? 1.25f / sum : 0.0f;

        // saturation asymétrique, gain unitaire en petit signal
        drive = 0.6f + 2.4f * t.warmth;
        biasOut = std::tanh (drive * bias);
        satNorm = 1.0f / (drive * (1.0f - biasOut * biasOut));
    }

    static constexpr double ratios[numPartials] { 0.5, 1, 2, 3, 4, 5, 6, 8 };
    static constexpr float  bias = 0.12f;

    double rate = 96000, nyquistLimit = 20000, hz = 220, phase = 0, increment = 0, width = 0.46;
    double targetHz = 220, glideRatio = 1, sidePhase[2] {}, detuneUp = 1.0052, detuneDown = 0.99483;
    int glideLeft = 0;
    float offsetCos[numPartials] {}, offsetSin[numPartials] {}, partialAmp[numPartials] {};
    float level = 0, pw = 0, tone = 0, bellIndex = 0, tineIndex = 0, crackleOdds = 0, spark = 0;
    double bloomPhase = 0, bloomRate = 1, resRatio = 3;
    float bloomGain = 1, bloomStep = 0;
    int activePartials = 0, counter = 0;
    bool started = false, stale = true;
    Random noise;
    float organNorm = 0, amp = 1, a1 = 0, a2 = 0, a3 = 0, ic1 = 0, ic2 = 0, drive = 1, biasOut = 0, satNorm = 1;
    OrganicDrift pitchDrift, ampDrift, widthDrift, toneDrift;
    Ramp gain, bend;
};
}
