#include "support/TestSupport.h"

#include <set>

#include "pathcore/MazeGenerator.h"
#include "pathcore/Random.h"

using namespace pathcore;

TEST(Random, IsDeterministicAndPortable) {
    Random a(123), b(123);
    for (int i = 0; i < 100; ++i) EXPECT_EQ(a.next(), b.next());
    // Pinned value: guards against accidental changes to the generator (reproducible seeds across releases).
    EXPECT_EQ(Random(0).next(), 0xE220A8397B1DCDAFull);
}

TEST(Random, BelowStaysInRangeAndCoversIt) {
    Random r(7);
    std::set<std::uint32_t> seen;
    for (int i = 0; i < 2000; ++i) {
        const auto v = r.below(6);
        ASSERT_LT(v, 6u);
        seen.insert(v);
    }
    EXPECT_EQ(seen.size(), 6u);
}

TEST(Maze, SameSeedSameGridDifferentSeedDifferentGrid) {
    const auto a = recursiveBacktrackerMaze(21, 31, 99);
    const auto b = recursiveBacktrackerMaze(21, 31, 99);
    const auto c = recursiveBacktrackerMaze(21, 31, 100);
    ASSERT_TRUE(a.grid && b.grid && c.grid);
    EXPECT_TRUE(std::equal(a.grid->cells().begin(), a.grid->cells().end(),
                    b.grid->cells().begin(), b.grid->cells().end()));
EXPECT_FALSE(std::equal(a.grid->cells().begin(), a.grid->cells().end(),
                        c.grid->cells().begin(), c.grid->cells().end()));
}

TEST(Maze, BacktrackerProducesAPerfectMaze) {
    for (std::uint64_t seed : {1ull, 2ull, 3ull}) {
        const Grid grid = *recursiveBacktrackerMaze(25, 41, seed).grid;
        const GridGraph g(grid, {false});
        int open = 0, edges = 0;
        NodeId first = kInvalidNode;
        for (NodeId n = 0; n < grid.size(); ++n) {
            if (grid.isWall(n)) continue;
            ++open;
            if (first == kInvalidNode) first = n;
            g.forEachNeighbor(n, [&](NodeId, double) { ++edges; });
        }
        edges /= 2;
        EXPECT_EQ(edges, open - 1) << "a spanning tree has exactly V-1 edges";
        const auto dist = fixtures::oracleDistances(g, first, true);
        for (NodeId n = 0; n < grid.size(); ++n)
            if (!grid.isWall(n)) EXPECT_TRUE(std::isfinite(dist[static_cast<std::size_t>(n)])) << "connected";
    }
}

TEST(Maze, RejectsTooSmallGrid) {
    EXPECT_EQ(recursiveBacktrackerMaze(2, 10, 1).error, ErrorCode::InvalidDimensions);
}

TEST(Scatter, DensityIsRoughlyRespected) {
    const Grid grid = *scatterObstacles(100, 100, {0.3, 0.2, 4}, 5).grid;
    int walls = 0, weighted = 0;
    for (NodeId n = 0; n < grid.size(); ++n) {
        walls += grid.isWall(n);
        weighted += grid.weight(n) == 4;
    }
    EXPECT_NEAR(walls / 10000.0, 0.3, 0.03);
    EXPECT_NEAR(weighted / 10000.0, 0.7 * 0.2, 0.03);
}
