// ohlcv/parse.hpp
#pragma once
#include <string_view>
#include <vector>
#include <charconv>
#include <fast_float/fast_float.h>

namespace ohlcv::csv {

inline std::string_view trim(std::string_view s) {
    auto is_space = [](unsigned char c){ return c==' ' || c=='\t' || c=='\r' || c=='\n'; };
    std::size_t b = 0, e = s.size();
    while (b < e && is_space(static_cast<unsigned char>(s[b]))) ++b;
    while (e > b && is_space(static_cast<unsigned char>(s[e-1]))) --e;
    return s.substr(b, e - b);
}

// SIMD-backed delimiter scan via libc memchr on Apple Silicon
// Assumes no quotes or escapes in the CSV line
inline void split_line(std::string_view line, std::vector<std::string_view>& out) {
    out.clear();
    if (out.capacity() < 8) out.reserve(8);  // typical OHLCV column count

    const char* p = line.data();
    const char* const end = p + line.size();
    const char* start = p;

    while (p <= end) {
        const std::size_t remaining = static_cast<std::size_t>(end - p);
        const void* hit = remaining ? std::memchr(p, ',', remaining) : nullptr;
        if (!hit) {
            // last field
            out.emplace_back(start, static_cast<std::size_t>(end - start));
            break;
        }
        const char* q = static_cast<const char*>(hit);
        out.emplace_back(start, static_cast<std::size_t>(q - start));
        p = q + 1;
        start = p;
    }
}

// Parse unsigned 64-bit integer from ascii without allocations
inline bool parse_u64(std::string_view sv, std::uint64_t& out) {
    const char* f = sv.data();
    const char* l = f + sv.size();
    auto [ptr, ec] = std::from_chars(f, l, out, 10);
    return ec == std::errc{} && ptr == l;
}

// Fast ASCII→double using fast_float, no locale and no heap
inline bool parse_double(std::string_view sv, double& out) {
    const char* f = sv.data();
    const char* l = f + sv.size();
    auto [ptr, ec] = fast_float::from_chars(f, l, out);
    return ec == std::errc{} && ptr == l;
}

// Tight next-field helper for scanning a buffer without constructing a full line first
// Stops at ',' or '\n' or end, returns view and advances p
inline std::string_view next_field(const char*& p, const char* const end) {
    const char* s = p;
    while (p < end && *p != ',' && *p != '\n' && *p != '\r') ++p;
    const std::string_view sv{s, static_cast<std::size_t>(p - s)};
    if (p < end && *p == ',') ++p;
    return sv;
}

// Optional fast line splitter using memchr for '\n' if you parse big mapped buffers
inline void split_lines(std::string_view buf, std::vector<std::string_view>& lines) {
    lines.clear();
    const char* p = buf.data();
    const char* const end = p + buf.size();
    const char* start = p;
    while (p < end) {
        const std::size_t remaining = static_cast<std::size_t>(end - p);
        const void* hit = std::memchr(p, '\n', remaining);
        if (!hit) break;
        const char* q = static_cast<const char*>(hit);
        // trim trailing '\r' if present
        const bool has_cr = q > start && *(q - 1) == '\r';
        const std::size_t len = static_cast<std::size_t>(q - start) - static_cast<std::size_t>(has_cr);
        lines.emplace_back(start, len);
        p = q + 1;
        start = p;
    }
    if (start < end) lines.emplace_back(start, static_cast<std::size_t>(end - start));
}

} // namespace ohlcv::csv
