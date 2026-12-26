#pragma once
#include <array>
#include "DspUtils.h"

namespace reverie
{
// Filtre demi-bande FIR (sinus cardinal fenêtré Blackman) pour le x2.
class Decimator
{
public:
    static constexpr int taps = 63;
    Decimator()
    {
        double sum = 0;
        for (int i = 0; i < taps; ++i)
        {
            const int m = i - taps / 2;
            const double s = m == 0 ? 0.5 : std::sin (0.5 * kPi * m) / (kPi * m);
            const double w = 0.42 - 0.5 * std::cos (2 * kPi * (i + 1) / (taps + 1))
                                  + 0.08 * std::cos (4 * kPi * (i + 1) / (taps + 1));
            h[(size_t) i] = (float) (s * w); sum += s * w;
        }
        for (auto& v : h) v = (float) (v / sum);
    }
    void reset() { z.fill (0.0f); pos = 0; }
    void push (float x) noexcept
    {
        z[(size_t) pos] = x; z[(size_t) (pos + taps)] = x;
        if (++pos == taps) pos = 0;
    }
    float read() const noexcept
    {
        float y = 0; const float* d = z.data() + pos;
        for (int i = 0; i < taps; i += 2) y += h[(size_t) i] * d[i];
        return y + h[taps / 2] * d[taps / 2];
    }
private:
    std::array<float, taps> h {};
    std::array<float, 2 * taps> z {};
    int pos = 0;
};
}
