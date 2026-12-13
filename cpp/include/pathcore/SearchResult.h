#pragma once

#include <cstdint>
#include <vector>

#include "pathcore/Types.h"

namespace pathcore {

struct SearchQuery {
    Coord start;
    Coord goal;
    HeuristicKind heuristic = HeuristicKind::Octile;  // A* only
    double heuristicWeight = 1.0;                     // A* only; > 1 is weighted A*
};

// Definitions are pinned in docs/ALGORITHMS.md ("Metric definitions").
struct SearchStats {
    std::uint64_t expanded = 0;        // "visited": unique nodes removed from the frontier and processed
    std::uint64_t discovered = 0;      // "explored": unique nodes ever added to the frontier
    std::uint64_t generated = 0;       // frontier insertions, including lazy-deletion duplicates
    std::uint64_t edgesExamined = 0;   // valid successors enumerated during expansions
    std::uint64_t frontierPops = 0;    // removals, including stale ones
    std::uint64_t stalePops = 0;       // removals skipped because the node was already closed
    std::uint64_t maxFrontier = 0;     // peak container size (stale entries included)
    std::uint64_t peakSearchBytes = 0; // peak bytes held by search-state containers (see MemoryTracking.h)

    [[nodiscard]] std::uint64_t frontierOperations() const noexcept { return generated + frontierPops; }
};

struct SearchResult {
    SearchStatus status = SearchStatus::InvalidInput;
    ErrorCode error = ErrorCode::None;
    std::vector<NodeId> path;  // start..goal inclusive; empty unless Found
    double cost = 0.0;
    SearchStats stats;
    bool optimalityGuaranteed = false;  // path cost provably minimal for this configuration

    [[nodiscard]] std::size_t moves() const noexcept { return path.empty() ? 0 : path.size() - 1; }
};

}  // namespace pathcore
