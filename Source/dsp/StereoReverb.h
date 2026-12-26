#pragma once
#include <array>
#include <vector>
#include "DspUtils.h"

namespace reverie
{
struct DelayLine
{
    std::vector<float> data;
    int write = 0;
    void prepare (int maxSamples) { data.assign ((size_t) maxSamples + 4, 0.0f); write = 0; }
    void push (float x) noexcept { data[(size_t) write] = x; if (++write == (int) data.size()) write = 0; }
    float read (float delay) const noexcept // delay >= 1
    {
        float r = (float) write - delay; if (r < 0) r += (float) data.size();
        int i = (int) r; const float f = r - (float) i;
        if (i >= (int) data.size()) i = 0;
        const int j = (i + 1 == (int) data.size()) ? 0 : i + 1;
        return data[(size_t) i] + f * (data[(size_t) j] - data[(size_t) i]);
    }
};

// Grande salle : pré-délai, diffusion passe-tout, réseau à 8 lignes (Householder).
class StereoReverb
{
public:
    static constexpr int lines = 8, stages = 4;
    static constexpr float decaySeconds = 6.0f;

    void prepare (double sr)
    {
        rate = (float) sr;
        const float ms = rate / 1000.0f;
        static constexpr float lengths[lines] { 41.3f, 47.9f, 53.7f, 61.1f, 67.3f, 73.9f, 83.1f, 97.7f };
        static constexpr float apTimes[2][stages] { { 4.7f, 7.9f, 12.3f, 17.9f }, { 5.3f, 8.9f, 13.1f, 19.3f } };
        for (int i = 0; i < lines; ++i)
        {
            len[(size_t) i] = lengths[i] * ms;
            fdn[(size_t) i].prepare ((int) (len[(size_t) i] + ms));
            feedback[(size_t) i] = std::pow (10.0f, -3.0f * len[(size_t) i] / (decaySeconds * rate));
            lfoPhase[(size_t) i] = i / (double) lines;
            lp[(size_t) i] = 0;
        }
        for (int c = 0; c < 2; ++c)
        {
            pre[c].prepare ((int) (25.0f * ms)); preLength = 25.0f * ms;
            for (int s = 0; s < stages; ++s)
            {
                apLength[c][s] = apTimes[c][s] * ms;
                ap[c][s].prepare ((int) apLength[c][s]);
            }
            hpState[c][0] = hpState[c][1] = 0;
        }
        damping = 1.0f - std::exp (-2.0f * (float) kPi * 5000.0f / rate);
        hpCoef  = 1.0f - std::exp (-2.0f * (float) kPi * 150.0f / rate);
    }

    void process (float inL, float inR, float& outL, float& outR, const SineTable& sine) noexcept
    {
        float in[2] { inL, inR };
        for (int c = 0; c < 2; ++c)
        {
            for (auto& s : hpState[c]) { s = flush (s + hpCoef * (in[c] - s)); in[c] -= s; }
            pre[c].push (in[c]);
            float x = pre[c].read (preLength);
            for (int k = 0; k < stages; ++k)
            {
                const float d = ap[c][k].read (apLength[c][k]);
                const float v = flush (x + 0.65f * d);
                ap[c][k].push (v);
                x = d - 0.65f * v;
            }
            in[c] = x;
        }

        std::array<float, lines> y;
        float sum = 0;
        for (int i = 0; i < lines; ++i)
        {
            const auto n = (size_t) i;
            lfoPhase[n] += (0.11 + 0.047 * i) / rate; if (lfoPhase[n] >= 1.0) lfoPhase[n] -= 1.0;
            const float out = fdn[n].read (len[n] + 0.00012f * rate * sine (lfoPhase[n]));
            lp[n] = flush (lp[n] + damping * (out - lp[n]));
            y[n] = lp[n] * feedback[n];
            sum += y[n];
        }
        const float h = sum * (2.0f / lines);
        for (int i = 0; i < lines; ++i)
            fdn[(size_t) i].push (flush (y[(size_t) i] - h + 0.5f * in[i & 1]));

        outL = 0.5f * (y[0] - y[1] + y[2] - y[3] + y[4] - y[5] + y[6] - y[7]);
        outR = 0.5f * (y[0] + y[1] - y[2] - y[3] + y[4] + y[5] - y[6] - y[7]);
    }

private:
    float rate = 48000, preLength = 1200, damping = 0.5f, hpCoef = 0.02f;
    std::array<DelayLine, lines> fdn;
    std::array<float, lines> len {}, feedback {}, lp {};
    std::array<double, lines> lfoPhase {};
    DelayLine pre[2], ap[2][stages];
    float apLength[2][stages] {}, hpState[2][2] {};
};
}
