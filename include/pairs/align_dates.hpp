#pragma once

#include "pairs/model.hpp"

namespace pairs {

// Skip a run of equal timestamps starting at i; return first index != t[i].
inline std::size_t skip_run(const EpochMin* __restrict t,
                            std::size_t n,
                            std::size_t i) noexcept {
    const EpochMin v = t[i];
    ++i;
    while (i < n && t[i] == v) ++i;
    return i;
}

// Count how many aligned points (last duplicate of each stamp) the merge will emit.
inline std::size_t count_aligned(const EpochMin* __restrict ta, std::size_t na,
                                 const EpochMin* __restrict tb, std::size_t nb) noexcept {
    std::size_t i = 0, j = 0, cnt = 0;
    while (i < na && j < nb) {
        const EpochMin a = ta[i];
        const EpochMin b = tb[j];
        if (a == b) {
            ++cnt;
            i = skip_run(ta, na, i);
            j = skip_run(tb, nb, j);
        } else if (a < b) {
            i = skip_run(ta, na, i);
        } else {
            j = skip_run(tb, nb, j);
        }
    }
    return cnt;
}

// Single allocation, linear writes, no temp index vectors.
inline BarPair align_pair_by_dates(const Series& A, const Series& B) {
    BarPair out;

    const EpochMin* __restrict ta = A.t_min.get();
    const EpochMin* __restrict tb = B.t_min.get();
    const double*   __restrict ca = A.close.get();
    const double*   __restrict cb = B.close.get();

    const std::size_t na = A.n;
    const std::size_t nb = B.n;

    // Reserve exactly once: number of aligned outputs.
    const std::size_t m = count_aligned(ta, na, tb, nb);
    out.reserve(m);

    std::size_t i = 0, j = 0;
    while (i < na && j < nb) {
        const EpochMin a = ta[i];
        const EpochMin b = tb[j];

        if (a == b) {
            // Get last indices of each duplicate run
            const std::size_t i2 = skip_run(ta, na, i);
            const std::size_t j2 = skip_run(tb, nb, j);
            const std::size_t ia = i2 - 1;
            const std::size_t jb = j2 - 1;

            // Linear, SoA writes — perfect for future SIMD downstream
            out.t_min[out.n]   = ta[ia];   // equals tb[jb]
            out.a_close[out.n] = ca[ia];
            out.b_close[out.n] = cb[jb];
            ++out.n;

            i = i2; j = j2;
        } else if (a < b) {
            i = skip_run(ta, na, i);
        } else {
            j = skip_run(tb, nb, j);
        }
    }
    return out;
}

} // namespace pairs
