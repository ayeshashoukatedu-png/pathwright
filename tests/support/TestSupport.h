#pragma once

#include <gtest/gtest.h>

#include <array>
#include <cmath>
#include <initializer_list>
#include <limits>
#include <string_view>
#include <vector>

#include "pathcore/Algorithm.h"
#include "pathcore/Heuristics.h"

namespace pathcore::fixtures {

// ASCII fixtures: '#' wall, '.' open, '2'..'9' weighted, 'S' start, 'G' goal.
struct Fixture {
    Grid grid;
    Coord start;
    Coord goal;
};

inline Fixture parseGrid(std::initializer_list<std::string_view> lines) {
    const int rows = static_cast<int>(lines.size());
    const int cols = static_cast<int>(lines.begin()->size());
    std::vector<CellWeight> cells;
    Coord start{}, goal{};
    int r = 0;
    for (std::string_view line : lines) {
        for (int c = 0; c < cols; ++c) {
            const char ch = line[static_cast<std::size_t>(c)];
            if (ch == 'S') start = {r, c};
            if (ch == 'G') goal = {r, c};
            if (ch == '#') cells.push_back(kWall);
            else if (ch >= '2' && ch <= '9') cells.push_back(static_cast<CellWeight>(ch - '0'));
            else cells.push_back(kDefaultWeight);
        }
        ++r;
    }
    return {*Grid::fromCells(rows, cols, std::move(cells)).grid, start, goal};
}

inline bool nearlyEqual(double a, double b) { return std::abs(a - b) <= 1e-9 * std::max(1.0, std::abs(b)); }

inline ::testing::AssertionResult isValidPath(const GridGraph& graph, const SearchQuery& query, const SearchResult& r) {
    const Grid& grid = graph.grid();
    if (r.path.empty()) return ::testing::AssertionFailure() << "empty path";
    if (r.path.front() != grid.id(query.start)) return ::testing::AssertionFailure() << "path does not begin at start";
    if (r.path.back() != grid.id(query.goal)) return ::testing::AssertionFailure() << "path does not end at goal";
    std::vector<std::uint8_t> seen(static_cast<std::size_t>(grid.size()), 0);
    for (NodeId n : r.path) {
        if (seen[static_cast<std::size_t>(n)]++) return ::testing::AssertionFailure() << "path revisits node " << n;
    }
    const double recomputed = computePathCost(graph, r.path);
    if (recomputed < 0) return ::testing::AssertionFailure() << "path contains an illegal move";
    if (!nearlyEqual(recomputed, r.cost))
        return ::testing::AssertionFailure() << "reported cost " << r.cost << " != recomputed " << recomputed;
    return ::testing::AssertionSuccess();
}

// Bellman-Ford over the movement rules (via isValidMove, independent of forEachNeighbor).
// Deliberately naive: it shares no code with the algorithms under test.
inline std::vector<double> oracleDistances(const GridGraph& graph, NodeId source, bool unitCost) {
    const Grid& grid = graph.grid();
    const double inf = std::numeric_limits<double>::infinity();
    std::vector<double> dist(static_cast<std::size_t>(grid.size()), inf);
    dist[static_cast<std::size_t>(source)] = 0.0;
    constexpr std::array<int, 8> dr{-1, 0, 1, 0, -1, 1, 1, -1};
    constexpr std::array<int, 8> dc{0, 1, 0, -1, 1, 1, -1, -1};
    for (bool changed = true; changed;) {
        changed = false;
        for (NodeId u = 0; u < grid.size(); ++u) {
            if (dist[static_cast<std::size_t>(u)] == inf) continue;
            const Coord a = grid.coord(u);
            for (int d = 0; d < 8; ++d) {
                const Coord b{a.row + dr[static_cast<std::size_t>(d)], a.col + dc[static_cast<std::size_t>(d)]};
                if (!grid.inBounds(b)) continue;
                const NodeId v = grid.id(b);
                if (!graph.isValidMove(u, v)) continue;
                const double w = unitCost ? 1.0 : graph.stepCost(u, v);
                if (dist[static_cast<std::size_t>(u)] + w < dist[static_cast<std::size_t>(v)] - 1e-12) {
                    dist[static_cast<std::size_t>(v)] = dist[static_cast<std::size_t>(u)] + w;
                    changed = true;
                }
            }
        }
    }
    return dist;
}

inline std::vector<NodeId> expansionOrder(const Trace& trace) {
    std::vector<NodeId> order;
    for (std::uint32_t e : trace.events)
        if (eventType(e) == TraceEvent::Expand) order.push_back(eventNode(e));
    return order;
}

}  // namespace pathcore::fixtures
