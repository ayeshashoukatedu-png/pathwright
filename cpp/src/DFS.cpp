#include <array>

#include "pathcore/Algorithm.h"
#include "pathcore/detail/SearchSupport.h"

namespace pathcore {

namespace {

// Iterative DFS. Recursion would need depth up to V (65,536 on a 256x256 grid),
// which overflows Emscripten's small default stack. Neighbours are pushed in reverse
// and nodes are marked on pop, so the expansion order matches recursive DFS.
template <class Recorder>
SearchResult depthFirst(const GridGraph& graph, NodeId start, NodeId goal, Recorder& recorder,
                        std::pmr::memory_resource* memory) {
    struct Frame {
        NodeId node;
        NodeId parent;
    };
    const auto n = static_cast<std::size_t>(graph.grid().size());
    std::pmr::vector<NodeId> parent(n, kInvalidNode, memory);
    std::pmr::vector<std::uint8_t> visited(n, 0, memory);
    std::pmr::vector<std::uint8_t> seen(n, 0, memory);
    std::pmr::vector<Frame> stack(memory);

    SearchResult result;
    SearchStats& stats = result.stats;
    stack.push_back({start, kInvalidNode});
    seen[static_cast<std::size_t>(start)] = 1;
    stats.generated = stats.discovered = stats.maxFrontier = 1;
    recorder.onDiscover(start);

    std::array<NodeId, 8> successors{};
    while (!stack.empty()) {
        const Frame frame = stack.back();
        stack.pop_back();
        ++stats.frontierPops;
        const auto u = static_cast<std::size_t>(frame.node);
        if (visited[u] != 0) {
            ++stats.stalePops;
            continue;
        }
        visited[u] = 1;
        parent[u] = frame.parent;
        ++stats.expanded;
        recorder.onExpand(frame.node, stack.size());

        if (frame.node == goal) {
            result.status = SearchStatus::Found;
            result.path = detail::reconstructPath(parent, start, goal);
            result.cost = computePathCost(graph, result.path);
            return result;
        }

        std::size_t count = 0;
        graph.forEachNeighbor(frame.node, [&](NodeId next, double) {
            ++stats.edgesExamined;
            if (visited[static_cast<std::size_t>(next)] == 0) successors[count++] = next;
        });
        for (std::size_t i = 0; i < count; ++i) {
            const auto v = static_cast<std::size_t>(successors[i]);
            if (seen[v] == 0) {
                seen[v] = 1;
                ++stats.discovered;
                recorder.onDiscover(successors[i]);
            }
        }
        for (std::size_t i = count; i-- > 0;) {
            stack.push_back({successors[i], frame.node});
            ++stats.generated;
        }
        stats.maxFrontier = std::max<std::uint64_t>(stats.maxFrontier, stack.size());
    }
    result.status = SearchStatus::Unreachable;
    return result;
}

}  // namespace

SearchResult DepthFirstSearch::doSearch(const GridGraph& graph, NodeId start, NodeId goal, const SearchQuery&,
                                        Trace* trace, std::pmr::memory_resource* memory) const {
    return detail::runWithRecorder(trace, [&](auto& recorder) {
        return depthFirst(graph, start, goal, recorder, memory);
    });
}

}  // namespace pathcore
