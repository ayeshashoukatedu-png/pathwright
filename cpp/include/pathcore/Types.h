#pragma once

#include <cstdint>

namespace pathcore {

// Dense node index: row * cols + col. int32 matches wasm32 and leaves room for
// the 2-bit event tag used by the trace encoding (see Recorder.h).
using NodeId = std::int32_t;
inline constexpr NodeId kInvalidNode = -1;

// Cell encoding shared with JavaScript: 0 = wall, 1..255 = cost of entering the cell.
using CellWeight = std::uint8_t;
inline constexpr CellWeight kWall = 0;
inline constexpr CellWeight kDefaultWeight = 1;

struct Coord {
    int row = 0;
    int col = 0;
    friend bool operator==(Coord, Coord) = default;
};

enum class AlgorithmId : std::uint8_t { Dijkstra = 0, AStar = 1, BFS = 2, DFS = 3 };
inline constexpr int kAlgorithmCount = 4;

enum class HeuristicKind : std::uint8_t { Manhattan = 0, Euclidean = 1, Octile = 2 };

enum class SearchStatus : std::uint8_t { Found = 0, Unreachable = 1, InvalidInput = 2 };

enum class ErrorCode : std::uint8_t {
    None = 0,
    InvalidDimensions,
    CellCountMismatch,
    StartOutOfBounds,
    GoalOutOfBounds,
    StartIsWall,
    GoalIsWall,
    InvalidHeuristicWeight,
    GridTooLargeForTrace,
    UnknownAlgorithm,
};

[[nodiscard]] const char* toString(ErrorCode code) noexcept;
[[nodiscard]] const char* toString(AlgorithmId id) noexcept;
[[nodiscard]] const char* toString(SearchStatus status) noexcept;

}  // namespace pathcore
