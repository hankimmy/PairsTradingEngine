// tests/align_dates_tests.cpp
#include <gtest/gtest.h>
#include <vector>
#include <unordered_map>
#include <random>
#include <algorithm>

#include "pairs/align_dates.hpp"
#include "pairs/model.hpp"
#include "ohlcv/align_utils.hpp"

using pairs::Series;
using pairs::BarPair;
using pairs::EpochMin;

// Helpers
static Series make_series(const std::vector<EpochMin>& t,
                          const std::vector<double>& close) {
    Series s;
    s.reserve(t.size());
    s.n = t.size();
    for (std::size_t i = 0; i < t.size(); ++i) {
        s.t_min[i] = t[i];
        s.close[i] = close[i];
    }
    return s;
}

static std::vector<EpochMin> unique_sorted(const std::vector<EpochMin>& v) {
    std::vector<EpochMin> u = v;
    u.erase(std::unique(u.begin(), u.end()), u.end());
    return u;
}

// Reference: compute intersection of timestamps and take last duplicate from each side
static BarPair ref_align(const Series& A, const Series& B) {
    BarPair out;

    // Build last index per timestamp
    std::unordered_map<EpochMin, std::size_t> lastA, lastB;
    lastA.reserve(A.n);
    lastB.reserve(B.n);
    for (std::size_t i = 0; i < A.n; ++i) lastA[A.t_min[i]] = i;
    for (std::size_t j = 0; j < B.n; ++j) lastB[B.t_min[j]] = j;

    // Walk the sorted union and keep only keys present in both
    std::vector<EpochMin> tsA(A.n), tsB(B.n);
    for (std::size_t i = 0; i < A.n; ++i) tsA[i] = A.t_min[i];
    for (std::size_t j = 0; j < B.n; ++j) tsB[j] = B.t_min[j];
    tsA = unique_sorted(tsA);
    tsB = unique_sorted(tsB);

    std::vector<EpochMin> inter;
    inter.reserve(std::min(tsA.size(), tsB.size()));
    std::set_intersection(tsA.begin(), tsA.end(), tsB.begin(), tsB.end(),
                          std::back_inserter(inter));

    out.reserve(inter.size());
    for (EpochMin t : inter) {
        const std::size_t ia = lastA[t];
        const std::size_t ib = lastB[t];
        out.t_min[out.n]   = t;
        out.a_close[out.n] = A.close[ia];
        out.b_close[out.n] = B.close[ib];
        ++out.n;
    }
    return out;
}

TEST(AlignDates, BasicNoDuplicates) {
    auto A = make_series(
        {100, 105, 110, 115},
        {10.0, 10.5, 11.0, 11.5}
    );
    auto B = make_series(
        { 95, 105, 112, 115, 120},
        { 9.5, 10.7, 11.2, 11.6, 12.0}
    );

    BarPair out = pairs::align_pair_by_dates(A, B);

    ASSERT_EQ(out.n, 2u);
    EXPECT_EQ(out.t_min[0], 105);
    EXPECT_EQ(out.t_min[1], 115);
    EXPECT_DOUBLE_EQ(out.a_close[0], 10.5);
    EXPECT_DOUBLE_EQ(out.b_close[0], 10.7);
    EXPECT_DOUBLE_EQ(out.a_close[1], 11.5);
    EXPECT_DOUBLE_EQ(out.b_close[1], 11.6);
}

TEST(AlignDates, DuplicatesTakeLastFromEachSide) {
    auto A = make_series(
        {100, 100, 100, 110, 110, 120},
        {  9,   9.1, 9.2, 10.9, 11.0, 12.0}
    );
    auto B = make_series(
        { 90, 100, 100, 105, 110, 110, 110, 130},
        {  8,  8.9,  9.3, 10.4, 10.8, 10.95, 11.1,  13.0}
    );

    BarPair out = pairs::align_pair_by_dates(A, B);

    ASSERT_EQ(out.n, 2u);
    // For 100 use last in A (index 2) and last in B (index 2)
    EXPECT_EQ(out.t_min[0], 100);
    EXPECT_DOUBLE_EQ(out.a_close[0], 9.2);
    EXPECT_DOUBLE_EQ(out.b_close[0], 9.3);
    // For 110 use last in A (index 4) and last in B (index 6)
    EXPECT_EQ(out.t_min[1], 110);
    EXPECT_DOUBLE_EQ(out.a_close[1], 11.0);
    EXPECT_DOUBLE_EQ(out.b_close[1], 11.1);
}

TEST(AlignDates, NoOverlapGivesEmpty) {
    auto A = make_series(
        {100, 101, 102},
        { 10,  11,  12}
    );
    auto B = make_series(
        {200, 201, 202},
        { 20,  21,  22}
    );
    BarPair out = pairs::align_pair_by_dates(A, B);
    EXPECT_EQ(out.n, 0u);
}

