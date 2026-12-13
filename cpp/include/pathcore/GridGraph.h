#pragma once

#include <array>
#include <cstdlib>

#include "pathcore/Grid.h"

namespace pathcore {

inline constexpr double kSqrt2 = 1.4142135623730951;

struct MovementOptions {
    bool allowDiagonal = false;
};

// Movement model over a Grid. Neighbours are enumerated on the fly; no adjacency lists.
//   * Fixed order N, E, S, W, NE, SE, SW, NW (deterministic traces).
//   * Entering cost: step length (1 or sqrt2) * weight of the destination cell.
//   * No corner cutting: a diagonal move requires both orthogonal cells it passes to be open.
// The referenced Grid must outlive the GridGraph.
class GridGraph {
public:
    GridGraph(const Grid& grid, MovementOptions options) noexcept : grid_(&grid), options_(options) {}

    [[nodiscard]] const Grid& grid() const noexcept { return *grid_; }
    [[nodiscard]] bool allowsDiagonal() const noexcept { return options_.allowDiagonal; }

    template <class Visitor>
    void forEachNeighbor(NodeId node, Visitor&& visit) const {
        const int cols = grid_->cols();
        const int row = node / cols;
        const int col = node % cols;
        const int directions = options_.allowDiagonal ? 8 : 4;
        for (int i = 0; i < directions; ++i) {
            const int nr = row + kRowOffset[i];
            const int nc = col + kColOffset[i];
            if (!grid_->isPassable(nr, nc)) continue;
            const bool diagonal = i >= 4;
            if (diagonal && (!grid_->isPassable(row, nc) || !grid_->isPassable(nr, col))) continue;
            const NodeId next = nr * cols + nc;
            visit(next, (diagonal ? kSqrt2 : 1.0) * grid_->weight(next));
        }
    }

    // Independent of forEachNeighbor so tests can cross-check the two.
    [[nodiscard]] bool isValidMove(NodeId from, NodeId to) const noexcept;
    [[nodiscard]] double stepCost(NodeId from, NodeId to) const noexcept;

private:
    static constexpr std::array<int, 8> kRowOffset{-1, 0, 1, 0, -1, 1, 1, -1};
    static constexpr std::array<int, 8> kColOffset{0, 1, 0, -1, 1, 1, -1, -1};

    const Grid* grid_;
    MovementOptions options_;
};

}  // namespace pathcore
