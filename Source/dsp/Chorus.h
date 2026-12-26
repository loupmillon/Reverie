#pragma once
#include "StereoReverb.h"

namespace reverie
{
// Chorus stéréo : deux lectures modulées par canal, en opposition d'un canal à l'autre.
class Chorus
{
public:
    void prepare (double sr)
    {
        ms = (float) sr / 1000.0f;
        for (auto& l : line) l.prepare ((int) (30.0f * ms));
        for (int i = 0; i < 2; ++i) step[i] = (i == 0 ? 0.23 : 0.37) / sr;
    }
    void process (float& l, float& r, float mix, float depthMs, const SineTable& sine) noexcept
    {
        line[0].push (l); line[1].push (r);
        for (int i = 0; i < 2; ++i) { phase[i] += step[i]; if (phase[i] >= 1.0) phase[i] -= 1.0; }
        if (mix <= 0.0f) return;
        float* io[2] { &l, &r };
        for (int c = 0; c < 2; ++c)
        {
            const float a = line[c].read ((12.0f + depthMs * sine (phase[0] + 0.5 * c)) * ms);
            const float b = line[c].read ((17.0f + depthMs * sine (phase[1] + 0.25 + 0.5 * c)) * ms);
            *io[c] = (1.0f - 0.4f * mix) * *io[c] + 0.6f * mix * (a + b) * 0.7f;
        }
    }
private:
    float ms = 48;
    DelayLine line[2];
    double phase[2] { 0.1, 0.6 }, step[2] {};
};
}
