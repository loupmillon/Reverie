#pragma once
#include "StereoReverb.h"

// Effets appartenant aux sons préfaits. Chacun est neutre, à l'échantillon près, quand son dosage est nul.
namespace reverie
{
// Deux résonances fixes : couleur de voyelle ou de caisse.
class Formant
{
public:
    void prepare (double sampleRate) { sr = (float) sampleRate; for (auto& c : z) for (auto& f : c) f[0] = f[1] = 0; }
    void setFrequencies (float a, float b) noexcept
    {
        const float hz[2] { a, b };
        for (int i = 0; i < 2; ++i)
        {
            const float g = std::tan ((float) kPi * std::min (hz[i], 0.4f * sr) / sr);
            a1[i] = 1.0f / (1.0f + g * (g + damping)); a2[i] = g * a1[i]; a3[i] = g * a2[i];
        }
    }
    void process (float& l, float& r, float mix) noexcept
    {
        if (mix <= 0.0f) return;
        float* io[2] { &l, &r };
        for (int c = 0; c < 2; ++c)
        {
            float wet = 0;
            for (int i = 0; i < 2; ++i)
            {
                auto& s = z[c][i];
                const float v3 = *io[c] - s[1], v1 = a1[i] * s[0] + a2[i] * v3, v2 = s[1] + a2[i] * s[0] + a3[i] * v3;
                s[0] = flush (2.0f * v1 - s[0]); s[1] = flush (2.0f * v2 - s[1]);
                wet += v1 * (i == 0 ? 0.6f : 0.45f);
            }
            *io[c] += mix * (wet - *io[c]);
        }
    }
private:
    static constexpr float damping = 0.22f;
    float sr = 48000, a1[2] {}, a2[2] {}, a3[2] {}, z[2][2][2] {};
};

// Grain d'échantillonneur ancien : fréquence d'échantillonnage réduite à 12 kHz environ.
class Crusher
{
public:
    void prepare (double sr) { step = (float) (12000.0 / sr); phase = 1; held[0] = held[1] = 0; }
    void process (float& l, float& r, float mix) noexcept
    {
        if (mix <= 0.0f) return;
        if ((phase += step) >= 1.0f) { phase -= 1.0f; held[0] = l; held[1] = r; }
        l += mix * (held[0] - l); r += mix * (held[1] - r);
    }
private:
    float step = 0.25f, phase = 1, held[2] {};
};

// Trémolo stéréo des pianos électriques : le son passe doucement d'un côté à l'autre.
class Tremolo
{
public:
    void prepare (double sampleRate) { sr = sampleRate; }
    void process (float& l, float& r, float depth, float hz, const SineTable& sine) noexcept
    {
        phase += hz / sr; if (phase >= 1.0) phase -= 1.0;
        if (depth <= 0.0f) return;
        const float m = 0.5f * depth * sine (phase);
        l *= 1.0f - 0.5f * depth + m; r *= 1.0f - 0.5f * depth - m;
    }
private:
    double sr = 48000, phase = 0;
};

// Phaser à six étages, balayage décalé entre gauche et droite.
class Phaser
{
public:
    void prepare (double sampleRate) { sr = sampleRate; for (auto& c : z) for (auto& v : c) v = 0; last[0] = last[1] = 0; }
    void process (float& l, float& r, float mix, float hz, const SineTable& sine) noexcept
    {
        phase += hz / sr; if (phase >= 1.0) phase -= 1.0;
        if (mix <= 0.0f) return;
        if (--counter < 0)
        {
            counter = 15;
            for (int c = 0; c < 2; ++c)
            {
                const double centre = 640.0 * std::pow (2.0, 1.5 * (double) sine (phase + 0.18 * c));
                const float g = (float) std::tan (kPi * centre / sr);
                coef[c] = (g - 1.0f) / (g + 1.0f);
            }
        }
        float* io[2] { &l, &r };
        for (int c = 0; c < 2; ++c)
        {
            float x = *io[c] + 0.35f * last[c];
            for (auto& s : z[c]) { const float y = coef[c] * x + s; s = flush (x - coef[c] * y); x = y; }
            last[c] = x;
            *io[c] += 0.5f * mix * (x - *io[c]);
        }
    }
private:
    double sr = 48000, phase = 0;
    int counter = 0;
    float z[2][6] {}, last[2] {}, coef[2] { -0.9f, -0.9f };
};

// Écho croisé gauche / droite, assombri à chaque répétition.
class PingPongDelay
{
public:
    void prepare (double sr)
    {
        const float seconds[2] { 0.375f, 0.5f };
        for (int c = 0; c < 2; ++c)
        {
            length[c] = (float) (int) (seconds[c] * (float) sr);
            line[c].prepare ((int) length[c]); lp[c] = hp[c] = 0;
        }
        lpCoef = 1.0f - std::exp (-2.0f * (float) kPi * 2800.0f / (float) sr);
        hpCoef = 1.0f - std::exp (-2.0f * (float) kPi * 160.0f / (float) sr);
    }
    void process (float& l, float& r, float mix, float feedback) noexcept
    {
        if (mix <= 0.0f) { line[0].push (l); line[1].push (r); return; }
        float out[2];
        for (int c = 0; c < 2; ++c)
        {
            lp[c] = flush (lp[c] + lpCoef * (line[c].read (length[c]) - lp[c]));
            hp[c] = flush (hp[c] + hpCoef * (lp[c] - hp[c]));
            out[c] = lp[c] - hp[c];
        }
        line[0].push (flush (l + feedback * std::tanh (out[1])));
        line[1].push (flush (r + feedback * std::tanh (out[0])));
        l += mix * out[0]; r += mix * out[1];
    }
private:
    DelayLine line[2];
    float length[2] {}, lp[2] {}, hp[2] {}, lpCoef = 0.3f, hpCoef = 0.02f;
};

// Shimmer : la réverbération revient dans son entrée une octave plus haut.
class Shimmer
{
public:
    void prepare (double sr) { size = (float) (0.09 * sr); line.prepare ((int) size + 4); phase = 0; hp = 0; hpCoef = 1.0f - std::exp (-2.0f * (float) kPi * 200.0f / (float) sr); }
    float process (float wet, float amount, const SineTable& sine) noexcept
    {
        line.push (wet);
        if (amount <= 0.0f) return 0.0f;
        phase += 1.0f / size; if (phase >= 1.0f) phase -= 1.0f;
        float y = 0;
        for (float p : { phase, phase >= 0.5f ? phase - 0.5f : phase + 0.5f })
        {
            const float w = sine (0.5 * (double) p);          // fenêtre sin², somme constante
            y += w * w * line.read (1.0f + size * (1.0f - p)); // lecture deux fois plus rapide
        }
        hp = flush (hp + hpCoef * (y - hp));
        return amount * std::tanh (y - hp);
    }
private:
    DelayLine line;
    float size = 4320, phase = 0, hp = 0, hpCoef = 0.02f;
};
}
