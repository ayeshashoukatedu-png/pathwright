#include "support/TestSupport.h"

using namespace pathcore;
using pathcore::fixtures::isValidPath;
using pathcore::fixtures::parseGrid;

TEST(Dijkstra, AvoidsExpensiveCellWhenDetourIsCheaper) {
    const auto f = parseGrid({"S9G", "..."});
    const GridGraph g(f.grid, {false});
    const auto r = algorithm(AlgorithmId::Dijkstra).search(g, {f.start, f.goal});
    ASSERT_EQ(r.status, SearchStatus::Found);
    EXPECT_DOUBLE_EQ(r.cost, 4.0);  // down, right, right, up (4) beats entering the 9 (10)
    EXPECT_EQ(r.moves(), 4u);
    EXPECT_TRUE(r.optimalityGuaranteed);
}

TEST(Dijkstra, CrossesWeightWhenItIsCheapest) {
    const auto f = parseGrid({"S2G", "#.#"});
    const GridGraph g(f.grid, {false});
    const auto r = algorithm(AlgorithmId::Dijkstra).search(g, {f.start, f.goal});
    EXPECT_DOUBLE_EQ(r.cost, 3.0);
}

TEST(Dijkstra, DiagonalCostsSqrtTwo) {
    const Grid grid = *Grid::create(4, 4).grid;
    const GridGraph g(grid, {true});
    const auto r = algorithm(AlgorithmId::Dijkstra).search(g, {{0, 0}, {3, 3}});
    EXPECT_NEAR(r.cost, 3 * kSqrt2, 1e-12);
}

TEST(Dijkstra, MultipleShortestPathsReturnOptimalCost) {
    const auto f = parseGrid({"S...", "....", "...G"});
    const GridGraph g(f.grid, {false});
    const SearchQuery q{f.start, f.goal};
    const auto r = algorithm(AlgorithmId::Dijkstra).search(g, q);
    EXPECT_DOUBLE_EQ(r.cost, 5.0);  // ten optimal routes exist; any is acceptable
    EXPECT_TRUE(isValidPath(g, q, r));
}

TEST(Dijkstra, ExpandsInNondecreasingCostOrder) {
    const auto f = parseGrid({"S.3..", ".#.2.", "..5..", "2..#G"});
    const GridGraph g(f.grid, {true});
    Trace trace;
    (void)algorithm(AlgorithmId::Dijkstra).search(g, {f.start, f.goal}, &trace);
    const auto dist = fixtures::oracleDistances(g, f.grid.id(f.start), false);
    double previous = -1;
    for (NodeId n : fixtures::expansionOrder(trace)) {
        EXPECT_GE(dist[static_cast<std::size_t>(n)], previous - 1e-12);
        previous = dist[static_cast<std::size_t>(n)];
    }
}

TEST(Dijkstra, LazyDeletionRepushesImprovedNodes) {
    // The 3 is first reached diagonally (3*sqrt2 = 4.24), then improved orthogonally via (0,1): 1 + 3 = 4.
    const auto f = parseGrid({"S..", ".3.", "..G"});
    const GridGraph g(f.grid, {true});
    const auto r = algorithm(AlgorithmId::Dijkstra).search(g, {f.start, f.goal});
    EXPECT_GT(r.stats.generated, r.stats.discovered) << "an improved node is pushed again instead of decrease-key";
}
