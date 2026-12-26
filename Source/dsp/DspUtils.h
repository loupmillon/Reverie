#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace reverie
{
inline constexpr double kPi = 3.14159265358979323846;

struct SineTable
{
    static constexpr int size = 4096;
    float t[size + 1];
    SineTable() { for (int i = 0; i <= size; ++i) t[i] = (float) std::sin (2.0 * kPi * i / size); }
    // phase en cycles, positive
    float operator() (double cycles) const noexcept
    {
        const double x = (cycles - (double) (long long) cycles) * size;
        const int i = (int) x;
        const float f = (float) (x - i);
        return t[i] + f * (t[i + 1] - t[i]);
    }
};

struct Random
{
    uint32_t s = 1;
    float next() noexcept // [-1, 1]
    {
        s ^= s << 13; s ^= s >> 17; s ^= s << 5;
        return (float) s / 2147483648.0f - 1.0f;
    }
};

// Rampe linéaire : atteint exactement la cible (donc le zéro numérique).
struct Ramp
{
    float current = 0.0f, target = 0.0f, step = 0.0f;
    int length = 1, left = 0;
    void prepare (double sampleRate, double seconds) { length = std::max (1, (int) (sampleRate * seconds)); }
    void snap (float v) noexcept { current = target = v; left = 0; }
    void set (float v) noexcept
    {
        if (v == target) return;
        target = v; left = length; step = (target - current) / (float) length;
    }
    float next() noexcept
    {
        if (left > 0) { current += step; if (--left == 0) current = target; }
        return current;
    }
    bool silent() const noexcept { return current == 0.0f && target == 0.0f; }
};

inline float finiteOrZero (float x) noexcept { return std::isfinite (x) ? x : 0.0f; }
inline float flush (float x) noexcept { return std::abs (x) < 1.0e-18f ? 0.0f : x; }
}
