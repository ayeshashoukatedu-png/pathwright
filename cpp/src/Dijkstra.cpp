#include "pathcore/Algorithm.h"
#include "pathcore/Heuristics.h"
#include "pathcore/detail/BestFirstSearch.h"

namespace pathcore {

// Dijkstra is best-first search with h = 0; the zero heuristic compiles away.
SearchResult Dijkstra::doSearch(const GridGraph& graph, NodeId start, NodeId goal, const SearchQuery&,
                                Trace* trace, std::pmr::memory_resource* memory) const {
    return detail::runWithRecorder(trace, [&](auto& recorder) {
        return detail::bestFirstSearch(graph, start, goal, ZeroHeuristic{}, recorder, memory);
    });
}

}  // namespace pathcore
