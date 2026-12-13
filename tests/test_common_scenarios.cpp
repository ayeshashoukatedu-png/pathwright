// Edge cases from the specification, run against every algorithm.
#include "support/TestSupport.h"

using namespace pathcore;
using pathcore::fixtures::isValidPath;
using pathcore::fixtures::parseGrid;

class AllAlgorithms : public ::testing::TestWithParam<AlgorithmId> {
protected:
    const SearchAlgorithm& algo() const { return algorithm(GetParam()); }
};

INSTANTIATE_TEST_SUITE_P(Scenarios, AllAlgorithms,
                         ::testing::Values(AlgorithmId::Dijkstra, AlgorithmId::AStar, AlgorithmId::BFS, AlgorithmId::DFS),
                         [](const auto& info) { return std::string(info.param == AlgorithmId::AStar ? "AStar" : toString(info.param)); });

TEST_P(AllAlgorithms, EmptyGridFindsValidPath) {
    const auto f = parseGrid({"S.......", "........", "........", ".......G"});
    for (bool diagonal : {false, true}) {
        const GridGraph g(f.grid, {diagonal});
        const SearchQuery q{f.start, f.goal};
        const auto r = algo().search(g, q);
        ASSERT_EQ(r.status, SearchStatus::Found);
        EXPECT_TRUE(isValidPath(g, q, r));
    }
}

TEST_P(AllAlgorithms, StartEqualsGoal) {
    const Grid grid = *Grid::create(4, 4).grid;
    const GridGraph g(grid, {false});
    const auto r = algo().search(g, {{2, 1}, {2, 1}});
    ASSERT_EQ(r.status, SearchStatus::Found);
    EXPECT_EQ(r.path, (std::vector<NodeId>{grid.id({2, 1})}));
    EXPECT_EQ(r.cost, 0.0);
    EXPECT_EQ(r.stats.expanded, 1u);
}

TEST_P(AllAlgorithms, BlockedPathIsUnreachable) {
    const auto f = parseGrid({"S.#..", "..#..", "..#.G"});
    const GridGraph g(f.grid, {true});
    const auto r = algo().search(g, {f.start, f.goal});
    EXPECT_EQ(r.status, SearchStatus::Unreachable);
    EXPECT_TRUE(r.path.empty());
    EXPECT_EQ(r.stats.expanded, 6u) << "exhausts exactly the start's reachable region";
    EXPECT_FALSE(r.optimalityGuaranteed);
}

TEST_P(AllAlgorithms, DiagonalWallGapIsNotPassable) {
    const auto f = parseGrid({"S#", "#G"});
    const GridGraph g(f.grid, {true});
    EXPECT_EQ(algo().search(g, {f.start, f.goal}).status, SearchStatus::Unreachable);
}

TEST_P(AllAlgorithms, InvalidCoordinatesAreRejected) {
    const Grid grid = *Grid::create(3, 3).grid;
    const GridGraph g(grid, {false});
    EXPECT_EQ(algo().search(g, {{-1, 0}, {2, 2}}).error, ErrorCode::StartOutOfBounds);
    EXPECT_EQ(algo().search(g, {{0, 0}, {3, 0}}).error, ErrorCode::GoalOutOfBounds);
    EXPECT_EQ(algo().search(g, {{0, 0}, {0, 99}}).status, SearchStatus::InvalidInput);
}

TEST_P(AllAlgorithms, EndpointsOnWallsAreRejected) {
    const auto f = parseGrid({"#.", ".#"});
    const GridGraph g(f.grid, {false});
    EXPECT_EQ(algo().search(g, {{0, 0}, {1, 0}}).error, ErrorCode::StartIsWall);
    EXPECT_EQ(algo().search(g, {{1, 0}, {1, 1}}).error, ErrorCode::GoalIsWall);
}

TEST_P(AllAlgorithms, SingleCellGrid) {
    const Grid grid = *Grid::create(1, 1).grid;
    const GridGraph g(grid, {true});
    EXPECT_EQ(algo().search(g, {{0, 0}, {0, 0}}).status, SearchStatus::Found);
}

TEST_P(AllAlgorithms, TracedAndUntracedRunsAgree) {
    const auto f = parseGrid({"S..#....", ".#.#.##.", ".#...#..", ".####.#.", "......#G"});
    const GridGraph g(f.grid, {true});
    const SearchQuery q{f.start, f.goal, HeuristicKind::Octile};
    Trace trace;
    const auto traced = algo().search(g, q, &trace);
    const auto plain = algo().search(g, q);
    EXPECT_EQ(traced.path, plain.path);
    EXPECT_EQ(traced.stats.expanded, plain.stats.expanded);
    EXPECT_EQ(traced.stats.generated, plain.stats.generated);
    EXPECT_EQ(traced.stats.peakSearchBytes, plain.stats.peakSearchBytes);
    EXPECT_EQ(fixtures::expansionOrder(trace).size(), traced.stats.expanded);
    EXPECT_EQ(trace.frontierSizes.size(), traced.stats.expanded);
    std::size_t discovers = trace.events.size() - traced.stats.expanded;
    EXPECT_EQ(discovers, traced.stats.discovered);
    EXPECT_EQ(fixtures::expansionOrder(trace).back(), f.grid.id(f.goal));
}

TEST_P(AllAlgorithms, RepeatedTracesAreIdentical) {
    const auto f = parseGrid({"S....", ".##..", "...#.", ".#..G"});
    const GridGraph g(f.grid, {false});
    Trace a, b;
    (void)algo().search(g, {f.start, f.goal}, &a);
    (void)algo().search(g, {f.start, f.goal}, &b);
    EXPECT_EQ(a.events, b.events);
}

TEST_P(AllAlgorithms, LargeGridCompletes) {
    Grid grid = *Grid::create(512, 512).grid;
    for (int r = 0; r < 500; ++r) grid.setWeight(grid.id(r, 256), kWall);  // long wall forces a detour
    const GridGraph g(grid, {true});
    const SearchQuery q{{0, 0}, {511, 511}};
    const auto r = algo().search(g, q);
    ASSERT_EQ(r.status, SearchStatus::Found);
    EXPECT_TRUE(isValidPath(g, q, r));
}

TEST_P(AllAlgorithms, StatsAreInternallyConsistent) {
    const auto f = parseGrid({"S..2....", ".##..#5.", "...#....", "3#..##.G"});
    const GridGraph g(f.grid, {true});
    const auto r = algo().search(g, {f.start, f.goal});
    const auto& s = r.stats;
    EXPECT_LE(s.expanded, s.discovered);
    EXPECT_LE(s.discovered, s.generated);
    EXPECT_EQ(s.frontierPops, s.expanded + s.stalePops);
    EXPECT_LE(s.maxFrontier, s.generated);
    EXPECT_GT(s.peakSearchBytes, 0u);
}
