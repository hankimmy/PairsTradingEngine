#pragma once
#include <string_view>
#include <vector>
#include <charconv>
#include <fast_float/fast_float.h>

namespace ohlcv::csv {

inline void split_line(std::string_view line, std::vector<std::string_view>& out) {
    out.clear();
    std::size_t start = 0;
    while (start <= line.size()) {
        if (const std::size_t pos = line.find(',', start); pos == std::string_view::npos) {
            out.emplace_back(line.substr(start));
            break;
        } else {
            out.emplace_back(line.substr(start, pos - start));
            start = pos + 1;
        }
    }
}

inline std::string_view trim(const std::string_view s) {
    auto is_space = [](const unsigned char c){ return c==' ' || c=='\t' || c=='\r' || c=='\n'; };
    std::size_t b = 0, e = s.size();
    while (b < e && is_space(static_cast<unsigned char>(s[b]))) ++b;
    while (e > b && is_space(static_cast<unsigned char>(s[e-1]))) --e;
    return s.substr(b, e - b);
}

inline bool parse_u64(const std::string_view sv, std::uint64_t& out) {
    const char* f = sv.data();
    const char* l = f + sv.size();
    auto [ptr, ec] = std::from_chars(f, l, out, 10);
    return ec == std::errc() && ptr == l;
}

inline bool parse_double(const std::string_view sv, double& out) {
    const std::string s(sv);
    char* end = nullptr;
    out = std::strtod(s.c_str(), &end);
    return end && *end == '\0';
}


} // namespace ohlcv::csv
