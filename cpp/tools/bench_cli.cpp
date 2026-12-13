// Native benchmark harness: same engine, nanosecond-resolution clock.
// Usage: pathcore_bench [rows] [cols] [wallDensity] [seed] [diagonal 0|1]
#include <array>
#include <cstdio>
#include <cstdlib>
#include <string>

#include "pathcore/Benchmark.h"
#include "pathcore/MazeGenerator.h"

using namespace pathcore;

int main(int argc, char** argv) {
    const int rows = argc > 1 ? std::atoi(argv[1]) : 256;
    const int cols = argc > 2 ? std::atoi(argv[2]) : 256;
    const double density = argc > 3 ? std::atof(argv[3]) : 0.25;
    const auto seed = argc > 4 ? std::strtoull(argv[4], nullptr, 10) : 42ull;
    const bool diagonal = argc > 5 && std::string(argv[5]) == "1";

    GridCreation creation = scatterObstacles(rows, cols, {density, 0.0, 5}, seed);
    if (!creation.grid) {
        std::fprintf(stderr, "error: %s\n", toString(creation.error));
        return 1;
    }
    Grid& grid = *creation.grid;
    grid.setWeight(grid.id(0, 0), kDefaultWeight);
    grid.setWeight(grid.id(rows - 1, cols - 1), kDefaultWeight);
    const GridGraph graph(grid, {diagonal});
    const SearchQuery query{{0, 0}, {rows - 1, cols - 1}, diagonal ? HeuristicKind::Octile : HeuristicKind::Manhattan, 1.0};

    constexpr std::array ids{AlgorithmId::Dijkstra, AlgorithmId::AStar, AlgorithmId::BFS, AlgorithmId::DFS};
    const auto entries = runBenchmark(graph, query, ids, BenchmarkConfig{});

    std::printf("grid %dx%d density %.2f seed %llu diagonal %d\n", rows, cols, density,
                static_cast<unsigned long long>(seed), diagonal ? 1 : 0);
    std::printf("%-9s %-11s %12s %12s %10s %10s %8s %10s %12s\n", "algo", "status", "median_us", "iqr_us",
                "expanded", "generated", "moves", "cost", "peak_bytes");
    for (const auto& e : entries) {
        const auto& s = e.result.stats;
        std::printf("%-9s %-11s %12.2f %12.2f %10llu %10llu %8zu %10.3f %12llu\n", toString(e.algorithm),
                    toString(e.result.status), e.timing.medianMicros, e.timing.p75Micros - e.timing.p25Micros,
                    static_cast<unsigned long long>(s.expanded), static_cast<unsigned long long>(s.generated),
                    e.result.moves(), e.result.cost, static_cast<unsigned long long>(s.peakSearchBytes));
    }
    return 0;
}
