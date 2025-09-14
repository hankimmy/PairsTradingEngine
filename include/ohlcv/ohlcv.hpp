#pragma once
#include <cstdint>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>
#include "align_utils.hpp"

namespace ohlcv {

struct Ohlcv {
    alignas(kCacheLine) std::size_t size{0};
    std::size_t capacity{0};

    aligned_uptr<double> open;
    aligned_uptr<double> high;
    aligned_uptr<double> low;
    aligned_uptr<double> close;
    aligned_uptr<std::uint64_t> volume;

    std::vector<std::string> timestamp;

    void reserve(std::size_t n) {
        if (n <= capacity) return;
        capacity = n;

        auto o = aligned_alloc_array<double>(capacity);
        auto h = aligned_alloc_array<double>(capacity);
        auto l = aligned_alloc_array<double>(capacity);
        auto c = aligned_alloc_array<double>(capacity);
        auto v = aligned_alloc_array<std::uint64_t>(capacity);

        if (size) {
            std::memcpy(o.get(), open.get(),  size * sizeof(double));
            std::memcpy(h.get(), high.get(),  size * sizeof(double));
            std::memcpy(l.get(), low.get(),   size * sizeof(double));
            std::memcpy(c.get(), close.get(), size * sizeof(double));
            std::memcpy(v.get(), volume.get(),size * sizeof(std::uint64_t));
        }

        open  = std::move(o);
        high  = std::move(h);
        low   = std::move(l);
        close = std::move(c);
        volume= std::move(v);
        timestamp.reserve(capacity);
    }

    void push_back(std::string_view ts, double o, double h, double l, double c, std::uint64_t v) {
        if (size == capacity) reserve(capacity ? capacity * 2 : 4096);
        open[size]  = o;
        high[size]  = h;
        low[size]   = l;
        close[size] = c;
        volume[size]= v;
        timestamp.emplace_back(ts);
        ++size;
    }
};

} // namespace ohlcv
