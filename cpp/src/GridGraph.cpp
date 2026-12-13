#include "pathcore/GridGraph.h"

namespace pathcore {

bool GridGraph::isValidMove(NodeId from, NodeId to) const noexcept {
    const Grid& grid = *grid_;
    if (from < 0 || to < 0 || from >= grid.size() || to >= grid.size()) return false;
    const Coord a = grid.coord(from);
    const Coord b = grid.coord(to);
    const int dr = b.row - a.row;
    const int dc = b.col - a.col;
    if (std::abs(dr) > 1 || std::abs(dc) > 1 || (dr == 0 && dc == 0)) return false;
    if (!grid.isPassable(b.row, b.col)) return false;
    if (dr != 0 && dc != 0) {
        if (!options_.allowDiagonal) return false;
        if (!grid.isPassable(a.row, b.col) || !grid.isPassable(b.row, a.col)) return false;
    }
    return true;
}

double GridGraph::stepCost(NodeId from, NodeId to) const noexcept {
    const Coord a = grid_->coord(from);
    const Coord b = grid_->coord(to);
    const bool diagonal = a.row != b.row && a.col != b.col;
    return (diagonal ? kSqrt2 : 1.0) * grid_->weight(to);
}

}  // namespace pathcore
