#include "pathcore/Types.h"

namespace pathcore {

const char* toString(ErrorCode code) noexcept {
    switch (code) {
        case ErrorCode::None: return "none";
        case ErrorCode::InvalidDimensions: return "Grid dimensions must be between 1 and 4096.";
        case ErrorCode::CellCountMismatch: return "Cell count does not match rows x cols.";
        case ErrorCode::StartOutOfBounds: return "Start is outside the grid.";
        case ErrorCode::GoalOutOfBounds: return "Destination is outside the grid.";
        case ErrorCode::StartIsWall: return "Start is on a wall.";
        case ErrorCode::GoalIsWall: return "Destination is on a wall.";
        case ErrorCode::InvalidHeuristicWeight: return "Heuristic weight must be a finite number >= 1.";
        case ErrorCode::GridTooLargeForTrace: return "Grid is too large to visualize; use benchmark mode.";
        case ErrorCode::UnknownAlgorithm: return "Unknown algorithm.";
    }
    return "unknown error";
}

const char* toString(AlgorithmId id) noexcept {
    switch (id) {
        case AlgorithmId::Dijkstra: return "Dijkstra";
        case AlgorithmId::AStar: return "A*";
        case AlgorithmId::BFS: return "BFS";
        case AlgorithmId::DFS: return "DFS";
    }
    return "unknown";
}

const char* toString(SearchStatus status) noexcept {
    switch (status) {
        case SearchStatus::Found: return "found";
        case SearchStatus::Unreachable: return "unreachable";
        case SearchStatus::InvalidInput: return "invalid";
    }
    return "unknown";
}

}  // namespace pathcore
