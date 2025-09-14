// include/pairs/align_dates.hpp
#pragma once
#include <cstddef>
#include <vector>
#include <algorithm>
#include "pairs/model.hpp"        // Series, BarPair, EpochMin

namespace pairs {

inline void align_dates_indices(const EpochMin* ta, std::size_t na,
                                const EpochMin* tb, std::size_t nb,
                                std::vector<std::size_t>& ia,
                                std::vector<std::size_t>& ib)
{
    ia.clear(); ib.clear();
    ia.reserve(std::min(na, nb));
    ib.reserve(std::min(na, nb));

    std::size_t i = 0, j = 0;
    while (i < na && j < nb) {
        const EpochMin a = ta[i];
        const EpochMin b = tb[j];

        if (a == b) {
            // Advance to the last duplicate for this stamp on each side
            std::size_t i2 = i + 1; while (i2 < na && ta[i2] == a) ++i2;
            std::size_t j2 = j + 1; while (j2 < nb && tb[j2] == b) ++j2;

            ia.push_back(i2 - 1);
            ib.push_back(j2 - 1);

            i = i2; j = j2;
        } else if (a < b) {
            const EpochMin t = a;
            do { ++i; } while (i < na && ta[i] == t); // skip dup block
        } else { // a > b
            const EpochMin t = b;
            do { ++j; } while (j < nb && tb[j] == t); // skip dup block
        }
    }
}

inline BarPair align_pair_by_dates(const Series& A, const Series& B)
{
    BarPair out;

    std::vector<std::size_t> ia, ib;
    align_dates_indices(A.t_min.get(), A.n, B.t_min.get(), B.n, ia, ib);

    const std::size_t m = ia.size();
    out.reserve(m);

    for (std::size_t k = 0; k < m; ++k) {
        const std::size_t i = ia[k];
        const std::size_t j = ib[k];

        if (out.n == out.cap) out.reserve(out.cap ? out.cap * 2 : 1024);
        out.t_min[out.n]   = A.t_min[i];   // same as B.t_min[j]
        out.a_close[out.n] = A.close[i];
        out.b_close[out.n] = B.close[j];
        ++out.n;
    }
    return out;
}

} // namespace pairs
