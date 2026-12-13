#include "support/TestSupport.h"

using namespace pathcore;
using pathcore::fixtures::isValidPath;
using pathcore::fixtures::parseGrid;

namespace {
// Textbook recursive DFS used as the reference for expansion order.
void recursiveDfs(const GridGraph& g, NodeId u, NodeId goal, std::vector<std::uint8_t>& visited,
                  std::vector<NodeId>& order, bool& found) {
    visited[static_cast<std::size_t>(u)] = 1;
    order.push_back(u);
    if (u == goal) {
        found = true;
        return;
    }
    std::vector<NodeId> next;
    g.forEachNeighbor(u, [&](NodeId v, double) { next.push_back(v); });
    for (NodeId v : next) {
        if (found) return;
        if (!visited[static_cast<std::size_t>(v)]) recursiveDfs(g, v, goal, visited, order, found);
    }
}
}  // namespace

TEST(DFS, ExpansionOrderMatchesRecursiveDefinition) {
    const auto f = parseGrid({"S..#..", ".#....", "...##.", "#.#..G"});
    for (bool diagonal : {false, true}) {
        const GridGraph g(f.grid, {diagonal});
        Trace trace;
        (void)algorithm(AlgorithmId::DFS).search(g, {f.start, f.goal}, &trace);
        std::vector<std::uint8_t> visited(static_cast<std::size_t>(f.grid.size()), 0);
        std::vector<NodeId> expected;
        bool found = false;
        recursiveDfs(g, f.grid.id(f.start), f.grid.id(f.goal), visited, expected, found);
        EXPECT_EQ(fixtures::expansionOrder(trace), expected);
    }
}

TEST(DFS, PathIsValidButNotNecessarilyShortest) {
    const Grid grid = *Grid::create(6, 6).grid;
    const GridGraph g(grid, {false});
    const SearchQuery q{{3, 0}, {3, 1}};  // goal is adjacent, but DFS heads north first
    const auto r = algorithm(AlgorithmId::DFS).search(g, q);
    EXPECT_TRUE(isValidPath(g, q, r));
    EXPECT_GT(r.moves(), 1u);
    EXPECT_FALSE(r.optimalityGuaranteed);
}

TEST(DFS, DeepSearchDoesNotOverflowTheStack) {
    // A serpentine corridor forces a DFS depth close to the cell count.
    Grid grid = *Grid::create(301, 301).grid;
    for (int r = 1; r < 301; r += 2)
        for (int c = 0; c < 301; ++c)
            if (c != ((r / 2) % 2 == 0 ? 300 : 0)) grid.setWeight(grid.id(r, c), kWall);
    const GridGraph g(grid, {false});
    const SearchQuery q{{0, 0}, {300, 300}};
    const auto r = algorithm(AlgorithmId::DFS).search(g, q);
    ASSERT_EQ(r.status, SearchStatus::Found);
    EXPECT_TRUE(isValidPath(g, q, r));
}
