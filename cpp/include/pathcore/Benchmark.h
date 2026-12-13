#pragma once

#include <span>
#include <vector>

#include "pathcore/Algorithm.h"

namespace pathcore {

struct BenchmarkConfig {
    int warmupRuns = 3;            // discarded runs (WASM tier-up, cache warm-up)
    int samples = 11;              // timed samples per algorithm, interleaved across algorithms
    double minSampleMicros = 5000; // each sample batches runs until it spans at least this long
    int maxRunsPerSample = 1 << 16;
};

struct TimingSummary {
    double medianMicros = 0;  // per single search
    double p25Micros = 0;
    double p75Micros = 0;
    double minMicros = 0;
    int samples = 0;
    int runsPerSample = 0;
};

struct BenchmarkEntry {
    AlgorithmId algorithm = AlgorithmId::Dijkstra;
    SearchResult result;  // from an untraced run: deterministic stats, path, cost
    TimingSummary timing;
};

// Times untraced searches with std::chrono::steady_clock (performance.now() under Emscripten).
// Returns entries in the order of `algorithms`. Invalid queries return entries without timing.
[[nodiscard]] std::vector<BenchmarkEntry> runBenchmark(const GridGraph& graph, const SearchQuery& query,
                                                       std::span<const AlgorithmId> algorithms,
                                                       const BenchmarkConfig& config);

// Linear-interpolated quantile of an unsorted sample (q in [0,1]). Exposed for tests.
[[nodiscard]] double quantile(std::vector<double> values, double q);

}  // namespace pathcore
