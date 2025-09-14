#pragma once
#include <cstdint>
#include <cstddef>
#include "ohlcv/align_utils.hpp"   // aligned_uptr, aligned_alloc_array

namespace pairs {

using EpochMin = std::int64_t;

struct Series {
    std::size_t n{0}, cap{0};
    ohlcv::aligned_uptr<EpochMin> t_min;  // minutes since epoch, UTC
    ohlcv::aligned_uptr<double>   close;  // close price

    void reserve(std::size_t m) {
        if (m <= cap) return;
        cap = m;
        t_min = ohlcv::aligned_alloc_array<EpochMin>(cap);
        close = ohlcv::aligned_alloc_array<double>(cap);
    }
};

struct BarPair {
    std::size_t n{0}, cap{0};
    ohlcv::aligned_uptr<EpochMin> t_min;
    ohlcv::aligned_uptr<double>   a_close;
    ohlcv::aligned_uptr<double>   b_close;

    void reserve(std::size_t m) {
        if (m <= cap) return;
        cap = m;
        t_min  = ohlcv::aligned_alloc_array<EpochMin>(cap);
        a_close= ohlcv::aligned_alloc_array<double>(cap);
        b_close= ohlcv::aligned_alloc_array<double>(cap);
    }
};

} // namespace pairs
