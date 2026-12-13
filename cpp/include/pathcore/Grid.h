#pragma once

#include <array>
#include <optional>
#include <span>
#include <vector>

#include "pathcore/Types.h"

namespace pathcore {

struct GridCreation;

// Owns cell storage and enforces the cell-encoding invariants.
// Construction goes through validating factories so an invalid Grid cannot exist.
class Grid {
public:
    static constexpr int kMaxDimension = 4096;

    [[nodiscard]] static GridCreation create(int rows, int cols, CellWeight fill = kDefaultWeight);
    [[nodiscard]] static GridCreation fromCells(int rows, int cols, std::vector<CellWeight> cells);

    [[nodiscard]] int rows() const noexcept { return rows_; }
    [[nodiscard]] int cols() const noexcept { return cols_; }
    [[nodiscard]] int size() const noexcept { return rows_ * cols_; }

    [[nodiscard]] bool inBounds(int row, int col) const noexcept {
        return row >= 0 && row < rows_ && col >= 0 && col < cols_;
    }
    [[nodiscard]] bool inBounds(Coord c) const noexcept { return inBounds(c.row, c.col); }

    [[nodiscard]] NodeId id(Coord c) const noexcept { return c.row * cols_ + c.col; }
    [[nodiscard]] NodeId id(int row, int col) const noexcept { return row * cols_ + col; }
    [[nodiscard]] Coord coord(NodeId n) const noexcept { return {n / cols_, n % cols_}; }

    [[nodiscard]] CellWeight weight(NodeId n) const noexcept { return cells_[static_cast<std::size_t>(n)]; }
    [[nodiscard]] bool isWall(NodeId n) const noexcept { return weight(n) == kWall; }
    [[nodiscard]] bool isPassable(int row, int col) const noexcept {
        return inBounds(row, col) && cells_[static_cast<std::size_t>(id(row, col))] != kWall;
    }

    // True when every passable cell has the same weight (BFS is then cost-optimal on 4-connected grids).
    [[nodiscard]] bool hasUniformWeights() const noexcept { return distinctPassableWeights_ <= 1; }

    void setWeight(NodeId n, CellWeight w) noexcept;
    void fill(CellWeight w) noexcept;

    [[nodiscard]] std::span<const CellWeight> cells() const noexcept { return cells_; }

private:
    Grid(int rows, int cols, std::vector<CellWeight> cells);
    void countWeight(CellWeight w, int delta) noexcept;

    int rows_ = 0;
    int cols_ = 0;
    std::vector<CellWeight> cells_;
    std::array<int, 256> weightCounts_{};
    int distinctPassableWeights_ = 0;
};

struct GridCreation {
    std::optional<Grid> grid;
    ErrorCode error = ErrorCode::None;
};

}  // namespace pathcore
