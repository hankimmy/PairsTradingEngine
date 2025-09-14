#include <gtest/gtest.h>
#include <filesystem>
#include <string>

#include "ohlcv/csv_reader.hpp"
#include "pairs/model.hpp"

using ohlcv::read_close_only;
using pairs::Series;
using pairs::EpochMin;

TEST(CSVReader_ALNY_File, ExactCloseValues) {
    const std::filesystem::path path = std::filesystem::current_path() / "data" / "ALNY_ohlcv.csv";
    Series s = read_close_only(path.string());

    // Check some representative closes exactly
    EXPECT_DOUBLE_EQ(s.close[0], 432.52);      // 04:35:00
    EXPECT_DOUBLE_EQ(s.close[1], 430.01);      // 04:40:00
    EXPECT_DOUBLE_EQ(s.close[2], 434.90);      // 06:55:00
    EXPECT_DOUBLE_EQ(s.close[3], 431.27);      // 08:25:00
    EXPECT_DOUBLE_EQ(s.close[8], 434.52);      // 09:30:00
    EXPECT_DOUBLE_EQ(s.close[15], 434.35);     // 10:05:00
    EXPECT_DOUBLE_EQ(s.close[18], 436.165);    // 10:20:00
    EXPECT_DOUBLE_EQ(s.close[26], 435.90);     // 11:00:00
    EXPECT_DOUBLE_EQ(s.close[32], 435.76);     // 11:30:00
}

TEST(CSVReader_ALNY_File, ExactEpochMinutes) {
    const std::filesystem::path path = std::filesystem::current_path() / "data" / "ALNY_ohlcv.csv";
    Series s = read_close_only(path.string());

    // Hard-coded expected epoch minutes UTC
    EXPECT_EQ(s.t_min[0],  29252435); // 2025-08-14 04:35:00
    EXPECT_EQ(s.t_min[1],  29252440); // 04:40
    EXPECT_EQ(s.t_min[8],  29252730); // 09:30
    EXPECT_EQ(s.t_min[26], 29252820); // 11:00
}

TEST(CSVReader_ALNY_File, MonotoneTimestamps) {
    const std::filesystem::path path = std::filesystem::current_path() / "data" / "ALNY_ohlcv.csv";
    Series s = read_close_only(path.string());

    for (std::size_t i = 1; i < s.n; ++i) {
        EXPECT_LT(s.t_min[i-1], s.t_min[i]) << "non-monotone at row " << i;
    }
}
