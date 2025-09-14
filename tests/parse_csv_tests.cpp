#include <gtest/gtest.h>
#include <vector>
#include <string>
#include <utility>
#include <ctime>
#include <optional>
#include <algorithm>

#include "pairs/model.hpp"
#include "pairs/align_dates.hpp"

using pairs::Series;
using pairs::BarPair;
using pairs::EpochMin;

static EpochMin to_epoch_min_utc(const std::string& ts) {
    int Y=0,M=0,D=0,h=0,m=0,s=0;
    std::sscanf(ts.c_str(), "%d-%d-%d %d:%d:%d", &Y,&M,&D,&h,&m,&s);
    std::tm t{}; t.tm_year = Y-1900; t.tm_mon = M-1; t.tm_mday = D;
    t.tm_hour = h; t.tm_min = m; t.tm_sec = s;
    time_t sec = timegm(&t); // POSIX; on Windows use _mkgmtime
    return static_cast<EpochMin>(sec / 60);
}

static Series make_series(const std::vector<std::pair<std::string,double>>& rows) {
    Series S;
    S.reserve(rows.size());
    for (const auto& [ts, c] : rows) {
        if (S.n == S.cap) S.reserve(S.cap ? S.cap * 2 : 32);
        S.t_min[S.n]  = to_epoch_min_utc(ts);
        S.close[S.n]  = c;
        ++S.n;
    }
    return S;
}

TEST(AlignDates, IntersectionAndValues_ALNY_BIIB) {
    auto ALNY = make_series({
        {"2025-08-14 08:25:00", 431.27},
        {"2025-08-14 08:30:00", 431.51},
        {"2025-08-14 08:55:00", 441.17},
        {"2025-08-14 09:20:00", 431.00},
        {"2025-08-14 09:25:00", 431.51},
        {"2025-08-14 09:30:00", 434.52},
        {"2025-08-14 09:35:00", 434.00},
        {"2025-08-14 09:40:00", 431.63},
        {"2025-08-14 09:45:00", 432.93},
        {"2025-08-14 10:00:00", 433.71},
        {"2025-08-14 12:40:00", 439.15},
        {"2025-08-14 16:00:00", 442.73},
    });

    auto BIIB = make_series({
        {"2025-08-14 08:20:00", 134.70},
        {"2025-08-14 08:30:00", 133.54},
        {"2025-08-14 08:35:00", 133.59},
        {"2025-08-14 08:45:00", 134.00},
        {"2025-08-14 08:50:00", 134.00},
        {"2025-08-14 08:55:00", 134.95},
        {"2025-08-14 09:20:00", 134.56},
        {"2025-08-14 09:25:00", 134.55},
        {"2025-08-14 09:30:00", 133.12},
        {"2025-08-14 09:35:00", 132.40},
        {"2025-08-14 09:40:00", 132.94},
        {"2025-08-14 09:45:00", 132.96},
        {"2025-08-14 10:00:00", 133.79},
        {"2025-08-14 12:40:00", 134.21},
        {"2025-08-14 16:00:00", 134.94},
    });

    std::vector<std::size_t> ia, ib;
    pairs::align_dates_indices(ALNY.t_min.get(), ALNY.n, BIIB.t_min.get(), BIIB.n, ia, ib);

    const std::vector<std::string> expected_stamps = {
        "2025-08-14 08:30:00",
        "2025-08-14 08:55:00",
        "2025-08-14 09:20:00",
        "2025-08-14 09:25:00",
        "2025-08-14 09:30:00",
        "2025-08-14 09:35:00",
        "2025-08-14 09:40:00",
        "2025-08-14 09:45:00",
        "2025-08-14 10:00:00",
        "2025-08-14 12:40:00",
        "2025-08-14 16:00:00",
    };
    ASSERT_EQ(ia.size(), expected_stamps.size());
    ASSERT_EQ(ib.size(), expected_stamps.size());

    auto stamp_to_min = [](const std::string& s){ return to_epoch_min_utc(s); };
    {
        auto t = stamp_to_min("2025-08-14 09:30:00");
        bool found=false;
        for (size_t k=0;k<ia.size();++k) {
            if (ALNY.t_min[ia[k]] == t && BIIB.t_min[ib[k]] == t) {
                EXPECT_DOUBLE_EQ(ALNY.close[ia[k]], 434.52);
                EXPECT_DOUBLE_EQ(BIIB.close[ib[k]], 133.12);
                found=true; break;
            }
        }
        EXPECT_TRUE(found);
    }
    // 12:40
    {
        auto t = stamp_to_min("2025-08-14 12:40:00");
        bool found=false;
        for (size_t k=0;k<ia.size();++k) {
            if (ALNY.t_min[ia[k]] == t && BIIB.t_min[ib[k]] == t) {
                EXPECT_DOUBLE_EQ(ALNY.close[ia[k]], 439.15);
                EXPECT_DOUBLE_EQ(BIIB.close[ib[k]], 134.21);
                found=true; break;
            }
        }
        EXPECT_TRUE(found);
    }

    BarPair P = pairs::align_pair_by_dates(ALNY, BIIB);
    ASSERT_EQ(P.n, expected_stamps.size());

    EXPECT_EQ(P.t_min[0], to_epoch_min_utc("2025-08-14 08:30:00"));
    EXPECT_DOUBLE_EQ(P.a_close[0], 431.51);
    EXPECT_DOUBLE_EQ(P.b_close[0], 133.54);
    {
        EpochMin t = to_epoch_min_utc("2025-08-14 09:30:00");
        bool found=false;
        for (std::size_t k=0;k<P.n;++k) {
            if (P.t_min[k] == t) {
                EXPECT_DOUBLE_EQ(P.a_close[k], 434.52);
                EXPECT_DOUBLE_EQ(P.b_close[k], 133.12);
                found=true; break;
            }
        }
        EXPECT_TRUE(found);
    }

    EXPECT_EQ(P.t_min[P.n-1], to_epoch_min_utc("2025-08-14 16:00:00"));
    EXPECT_DOUBLE_EQ(P.a_close[P.n-1], 442.73);
    EXPECT_DOUBLE_EQ(P.b_close[P.n-1], 134.94);
}

TEST(AlignDates, Duplicates_LastOccurrenceWins) {
    // Same timestamp duplicated; we expect aligner to pick the *last* entry per stream.
    const auto A = make_series({
        {"2025-08-14 09:30:00", 100.0},
        {"2025-08-14 09:30:00", 101.0}, // duplicate, later row (should win)
        {"2025-08-14 09:35:00", 102.0},
    });
    const auto B = make_series({
        {"2025-08-14 09:30:00", 200.0},
        {"2025-08-14 09:30:00", 201.0}, // duplicate, later row (should win)
        {"2025-08-14 09:40:00", 202.0},
    });

    std::vector<std::size_t> ia, ib;
    pairs::align_dates_indices(A.t_min.get(), A.n, B.t_min.get(), B.n, ia, ib);
    ASSERT_EQ(ia.size(), 1u);
    ASSERT_EQ(ib.size(), 1u);

    // Indices should refer to the last duplicate at 09:30:00 in each
    EXPECT_DOUBLE_EQ(A.close[ia[0]], 101.0);
    EXPECT_DOUBLE_EQ(B.close[ib[0]], 201.0);

    // BarPair should reflect the same
    const auto P = pairs::align_pair_by_dates(A, B);
    ASSERT_EQ(P.n, 1u);
    EXPECT_DOUBLE_EQ(P.a_close[0], 101.0);
    EXPECT_DOUBLE_EQ(P.b_close[0], 201.0);
}
