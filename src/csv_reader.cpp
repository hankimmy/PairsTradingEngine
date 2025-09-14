// ohlcv/csv_reader.cpp
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>

#include <stdexcept>
#include <string_view>
#include <vector>
#include <algorithm>

#include "ohlcv/csv_reader.hpp"
#include "ohlcv/parse.hpp"
#include "pairs/model.hpp"

namespace {

// YYYY-MM-DD hh:mm:ss  -> epoch minutes UTC
// Pure integer path using days-from-civil
inline long long days_from_civil(int y, unsigned m, unsigned d) {
    y -= m <= 2;
    const int era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = static_cast<unsigned>(y - era * 400);
    const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return static_cast<long long>(era) * 146097 + static_cast<long long>(doe) - 719468;
}

inline pairs::EpochMin parse_epoch_min_utc_sv(std::string_view ts) {
    // Format: YYYY-MM-DD hh:mm:ss  no allocations
    // Assumes valid ASCII digits and separators
    auto to2 = [](char a, char b){ return (a - '0') * 10 + (b - '0'); };
    auto to4 = [&](int i){ return (ts[i]-'0')*1000 + (ts[i+1]-'0')*100 + (ts[i+2]-'0')*10 + (ts[i+3]-'0'); };

    const int Y  = to4(0);
    const int Mo = to2(ts[5], ts[6]);
    const int D  = to2(ts[8], ts[9]);
    const int h  = to2(ts[11], ts[12]);
    const int m  = to2(ts[14], ts[15]);
    // seconds exist at [17,18] but epoch minutes truncates them, same as timegm(...)/60

    const long long days = days_from_civil(Y, static_cast<unsigned>(Mo), static_cast<unsigned>(D));
    return static_cast<pairs::EpochMin>(days * 1440 + h * 60 + m);
}

struct MMap {
    int fd{-1};
    void* ptr{nullptr};
    size_t len{0};
    ~MMap() {
        if (ptr && len) ::munmap(ptr, len);
        if (fd >= 0) ::close(fd);
    }
};

inline MMap map_file(const std::string& path) {
    MMap mm;
    mm.fd = ::open(path.c_str(), O_RDONLY);
    if (mm.fd < 0) throw std::runtime_error("open failed for " + path);
    struct stat st{};
    if (::fstat(mm.fd, &st) != 0) throw std::runtime_error("fstat failed for " + path);
    mm.len = static_cast<size_t>(st.st_size);
    if (mm.len == 0) throw std::runtime_error("Empty CSV");
    mm.ptr = ::mmap(nullptr, mm.len, PROT_READ, MAP_PRIVATE, mm.fd, 0);
    if (mm.ptr == MAP_FAILED) throw std::runtime_error("mmap failed for " + path);
    return mm;
}

inline std::size_t count_char(const char* p, const char* e, char c) {
    std::size_t n = 0;
    while (p < e) {
        const void* hit = std::memchr(p, c, static_cast<size_t>(e - p));
        if (!hit) break;
        ++n;
        p = static_cast<const char*>(hit) + 1;
    }
    return n;
}

} // namespace

namespace ohlcv {

pairs::Series read_close_only(const std::string& path) {
    // map file
    MMap mm = map_file(path);
    const char* p = static_cast<const char*>(mm.ptr);
    const char* const end = p + mm.len;

    // read header line
    const void* hit = std::memchr(p, '\n', static_cast<size_t>(end - p));
    if (!hit) throw std::runtime_error("No header newline");
    const char* h_end = static_cast<const char*>(hit);
    // trim trailing '\r'
    if (h_end > p && *(h_end - 1) == '\r') --h_end;
    std::string_view header{p, static_cast<size_t>(h_end - p)};
    p = static_cast<const char*>(hit) + 1;

    // split header to find column indices
    std::vector<std::string_view> cols;
    csv::split_line(header, cols);
    for (auto& sv : cols) sv = csv::trim(sv);

    std::size_t itime = static_cast<std::size_t>(-1);
    std::size_t iclose = static_cast<std::size_t>(-1);
    for (std::size_t i = 0; i < cols.size(); ++i) {
        if (cols[i] == "timestamp") itime = i;
        else if (cols[i] == "close") iclose = i;
    }
    if (itime == static_cast<std::size_t>(-1)) throw std::runtime_error("missing column timestamp");
    if (iclose == static_cast<std::size_t>(-1)) throw std::runtime_error("missing column close");

    // pre-reserve using newline count as an upper bound
    const std::size_t approx_rows = 1 + count_char(p, end, '\n');
    pairs::Series out;
    out.reserve(std::max<std::size_t>(approx_rows, 4096));

    // parse rows
    std::vector<std::string_view> fields;
    while (p < end) {
        const char* line_start = p;
        const void* nl = std::memchr(p, '\n', static_cast<size_t>(end - p));
        const char* line_end = nl ? static_cast<const char*>(nl) : end;
        // trim CR
        if (line_end > line_start && *(line_end - 1) == '\r') --line_end;

        if (line_end == line_start) { // empty line
            p = nl ? static_cast<const char*>(nl) + 1 : end;
            continue;
        }

        std::string_view line{line_start, static_cast<size_t>(line_end - line_start)};
        csv::split_line(line, fields);
        if (fields.size() <= std::max(itime, iclose)) {
            p = nl ? static_cast<const char*>(nl) + 1 : end;
            continue;
        }

        std::string_view sv_ts    = csv::trim(fields[itime]);
        std::string_view sv_close = csv::trim(fields[iclose]);

        double c{};
        if (!csv::parse_double(sv_close, c)) {
            p = nl ? static_cast<const char*>(nl) + 1 : end;
            continue;
        }

        if (out.n == out.cap) out.reserve(out.cap ? out.cap * 2 : 4096);
        out.t_min[out.n] = parse_epoch_min_utc_sv(sv_ts);
        out.close[out.n] = c;
        ++out.n;

        p = nl ? static_cast<const char*>(nl) + 1 : end;
    }

    return out;
}

} // namespace ohlcv
