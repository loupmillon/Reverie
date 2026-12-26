#pragma once
#include <array>
#include <atomic>

namespace reverie
{
// Derniers échantillons de sortie, écrits par l'audio et lus par l'interface, sans verrou.
class ScopeBuffer
{
public:
    static constexpr int size = 1 << 15;

    void push (const float* l, const float* r, int n) noexcept
    {
        auto w = written.load (std::memory_order_relaxed);
        for (int i = 0; i < n; ++i, ++w)
        {
            left[w & mask].store (l[i], std::memory_order_relaxed);
            right[w & mask].store (r[i], std::memory_order_relaxed);
        }
        written.store (w, std::memory_order_release);
    }

    // Copie les n derniers échantillons et renvoie le compteur d'écriture : inchangé, l'hôte ne traite plus d'audio.
    unsigned int read (float* l, float* r, int n) const noexcept
    {
        const auto w = written.load (std::memory_order_acquire);
        for (int i = 0; i < n; ++i)
        {
            const auto at = (w - (unsigned int) n + (unsigned int) i) & mask;
            l[i] = left[at].load (std::memory_order_relaxed);
            r[i] = right[at].load (std::memory_order_relaxed);
        }
        return w;
    }

private:
    static constexpr unsigned int mask = (unsigned int) size - 1;
    std::array<std::atomic<float>, (size_t) size> left {}, right {};
    std::atomic<unsigned int> written { 0 };
};
}
