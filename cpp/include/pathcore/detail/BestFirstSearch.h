#pragma once

#include <algorithm>
#include <limits>
#include <memory_resource>
#include <queue>
#include <vector>

#include "pathcore/GridGraph.h"
#include "pathcore/detail/SearchSupport.h"

namespace pathcore::detail {

// Shared core of Dijkstra (ZeroHeuristic) and A* (GoalHeuristic).
// Lazy deletion: improved nodes are re-pushed; stale entries are skipped on pop.
// Ties on f prefer larger g (closer to the goal), then FIFO insertion order.
// The goal test happens on expansion, which is what makes the result optimal.
template <class Heuristic, class Recorder>
SearchResult bestFirstSearch(const GridGraph& graph, NodeId start, NodeId goal, const Heuristic& h,
                             Recorder& recorder, std::pmr::memory_resource* memory) {
    struct Entry {
        double f;
        double g;
        std::uint64_t sequence;
        NodeId node;
    };
    struct LowerPriority {
        bool operator()(const Entry& a, const Entry& b) const noexcept {
            if (a.f != b.f) return a.f > b.f;
            if (a.g != b.g) return a.g < b.g;
            return a.sequence > b.sequence;
        }
    };

    const auto n = static_cast<std::size_t>(graph.grid().size());
    constexpr double kUnreached = std::numeric_limits<double>::infinity();
    std::pmr::vector<double> g(n, kUnreached, memory);
    std::pmr::vector<NodeId> parent(n, kInvalidNode, memory);
    std::pmr::vector<std::uint8_t> closed(n, 0, memory);
    std::priority_queue<Entry, std::pmr::vector<Entry>, LowerPriority> open(LowerPriority{},
                                                                            std::pmr::vector<Entry>(memory));

    SearchResult result;
    SearchStats& stats = result.stats;
    std::uint64_t sequence = 0;

    g[static_cast<std::size_t>(start)] = 0.0;
    open.push({h(start), 0.0, sequence++, start});
    stats.generated = 1;
    stats.discovered = 1;
    stats.maxFrontier = 1;
    recorder.onDiscover(start);

    while (!open.empty()) {
        const Entry current = open.top();
        open.pop();
        ++stats.frontierPops;
        const auto u = static_cast<std::size_t>(current.node);
        if (closed[u] != 0) {
            ++stats.stalePops;
            continue;
        }
        closed[u] = 1;
        ++stats.expanded;
        recorder.onExpand(current.node, open.size());

        if (current.node == goal) {
            result.status = SearchStatus::Found;
            result.cost = g[u];
            result.path = reconstructPath(parent, start, goal);
            return result;
        }

        graph.forEachNeighbor(current.node, [&](NodeId next, double stepCost) {
            ++stats.edgesExamined;
            const auto v = static_cast<std::size_t>(next);
            if (closed[v] != 0) return;
            const double candidate = g[u] + stepCost;
            if (candidate >= g[v]) return;
            if (g[v] == kUnreached) {
                ++stats.discovered;
                recorder.onDiscover(next);
            }
            g[v] = candidate;
            parent[v] = current.node;
            open.push({candidate + h(next), candidate, sequence++, next});
            ++stats.generated;
            stats.maxFrontier = std::max<std::uint64_t>(stats.maxFrontier, open.size());
        });
    }

    result.status = SearchStatus::Unreachable;
    return result;
}

}  // namespace pathcore::detail
