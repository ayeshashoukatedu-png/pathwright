// Randomized differential testing against an independent Bellman-Ford oracle.
// Seeds are fixed, so failures are reproducible; the seed is printed on failure.
#include "support/TestSupport.h"

#include "pathcore/MazeGenerator.h"
#include "pathcore/Random.h"

using namespace pathcore;
using pathcore::fixtures::isValidPath;

namespace {

struct Case {
    Grid grid;
    SearchQuery query;
};

std::optional<Case> randomCase(std::uint64_t seed) {
    Random random(seed);
    const int rows = 2 + static_cast<int>(random.below(12));
    const int cols = 2 + static_cast<int>(random.below(12));
    const ScatterOptions options{0.1 + 0.3 * random.unit(), random.unit() < 0.5 ? 0.0 : 0.3,
                                 static_cast<CellWeight>(2 + random.below(8))};
    Grid grid = *scatterObstacles(rows, cols, options, seed ^ 0xABCDEFull).grid;
    std::vector<NodeId> open;
    for (NodeId n = 0; n < grid.size(); ++n)
        if (!grid.isWall(n)) open.push_back(n);
    if (open.empty()) return std::nullopt;
    const NodeId s = open[random.below(static_cast<std::uint32_t>(open.size()))];
    const NodeId t = open[random.below(static_cast<std::uint32_t>(open.size()))];
    const Coord start = grid.coord(s);
    const Coord goal = grid.coord(t);
    return Case{std::move(grid), {start, goal}};
}

constexpr int kCases = 1500;

}  // namespace

TEST(Differential, AllAlgorithmsAgreeWithOracle) {
    int checked = 0, reachable = 0, suboptimalManhattan = 0;
    for (std::uint64_t seed = 1; seed <= kCases; ++seed) {
        auto c = randomCase(seed);
        if (!c) continue;
        for (bool diagonal : {false, true}) {
            SCOPED_TRACE(::testing::Message() << "seed=" << seed << " diagonal=" << diagonal);
            const GridGraph g(c->grid, {diagonal});
            const NodeId goal = c->grid.id(c->query.goal);
            const double optimal = fixtures::oracleDistances(g, c->grid.id(c->query.start), false)[static_cast<std::size_t>(goal)];
            const double fewestMoves = fixtures::oracleDistances(g, c->grid.id(c->query.start), true)[static_cast<std::size_t>(goal)];
            const bool canReach = std::isfinite(optimal);
            reachable += canReach;
            ++checked;

            auto check = [&](AlgorithmId id, SearchQuery q) {
                const auto r = algorithm(id).search(g, q);
                if (!canReach) {
                    EXPECT_EQ(r.status, SearchStatus::Unreachable);
                    return r;
                }
                EXPECT_EQ(r.status, SearchStatus::Found);
                EXPECT_TRUE(isValidPath(g, q, r));
                EXPECT_GE(r.cost, optimal - 1e-9) << "no algorithm may beat the optimum";
                if (r.optimalityGuaranteed) EXPECT_NEAR(r.cost, optimal, 1e-9);
                return r;
            };

            const auto dijkstra = check(AlgorithmId::Dijkstra, c->query);
            if (canReach) EXPECT_TRUE(dijkstra.optimalityGuaranteed);

            for (HeuristicKind k : {HeuristicKind::Manhattan, HeuristicKind::Euclidean, HeuristicKind::Octile}) {
                SearchQuery q = c->query;
                q.heuristic = k;
                const auto r = check(AlgorithmId::AStar, q);
                if (canReach && isAdmissible(k, diagonal)) {
                    EXPECT_TRUE(r.optimalityGuaranteed);
                    EXPECT_LE(r.stats.expanded, dijkstra.stats.expanded + 0u)
                        << "with ties broken identically an admissible A* never needs more expansions here";
                }
                if (canReach && !isAdmissible(k, diagonal) && r.cost > optimal + 1e-9) ++suboptimalManhattan;
            }

            SearchQuery weighted = c->query;
            weighted.heuristicWeight = 1.5;
            const auto wa = check(AlgorithmId::AStar, weighted);
            if (canReach) EXPECT_LE(wa.cost, 1.5 * optimal + 1e-9) << "weighted A* bound";

            const auto bfs = check(AlgorithmId::BFS, c->query);
            if (canReach) EXPECT_EQ(static_cast<double>(bfs.moves()), fewestMoves);

            (void)check(AlgorithmId::DFS, c->query);
        }
    }
    EXPECT_GT(reachable, checked / 2) << "generator should produce mostly solvable cases";
    RecordProperty("cases", checked);
    RecordProperty("manhattan_diagonal_suboptimal", suboptimalManhattan);
    std::printf("[ differential ] %d configurations, %d reachable, %d inadmissible-heuristic suboptimal results observed\n",
                checked, reachable, suboptimalManhattan);
}
