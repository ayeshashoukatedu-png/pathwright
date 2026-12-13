#include "support/TestSupport.h"

#include "pathcore/Heuristics.h"

using namespace pathcore;

TEST(Heuristics, KnownValues) {
    EXPECT_DOUBLE_EQ(heuristicDistance(HeuristicKind::Manhattan, 3, -4), 7.0);
    EXPECT_DOUBLE_EQ(heuristicDistance(HeuristicKind::Euclidean, 3, -4), 5.0);
    EXPECT_DOUBLE_EQ(heuristicDistance(HeuristicKind::Octile, 3, -4), 4.0 + (kSqrt2 - 1.0) * 3.0);
}

TEST(Heuristics, AdmissibilityMatrix) {
    EXPECT_TRUE(isAdmissible(HeuristicKind::Manhattan, false));
    EXPECT_FALSE(isAdmissible(HeuristicKind::Manhattan, true));
    EXPECT_TRUE(isAdmissible(HeuristicKind::Euclidean, true));
    EXPECT_TRUE(isAdmissible(HeuristicKind::Octile, true));
    EXPECT_TRUE(isAdmissible(HeuristicKind::Octile, false));
}

TEST(Heuristics, OctileIsExactOnOpenUnitGridWithDiagonals) {
    const Grid grid = *Grid::create(9, 9).grid;
    const GridGraph g(grid, {true});
    const auto dist = fixtures::oracleDistances(g, 0, false);
    for (NodeId n = 0; n < grid.size(); ++n) {
        const Coord c = grid.coord(n);
        EXPECT_NEAR(heuristicDistance(HeuristicKind::Octile, c.row, c.col), dist[static_cast<std::size_t>(n)], 1e-9);
    }
}

TEST(Heuristics, AdmissibleHeuristicsNeverOverestimateOnWeightedGrid) {
    const auto f = fixtures::parseGrid({"S.5..", ".#.9.", "..3..", "7.#..", "....G"});
    for (bool diagonal : {false, true}) {
        const GridGraph g(f.grid, {diagonal});
        // Costs measured from the goal: any route between two cells costs at least its
        // geometric length in either direction, because every weight is >= 1.
        const auto toGoal = fixtures::oracleDistances(g, f.grid.id(f.goal), false);
        for (HeuristicKind k : {HeuristicKind::Manhattan, HeuristicKind::Euclidean, HeuristicKind::Octile}) {
            if (!isAdmissible(k, diagonal)) continue;
            for (NodeId n = 0; n < f.grid.size(); ++n) {
                if (f.grid.isWall(n)) continue;
                const Coord c = f.grid.coord(n);
                const double h = heuristicDistance(k, c.row - f.goal.row, c.col - f.goal.col);
                // Every path costs at least its geometric length because weights are >= 1.
                EXPECT_LE(h, toGoal[static_cast<std::size_t>(n)] + 1e-9);
            }
        }
    }
}
