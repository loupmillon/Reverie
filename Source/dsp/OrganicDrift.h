#pragma once
#include "DspUtils.h"

namespace reverie
{
// Modulation lente : sinus + marche aléatoire interpolée. Sortie dans [-1, 1].
class OrganicDrift
{
public:
    void reset (uint32_t seed)
    {
        rng.s = seed * 2654435761u + 1u;
        for (int i = 0; i < 4; ++i) rng.next();
        sinePhase = 0.5 * (rng.next() + 1.0);
        sineHz = 0.05 + 0.175 * (rng.next() + 1.0);
        randomHz = 0.05 + 0.1 * (rng.next() + 1.0);
        from = rng.next(); to = rng.next(); pos = 0.5 * (rng.next() + 1.0);
    }
    float advance (double seconds, const SineTable& sine) noexcept
    {
        sinePhase += sineHz * seconds; if (sinePhase >= 1.0) sinePhase -= 1.0;
        pos += randomHz * seconds;
        if (pos >= 1.0) { pos -= 1.0; from = to; to = rng.next(); }
        const float x = (float) pos;
        const float smooth = x * x * (3.0f - 2.0f * x);
        return 0.55f * sine (sinePhase) + 0.45f * (from + (to - from) * smooth);
    }
private:
    Random rng;
    double sinePhase = 0, sineHz = 0.1, randomHz = 0.1, pos = 0;
    float from = 0, to = 0;
};
}
