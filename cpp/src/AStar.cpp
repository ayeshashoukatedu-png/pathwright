#include <cmath>

#include "pathcore/Algorithm.h"
#include "pathcore/Heuristics.h"
#include "pathcore/detail/BestFirstSearch.h"

namespace pathcore {

ErrorCode AStar::validateOptions(const SearchQuery& query) const noexcept {
    if (!std::isfinite(query.heuristicWeight) || query.heuristicWeight < 1.0) return ErrorCode::InvalidHeuristicWeight;
    return ErrorCode::None;
}

bool AStar::guaranteesOptimalCost(const GridGraph& graph, const SearchQuery& query) const noexcept {
    return query.heuristicWeight == 1.0 && isAdmissible(query.heuristic, graph.allowsDiagonal());
}

SearchResult AStar::doSearch(const GridGraph& graph, NodeId start, NodeId goal, const SearchQuery& query,
                             Trace* trace, std::pmr::memory_resource* memory) const {
    const GoalHeuristic h(graph.grid().cols(), query.goal, query.heuristic, query.heuristicWeight);
    return detail::runWithRecorder(trace, [&](auto& recorder) {
        return detail::bestFirstSearch(graph, start, goal, h, recorder, memory);
    });
}

}  // namespace pathcore
