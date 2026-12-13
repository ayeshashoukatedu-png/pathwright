#pragma once

#include <cstdint>

#include "pathcore/Grid.h"

namespace pathcore {

struct ScatterOptions {
    double wallDensity = 0.25;    // probability a cell becomes a wall
    double weightDensity = 0.0;   // probability an open cell becomes weighted
    CellWeight weight = 5;        // weight used for weighted cells
};

// Independent random walls and weights. Fully reproducible from the seed.
[[nodiscard]] GridCreation scatterObstacles(int rows, int cols, const ScatterOptions& options, std::uint64_t seed);

// Perfect maze (exactly one route between any two open cells) via iterative recursive-backtracker.
// Open cells sit on odd coordinates; requires rows, cols >= 3.
[[nodiscard]] GridCreation recursiveBacktrackerMaze(int rows, int cols, std::uint64_t seed);

}  // namespace pathcore
