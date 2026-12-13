#include "pathcore/Grid.h"

#include <algorithm>
#include <utility>

namespace pathcore {

namespace {
bool validDimensions(int rows, int cols) noexcept {
    return rows >= 1 && cols >= 1 && rows <= Grid::kMaxDimension && cols <= Grid::kMaxDimension;
}
}  // namespace

GridCreation Grid::create(int rows, int cols, CellWeight fill) {
    if (!validDimensions(rows, cols)) return {std::nullopt, ErrorCode::InvalidDimensions};
    return {Grid(rows, cols, std::vector<CellWeight>(static_cast<std::size_t>(rows) * cols, fill)), ErrorCode::None};
}

GridCreation Grid::fromCells(int rows, int cols, std::vector<CellWeight> cells) {
    if (!validDimensions(rows, cols)) return {std::nullopt, ErrorCode::InvalidDimensions};
    if (cells.size() != static_cast<std::size_t>(rows) * static_cast<std::size_t>(cols)) {
        return {std::nullopt, ErrorCode::CellCountMismatch};
    }
    return {Grid(rows, cols, std::move(cells)), ErrorCode::None};
}

Grid::Grid(int rows, int cols, std::vector<CellWeight> cells) : rows_(rows), cols_(cols), cells_(std::move(cells)) {
    for (CellWeight w : cells_) countWeight(w, +1);
}

void Grid::countWeight(CellWeight w, int delta) noexcept {
    if (w == kWall) return;
    const int before = weightCounts_[w];
    weightCounts_[w] += delta;
    if (before == 0 && weightCounts_[w] > 0) ++distinctPassableWeights_;
    if (before > 0 && weightCounts_[w] == 0) --distinctPassableWeights_;
}

void Grid::setWeight(NodeId n, CellWeight w) noexcept {
    auto& cell = cells_[static_cast<std::size_t>(n)];
    if (cell == w) return;
    countWeight(cell, -1);
    cell = w;
    countWeight(w, +1);
}

void Grid::fill(CellWeight w) noexcept {
    std::fill(cells_.begin(), cells_.end(), w);
    weightCounts_.fill(0);
    distinctPassableWeights_ = 0;
    countWeight(w, size());
}

}  // namespace pathcore
