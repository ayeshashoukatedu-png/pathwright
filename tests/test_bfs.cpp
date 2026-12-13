#include "support/TestSupport.h"

using namespace pathcore;
using pathcore::fixtures::isValidPath;
using pathcore::fixtures::parseGrid;

TEST(BFS, FindsFewestMovesOnUnweightedGrid) {
    const auto f = parseGrid({"S.#....", "..#.##.", "....#.G"});
    const GridGraph g(f.grid, {false});
    const SearchQuery q{f.start, f.goal};
    const auto r = algorithm(AlgorithmId::BFS).search(g, q);
    const auto oracle = fixtures::oracleDistances(g, f.grid.id(f.start), true);
    EXPECT_TRUE(isValidPath(g, q, r));
    EXPECT_EQ(static_cast<double>(r.moves()), oracle[static_cast<std::size_t>(f.grid.id(f.goal))]);
    EXPECT_TRUE(r.optimalityGuaranteed);
}

TEST(BFS, IgnoresWeightsSoCostCanBeWorseThanDijkstra) {
    const auto f = parseGrid({"S9G", "..."});
    const GridGraph g(f.grid, {false});
    const auto bfs = algorithm(AlgorithmId::BFS).search(g, {f.start, f.goal});
    const auto dij = algorithm(AlgorithmId::Dijkstra).search(g, {f.start, f.goal});
    EXPECT_EQ(bfs.moves(), 2u);
    EXPECT_DOUBLE_EQ(bfs.cost, 10.0);
    EXPECT_DOUBLE_EQ(dij.cost, 4.0);
    EXPECT_FALSE(bfs.optimalityGuaranteed);
}

TEST(BFS, DiagonalsBreakCostOptimality) {
    const Grid grid = *Grid::create(4, 4).grid;
    const GridGraph g(grid, {true});
    EXPECT_FALSE(algorithm(AlgorithmId::BFS).search(g, {{0, 0}, {3, 1}}).optimalityGuaranteed);
}

TEST(BFS, ExpandsLayerByLayer) {
    const auto f = parseGrid({"S...#", ".#...", "...#G"});
    const GridGraph g(f.grid, {false});
    Trace trace;
    (void)algorithm(AlgorithmId::BFS).search(g, {f.start, f.goal}, &trace);
    const auto hops = fixtures::oracleDistances(g, f.grid.id(f.start), true);
    double previous = 0;
    for (NodeId n : fixtures::expansionOrder(trace)) {
        EXPECT_GE(hops[static_cast<std::size_t>(n)], previous);
        previous = hops[static_cast<std::size_t>(n)];
    }
}

TEST(BFS, NeverGeneratesDuplicates) {
    const Grid grid = *Grid::create(20, 20).grid;
    const GridGraph g(grid, {true});
    const auto r = algorithm(AlgorithmId::BFS).search(g, {{0, 0}, {19, 19}});
    EXPECT_EQ(r.stats.generated, r.stats.discovered);
    EXPECT_EQ(r.stats.stalePops, 0u);
}