TEST(AlignDates, PartialOverlapWithLeadingAndTrailing) {
    auto A = make_series(
        { 90, 100, 110, 120, 130},
        {  9,  10,  11,  12,  13}
    );
    auto B = make_series(
        { 80,  95, 100, 115, 120, 140},
        {  8,  9.5, 10.1, 11.5, 12.2, 14.0}
    );
    BarPair out = pairs::align_pair_by_dates(A, B);
    ASSERT_EQ(out.n, 2u);
    EXPECT_EQ(out.t_min[0], 100);
    EXPECT_EQ(out.t_min[1], 120);
    EXPECT_DOUBLE_EQ(out.a_close[0], 10.0);
    EXPECT_DOUBLE_EQ(out.b_close[0], 10.1);
    EXPECT_DOUBLE_EQ(out.a_close[1], 12.0);
    EXPECT_DOUBLE_EQ(out.b_close[1], 12.2);
}

TEST(AlignDates, EmptyInputs) {
    auto A = make_series({}, {});
    auto B = make_series({100, 110}, {10.0, 11.0});
    BarPair out1 = pairs::align_pair_by_dates(A, B);
    EXPECT_EQ(out1.n, 0u);

    auto C = make_series({100, 110}, {10.0, 11.0});
    auto D = make_series({}, {});
    BarPair out2 = pairs::align_pair_by_dates(C, D);
    EXPECT_EQ(out2.n, 0u);
}

TEST(AlignDates, LongDuplicateRuns) {
    // A has long run at 100, B has even longer run at 100 and at 105
    std::vector<EpochMin> ta, tb;
    std::vector<double> ca, cb;

    ta.insert(ta.end(), 50, 100);
    ca.insert(ca.end(), 50, 1.0);
    ta.insert(ta.end(), {105, 110, 115});
    ca.insert(ca.end(), {1.5, 2.0, 2.5});

    tb.insert(tb.end(), 80, 100);
    cb.insert(cb.end(), 80, 10.0);
    tb.insert(tb.end(), 30, 105);
    cb.insert(cb.end(), 30, 10.5);
    tb.push_back(115);
    cb.push_back(12.5);

    auto A = make_series(ta, ca);
    auto B = make_series(tb, cb);

    BarPair out = pairs::align_pair_by_dates(A, B);

    ASSERT_EQ(out.n, 3u);
    EXPECT_EQ(out.t_min[0], 100);
    EXPECT_DOUBLE_EQ(out.a_close[0], 1.0);
    EXPECT_DOUBLE_EQ(out.b_close[0], 10.0);   // last of B’s 100-run
    EXPECT_EQ(out.t_min[1], 105);
    EXPECT_DOUBLE_EQ(out.a_close[1], 1.5);
    EXPECT_DOUBLE_EQ(out.b_close[1], 10.5);   // last of B’s 105-run
    EXPECT_EQ(out.t_min[2], 115);
    EXPECT_DOUBLE_EQ(out.a_close[2], 2.5);
    EXPECT_DOUBLE_EQ(out.b_close[2], 12.5);
}

TEST(AlignDates, MatchesReferenceOnRandomData) {
    std::mt19937_64 rng(12345);
    std::uniform_int_distribution<int> step_dist(0, 3);      // allow duplicates via zero steps
    std::uniform_int_distribution<int> len_dist(200, 600);
    std::uniform_real_distribution<double> price_dist(5.0, 50.0);

    for (int trial = 0; trial < 30; ++trial) {
        const int na = len_dist(rng);
        const int nb = len_dist(rng);

        std::vector<EpochMin> ta, tb;
        ta.reserve(na);
        tb.reserve(nb);

        EpochMin curA = 1000;
        for (int i = 0; i < na; ++i) {
            curA += step_dist(rng);  // zero step creates duplicates
            ta.push_back(curA);
        }

        EpochMin curB = 1000;
        for (int i = 0; i < nb; ++i) {
            curB += step_dist(rng);
            tb.push_back(curB);
        }

        std::vector<double> ca(na), cb(nb);
        std::generate(ca.begin(), ca.end(), [&]{ return price_dist(rng); });
        std::generate(cb.begin(), cb.end(), [&]{ return price_dist(rng); });

        auto A = make_series(ta, ca);
        auto B = make_series(tb, cb);

        BarPair fast = pairs::align_pair_by_dates(A, B);
        BarPair ref  = ref_align(A, B);

        ASSERT_EQ(fast.n, ref.n) << "trial " << trial;
        for (std::size_t i = 0; i < fast.n; ++i) {
            EXPECT_EQ(fast.t_min[i], ref.t_min[i]) << "i=" << i;
            EXPECT_DOUBLE_EQ(fast.a_close[i], ref.a_close[i]) << "i=" << i;
            EXPECT_DOUBLE_EQ(fast.b_close[i], ref.b_close[i]) << "i=" << i;
        }
    }
}
