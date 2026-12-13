#include "pathcore/Algorithm.h"
#include "pathcore/detail/SearchSupport.h"

namespace pathcore {

namespace {

// FIFO frontier stored in a vector with a read cursor; nodes are marked when enqueued,
// so each node enters the queue at most once and the queue order is the BFS layer order.
template <class Recorder>
SearchResult breadthFirst(const GridGraph& graph, NodeId start, NodeId goal, Recorder& recorder,
                          std::pmr::memory_resource* memory) {
    const auto n = static_cast<std::size_t>(graph.grid().size());
    std::pmr::vector<NodeId> parent(n, kInvalidNode, memory);
    std::pmr::vector<std::uint8_t> seen(n, 0, memory);
    std::pmr::vector<NodeId> queue(memory);
    std::size_t head = 0;

    SearchResult result;
    SearchStats& stats = result.stats;
    seen[static_cast<std::size_t>(start)] = 1;
    queue.push_back(start);
    stats.generated = stats.discovered = stats.maxFrontier = 1;
    recorder.onDiscover(start);

    while (head < queue.size()) {
        const NodeId current = queue[head++];
        ++stats.frontierPops;
        ++stats.expanded;
        recorder.onExpand(current, queue.size() - head);

        if (current == goal) {
            result.status = SearchStatus::Found;
            result.path = detail::reconstructPath(parent, start, goal);
            result.cost = computePathCost(graph, result.path);
            return result;
        }

        graph.forEachNeighbor(current, [&](NodeId next, double) {
            ++stats.edgesExamined;
            const auto v = static_cast<std::size_t>(next);
            if (seen[v] != 0) return;
            seen[v] = 1;
            parent[v] = current;
            queue.push_back(next);
            ++stats.generated;
            ++stats.discovered;
            recorder.onDiscover(next);
            stats.maxFrontier = std::max<std::uint64_t>(stats.maxFrontier, queue.size() - head);
        });
    }
    result.status = SearchStatus::Unreachable;
    return result;
}

}  // namespace

// BFS minimizes the number of moves. That equals minimum cost only when every step
// costs the same: no diagonals (sqrt2 vs 1) and uniform cell weights.
bool BreadthFirstSearch::guaranteesOptimalCost(const GridGraph& graph, const SearchQuery&) const noexcept {
    return !graph.allowsDiagonal() && graph.grid().hasUniformWeights();
}

SearchResult BreadthFirstSearch::doSearch(const GridGraph& graph, NodeId start, NodeId goal, const SearchQuery&,
                                          Trace* trace, std::pmr::memory_resource* memory) const {
    return detail::runWithRecorder(trace, [&](auto& recorder) {
        return breadthFirst(graph, start, goal, recorder, memory);
    });
}

}  // namespace pathcore
