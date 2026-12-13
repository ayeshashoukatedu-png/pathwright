#include "pathcore/MazeGenerator.h"

#include <array>
#include <vector>

#include "pathcore/Random.h"

namespace pathcore {

GridCreation scatterObstacles(int rows, int cols, const ScatterOptions& options, std::uint64_t seed) {
    GridCreation creation = Grid::create(rows, cols);
    if (!creation.grid) return creation;
    Grid& grid = *creation.grid;
    const CellWeight weight = options.weight == kWall ? kDefaultWeight : options.weight;
    Random random(seed);
    for (NodeId n = 0; n < grid.size(); ++n) {
        const double wallRoll = random.unit();
        const double weightRoll = random.unit();  // always drawn: layout stays stable when densities change
        if (wallRoll < options.wallDensity) {
            grid.setWeight(n, kWall);
        } else if (weightRoll < options.weightDensity) {
            grid.setWeight(n, weight);
        }
    }
    return creation;
}

GridCreation recursiveBacktrackerMaze(int rows, int cols, std::uint64_t seed) {
    if (rows < 3 || cols < 3) return {std::nullopt, ErrorCode::InvalidDimensions};
    GridCreation creation = Grid::create(rows, cols, kWall);
    if (!creation.grid) return creation;
    Grid& grid = *creation.grid;
    Random random(seed);

    // Maze cells live on odd coordinates; walls between them are carved when visited.
    const int cellRows = (rows - 1) / 2;
    const int cellCols = (cols - 1) / 2;
    std::vector<std::uint8_t> visited(static_cast<std::size_t>(cellRows) * cellCols, 0);
    std::vector<int> stack;
    constexpr std::array<int, 4> dr{-1, 0, 1, 0};
    constexpr std::array<int, 4> dc{0, 1, 0, -1};

    auto open = [&](int cellRow, int cellCol) { grid.setWeight(grid.id(2 * cellRow + 1, 2 * cellCol + 1), kDefaultWeight); };
    visited[0] = 1;
    open(0, 0);
    stack.push_back(0);

    while (!stack.empty()) {
        const int current = stack.back();
        const int r = current / cellCols;
        const int c = current % cellCols;
        std::array<int, 4> options{};
        std::uint32_t count = 0;
        for (int d = 0; d < 4; ++d) {
            const int nr = r + dr[d];
            const int nc = c + dc[d];
            if (nr < 0 || nc < 0 || nr >= cellRows || nc >= cellCols) continue;
            if (visited[static_cast<std::size_t>(nr * cellCols + nc)] == 0) options[count++] = d;
        }
        if (count == 0) {
            stack.pop_back();
            continue;
        }
        const int d = options[random.below(count)];
        const int nr = r + dr[d];
        const int nc = c + dc[d];
        grid.setWeight(grid.id(2 * r + 1 + dr[d], 2 * c + 1 + dc[d]), kDefaultWeight);
        open(nr, nc);
        visited[static_cast<std::size_t>(nr * cellCols + nc)] = 1;
        stack.push_back(nr * cellCols + nc);
    }
    return creation;
}

}  // namespace pathcore
