// src/Partitioner/LegacyRandom.hpp
#pragma once
#include <random>
#include <algorithm>

// 舊版 libstdc++（GCC 7）的 std::shuffle + uniform_int_distribution，確保跨編譯器結果一致
inline unsigned long legacyUniform(std::mt19937& g, unsigned long a, unsigned long b) {
    const unsigned long urngrange = g.max() - g.min();
    const unsigned long uerange = (b - a) + 1;
    const unsigned long scaling = urngrange / uerange;
    const unsigned long past = uerange * scaling;
    unsigned long ret;
    do { ret = (unsigned long)(g() - g.min()); } while (ret >= past);
    return ret / scaling + a;
}
template <class It>
inline void legacyShuffle(It first, It last, std::mt19937& g) {
    if (first == last) return;
    const unsigned long urngrange = g.max() - g.min();
    const unsigned long urange = (unsigned long)(last - first);
    if (urngrange / urange >= urange) {
        It i = first + 1;
        if ((urange % 2) == 0) std::iter_swap(i++, first + legacyUniform(g, 0, 1));
        while (i != last) {
            const unsigned long swap_range = (unsigned long)(i - first) + 1;
            const unsigned long b1 = swap_range + 1;
            const unsigned long x = legacyUniform(g, 0, swap_range * b1 - 1);
            std::iter_swap(i++, first + x / b1);
            std::iter_swap(i++, first + x % b1);
        }
        return;
    }
    for (It it = first + 1; it != last; ++it)
        std::iter_swap(it, first + legacyUniform(g, 0, (unsigned long)(it - first)));
}
