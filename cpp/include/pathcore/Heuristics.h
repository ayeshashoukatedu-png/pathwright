#pragma once

#include <cmath>
#include <cstdlib>

#include "pathcore/Types.h"

namespace pathcore {

// Unit-cost geometric distance. Admissible because every cell weight is >= 1.
[[nodiscard]] inline double heuristicDistance(HeuristicKind kind, int dRow, int dCol) noexcept {
    const double dr = std::abs(dRow);
    const double dc = std::abs(dCol);
    switch (kind) {
        case HeuristicKind::Manhattan: return dr + dc;
        case HeuristicKind::Euclidean: return std::sqrt(dr * dr + dc * dc);
        case HeuristicKind::Octile: {
            const double lo = dr < dc ? dr : dc;
            const double hi = dr < dc ? dc : dr;
            return hi + (1.4142135623730951 - 1.0) * lo;
        }
    }
    return 0.0;
}

// Manhattan overestimates diagonal steps (2 vs sqrt2); everything else is admissible and consistent.
[[nodiscard]] constexpr bool isAdmissible(HeuristicKind kind, bool allowDiagonal) noexcept {
    return !(allowDiagonal && kind == HeuristicKind::Manhattan);
}

struct ZeroHeuristic {
    [[nodiscard]] double operator()(NodeId) const noexcept { return 0.0; }
};

class GoalHeuristic {
public:
    GoalHeuristic(int cols, Coord goal, HeuristicKind kind, double weight) noexcept
        : cols_(cols), goal_(goal), kind_(kind), weight_(weight) {}

    [[nodiscard]] double operator()(NodeId n) const noexcept {
        return weight_ * heuristicDistance(kind_, n / cols_ - goal_.row, n % cols_ - goal_.col);
    }

private:
    int cols_;
    Coord goal_;
    HeuristicKind kind_;
    double weight_;
};

}  // namespace pathcore
