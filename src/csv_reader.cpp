#include <fstream>

#include "ohlcv/csv_reader.hpp"
#include "ohlcv/parse.hpp"
#include "pairs/model.hpp"

namespace {

pairs::EpochMin parse_epoch_min_utc(const std::string& ts) {
    int Y=0, M=0, D=0, h=0, m=0, s=0;
    std::sscanf(ts.c_str(), "%d-%d-%d %d:%d:%d", &Y,&M,&D,&h,&m,&s);
    std::tm t{};
    t.tm_year = Y - 1900;
    t.tm_mon  = M - 1;
    t.tm_mday = D;
    t.tm_hour = h;
    t.tm_min  = m;
    t.tm_sec  = s;
    time_t sec = timegm(&t); // use timegm for UTC
    return static_cast<pairs::EpochMin>(sec / 60);
}

} // namespace

namespace ohlcv {
    pairs::Series read_close_only(const std::string &path) {
        std::ifstream fin(path);
        if (!fin.is_open()) throw std::runtime_error("Cannot open " + path);

        std::string header;
        if (!std::getline(fin, header)) throw std::runtime_error("Empty CSV");

        std::vector<std::string_view> cols;
        csv::split_line(header, cols);
        for (auto &sv: cols) sv = csv::trim(sv);

        std::unordered_map<std::string, std::size_t> idx;
        for (std::size_t i = 0; i < cols.size(); ++i)
            idx.emplace(std::string(cols[i]), i);

        auto need = [&](const char *k) {
            const auto it = idx.find(k);
            if (it == idx.end()) throw std::runtime_error(std::string("missing column ") + k);
            return it->second;
        };

        const std::size_t itime = need("timestamp");
        const std::size_t iclose = need("close");

        pairs::Series out;
        out.reserve(4096);

        std::string line;
        std::vector<std::string_view> f;
        while (std::getline(fin, line)) {
            if (line.empty()) continue;
            csv::split_line(line, f);
            if (f.size() <= std::max(itime, iclose)) continue;

            auto ts = std::string(csv::trim(f[itime]));
            auto sv_close = csv::trim(f[iclose]);

            double c{};
            if (!csv::parse_double(sv_close, c)) continue;

            if (out.n == out.cap) out.reserve(out.cap ? out.cap * 2 : 4096);
            out.t_min[out.n] = parse_epoch_min_utc(ts);
            out.close[out.n] = c;
            ++out.n;
        }
        return out;
    }


} // namespace ohlcv
