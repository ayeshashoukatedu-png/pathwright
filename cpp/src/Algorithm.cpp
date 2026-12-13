#include "pathcore/Algorithm.h"

#include "pathcore/MemoryTracking.h"

namespace pathcore {

ErrorCode validateEndpoints(const Grid& grid, const SearchQuery& query) noexcept {
    if (!grid.inBounds(query.start)) return ErrorCode::StartOutOfBounds;
    if (!grid.inBounds(query.goal)) return ErrorCode::GoalOutOfBounds;
    if (grid.isWall(grid.id(query.start))) return ErrorCode::StartIsWall;
    if (grid.isWall(grid.id(query.goal))) return ErrorCode::GoalIsWall;
    return ErrorCode::None;
}

SearchResult SearchAlgorithm::search(const GridGraph& graph, const SearchQuery& query, Trace* trace) const {
    if (trace != nullptr) trace->clear();

    ErrorCode error = validateEndpoints(graph.grid(), query);
    if (error == ErrorCode::None) error = validateOptions(query);
    if (error != ErrorCode::None) {
        SearchResult invalid;
        invalid.status = SearchStatus::InvalidInput;
        invalid.error = error;
        return invalid;
    }

    CountingResource memory;
    const Grid& grid = graph.grid();
    SearchResult result = doSearch(graph, grid.id(query.start), grid.id(query.goal), query, trace, &memory);
    result.stats.peakSearchBytes = memory.peakBytes();
    result.optimalityGuaranteed = result.status == SearchStatus::Found && guaranteesOptimalCost(graph, query);
    return result;
}

double computePathCost(const GridGraph& graph, const std::vector<NodeId>& path) noexcept {
    double cost = 0.0;
    for (std::size_t i = 1; i < path.size(); ++i) {
        if (!graph.isValidMove(path[i - 1], path[i])) return -1.0;
        cost += graph.stepCost(path[i - 1], path[i]);
    }
    return cost;
}

const SearchAlgorithm& algorithm(AlgorithmId id) noexcept {
    static const Dijkstra dijkstra;
    static const AStar astar;
    static const BreadthFirstSearch bfs;
    static const DepthFirstSearch dfs;
    switch (id) {
        case AlgorithmId::Dijkstra: return dijkstra;
        case AlgorithmId::AStar: return astar;
        case AlgorithmId::BFS: return bfs;
        case AlgorithmId::DFS: return dfs;
    }
    return dijkstra;
}

}  // namespace pathcore
