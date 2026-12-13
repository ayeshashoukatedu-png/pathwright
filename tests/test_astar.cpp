#include "support/TestSupport.h"

using namespace pathcore;
using pathcore::fixtures::isValidPath;
using pathcore::fixtures::parseGrid;

TEST(AStar, MatchesDijkstraCostWithAdmissibleHeuristic) {
    const auto f = parseGrid({"S..#......", ".#.#.###..", ".#...#.2..", ".####.#3#.", "......#..G"});
    for (bool diagonal : {false, true}) {
        const GridGraph g(f.grid, {diagonal});
        const auto d = algorithm(AlgorithmId::Dijkstra).search(g, {f.start, f.goal});
        for (HeuristicKind k : {HeuristicKind::Manhattan, HeuristicKind::Euclidean, HeuristicKind::Octile}) {
            if (!isAdmissible(k, diagonal)) continue;
            const SearchQuery q{f.start, f.goal, k};
            const auto a = algorithm(AlgorithmId::AStar).search(g, q);
            EXPECT_TRUE(isValidPath(g, q, a));
            EXPECT_NEAR(a.cost, d.cost, 1e-9);
            EXPECT_TRUE(a.optimalityGuaranteed);
            EXPECT_LE(a.stats.expanded, d.stats.expanded);
        }
    }
}

TEST(AStar, TieBreakingGoesStraightOnOpenGrid) {
    const Grid grid = *Grid::create(30, 30).grid;
    const GridGraph g(grid, {false});
    const auto r = algorithm(AlgorithmId::AStar).search(g, {{0, 0}, {29, 29}, HeuristicKind::Manhattan});
    EXPECT_EQ(r.stats.expanded, r.moves() + 1) << "larger-g tie-breaking expands only the path";
}

TEST(AStar, ManhattanWithDiagonalsIsFlaggedNotOptimal) {
    const Grid grid = *Grid::create(5, 5).grid;
    const GridGraph g(grid, {true});
    const auto r = algorithm(AlgorithmId::AStar).search(g, {{0, 0}, {4, 4}, HeuristicKind::Manhattan});
    EXPECT_EQ(r.status, SearchStatus::Found);
    EXPECT_FALSE(r.optimalityGuaranteed);
}

TEST(AStar, WeightedSearchIsBoundedAndFlagged) {
    const auto f = parseGrid({"S...#.....", ".##.#.###.", ".#..#...#.", ".#.###.#..", "...5...#.G"});
    const GridGraph g(f.grid, {true});
    const double optimal = algorithm(AlgorithmId::Dijkstra).search(g, {f.start, f.goal}).cost;
    const SearchQuery q{f.start, f.goal, HeuristicKind::Octile, 2.0};
    const auto r = algorithm(AlgorithmId::AStar).search(g, q);
    EXPECT_TRUE(isValidPath(g, q, r));
    EXPECT_LE(r.cost, 2.0 * optimal + 1e-9);
    EXPECT_FALSE(r.optimalityGuaranteed);
}

TEST(AStar, RejectsInvalidHeuristicWeight) {
    const Grid grid = *Grid::create(3, 3).grid;
    const GridGraph g(grid, {false});
    for (double w : {0.5, -1.0, std::numeric_limits<double>::infinity(), std::nan("")}) {
        const auto r = algorithm(AlgorithmId::AStar).search(g, {{0, 0}, {2, 2}, HeuristicKind::Octile, w});
        EXPECT_EQ(r.error, ErrorCode::InvalidHeuristicWeight);
    }
    // Other algorithms ignore the heuristic options entirely.
    const auto d = algorithm(AlgorithmId::Dijkstra).search(g, {{0, 0}, {2, 2}, HeuristicKind::Octile, 0.5});
    EXPECT_EQ(d.status, SearchStatus::Found);
}
