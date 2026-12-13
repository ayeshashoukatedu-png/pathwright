#include "support/TestSupport.h"

#include <array>

#include "pathcore/Benchmark.h"

using namespace pathcore;

TEST(Benchmark, QuantileInterpolates) {
    EXPECT_DOUBLE_EQ(quantile({5, 1, 3}, 0.5), 3.0);
    EXPECT_DOUBLE_EQ(quantile({1, 2, 3, 4}, 0.5), 2.5);
    EXPECT_DOUBLE_EQ(quantile({1, 2, 3, 4}, 0.25), 1.75);
    EXPECT_DOUBLE_EQ(quantile({}, 0.5), 0.0);
}

TEST(Benchmark, ProducesTimingAndDeterministicStats) {
    const Grid grid = *Grid::create(40, 40).grid;
    const GridGraph g(grid, {true});
    const SearchQuery q{{0, 0}, {39, 39}};
    constexpr std::array ids{AlgorithmId::Dijkstra, AlgorithmId::AStar};
    const BenchmarkConfig config{1, 5, 200.0, 1 << 12};
    const auto entries = runBenchmark(g, q, ids, config);
    ASSERT_EQ(entries.size(), 2u);
    for (const auto& e : entries) {
        EXPECT_EQ(e.timing.samples, 5);
        EXPECT_GT(e.timing.runsPerSample, 0);
        EXPECT_GT(e.timing.medianMicros, 0.0);
        EXPECT_LE(e.timing.minMicros, e.timing.medianMicros);
        EXPECT_LE(e.timing.p25Micros, e.timing.medianMicros);
        EXPECT_LE(e.timing.medianMicros, e.timing.p75Micros);
        EXPECT_EQ(e.result.stats.expanded, algorithm(e.algorithm).search(g, q).stats.expanded);
    }
}

TEST(Benchmark, InvalidQueryIsReportedWithoutTiming) {
    const Grid grid = *Grid::create(4, 4).grid;
    const GridGraph g(grid, {false});
    constexpr std::array ids{AlgorithmId::BFS};
    const auto entries = runBenchmark(g, {{0, 0}, {9, 9}}, ids, {});
    ASSERT_EQ(entries.size(), 1u);
    EXPECT_EQ(entries[0].result.status, SearchStatus::InvalidInput);
    EXPECT_EQ(entries[0].timing.samples, 0);
}
