#pragma once
#include <vector>
#include "DspUtils.h"

namespace reverie
{
// Limiteur à anticipation (2 ms), plafond -1 dBFS garanti en crête d'échantillon.
class OutputProtection
{
public:
    static constexpr float ceiling = 0.891250938f;

    void prepare (double sr)
    {
        look = std::max (1, (int) (0.002 * sr));
        delayL.assign ((size_t) look, 0); delayR.assign ((size_t) look, 0);
        history.assign ((size_t) look, 1.0f);
        qValue.assign ((size_t) look + 2, 1.0f); qTime.assign ((size_t) look + 2, 0);
        head = count = pos = 0; time = 0; env = 1; sum = (double) look;
        release = 1.0f - std::exp (-1.0f / (float) (0.15 * sr));
    }
    int getLatency() const noexcept { return look; }

    void process (float& l, float& r) noexcept
    {
        l = finiteOrZero (l); r = finiteOrZero (r);
        const float peak = std::max (std::abs (l), std::abs (r));
        const float need = peak > ceiling ? ceiling / peak : 1.0f;

        // minimum glissant sur look + 1 échantillons (file monotone)
        const int cap = (int) qValue.size();
        while (count > 0 && qValue[(size_t) ((head + count - 1) % cap)] >= need) --count;
        qValue[(size_t) ((head + count) % cap)] = need;
        qTime[(size_t) ((head + count) % cap)] = time;
        ++count;
        while (qTime[(size_t) head] < time - look) { head = (head + 1) % cap; --count; }
        ++time;

        env = std::min (qValue[(size_t) head], env + (1.0f - env) * release);

        sum += (double) env - (double) history[(size_t) pos];
        history[(size_t) pos] = env;
        const float g = (float) (sum / look);

        const float dl = delayL[(size_t) pos], dr = delayR[(size_t) pos];
        delayL[(size_t) pos] = l; delayR[(size_t) pos] = r;
        if (++pos == look) pos = 0;

        l = std::clamp (dl * g, -ceiling, ceiling);
        r = std::clamp (dr * g, -ceiling, ceiling);
    }
private:
    std::vector<float> delayL, delayR, history, qValue;
    std::vector<long long> qTime;
    int look = 96, head = 0, count = 0, pos = 0;
    long long time = 0;
    float env = 1, release = 0;
    double sum = 0;
};
}
