#include "support/TestSupport.h"

using namespace pathcore;

namespace {
std::vector<NodeId> neighbours(const GridGraph& g, NodeId n) {
    std::vector<NodeId> out;
    g.forEachNeighbor(n, [&](NodeId m, double) { out.push_back(m); });
    return out;
}
}  // namespace

TEST(GridGraph, FourWayOrderIsNorthEastSouthWest) {
    const Grid grid = *Grid::create(3, 3).grid;
    const GridGraph g(grid, {false});
    EXPECT_EQ(neighbours(g, 4), (std::vector<NodeId>{1, 5, 7, 3}));
}

TEST(GridGraph, EightWayAppendsDiagonalsInFixedOrder) {
    const Grid grid = *Grid::create(3, 3).grid;
    const GridGraph g(grid, {true});
    EXPECT_EQ(neighbours(g, 4), (std::vector<NodeId>{1, 5, 7, 3, 2, 8, 6, 0}));
}

TEST(GridGraph, NoCornerCutting) {
    const auto f = fixtures::parseGrid({".#", "S."});
    const GridGraph g(f.grid, {true});
    const NodeId start = f.grid.id(f.start);
    EXPECT_FALSE(g.isValidMove(start, f.grid.id({0, 1})));
    const auto list = neighbours(g, start);
    EXPECT_EQ(list, (std::vector<NodeId>{0, 3})) << "diagonal to (0,1) is a wall; no other diagonal exists";
}

TEST(GridGraph, DiagonalBlockedWhenOneSideIsWall) {
    const auto f = fixtures::parseGrid({"#G", "S."});
    const GridGraph g(f.grid, {true});
    EXPECT_FALSE(g.isValidMove(f.grid.id(f.start), f.grid.id(f.goal)));
}

TEST(GridGraph, StepCostUsesDestinationWeightAndGeometry) {
    const auto f = fixtures::parseGrid({"S5", ".3"});
    const GridGraph g(f.grid, {true});
    EXPECT_DOUBLE_EQ(g.stepCost(0, 1), 5.0);
    EXPECT_DOUBLE_EQ(g.stepCost(0, 3), 3.0 * kSqrt2);
    double viaVisitor = -1;
    g.forEachNeighbor(0, [&](NodeId n, double c) { if (n == 3) viaVisitor = c; });
    EXPECT_DOUBLE_EQ(viaVisitor, g.stepCost(0, 3));
}

TEST(GridGraph, VisitorAndIsValidMoveAgreeEverywhere) {
    const auto f = fixtures::parseGrid({"..#..", ".#...", "...#.", "#....", "..#.."});
    for (bool diagonal : {false, true}) {
        const GridGraph g(f.grid, {diagonal});
        for (NodeId u = 0; u < f.grid.size(); ++u) {
            if (f.grid.isWall(u)) continue;
            std::vector<std::uint8_t> listed(static_cast<std::size_t>(f.grid.size()), 0);
            g.forEachNeighbor(u, [&](NodeId v, double) { listed[static_cast<std::size_t>(v)] = 1; });
            for (NodeId v = 0; v < f.grid.size(); ++v)
                EXPECT_EQ(listed[static_cast<std::size_t>(v)] == 1, g.isValidMove(u, v)) << u << "->" << v;
        }
    }
}
