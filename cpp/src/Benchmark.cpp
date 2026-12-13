#include "pathcore/Benchmark.h"

#include <algorithm>
#include <chrono>
#include <cmath>

namespace pathcore {

namespace {

using Clock = std::chrono::steady_clock;  // monotonic; high_resolution_clock is not guaranteed to be

// Accumulating into a volatile sink keeps the optimizer from treating runs as dead code.
volatile double gSink = 0.0;

double timeBatchMicros(const SearchAlgorithm& algo, const GridGraph& graph, const SearchQuery& query, int runs) {
    double accumulated = 0.0;
    const auto begin = Clock::now();
    for (int i = 0; i < runs; ++i) accumulated += algo.search(graph, query).cost;
    const auto end = Clock::now();
    gSink = gSink + accumulated;
    return std::chrono::duration<double, std::micro>(end - begin).count();
}

}  // namespace

double quantile(std::vector<double> values, double q) {
    if (values.empty()) return 0.0;
    std::sort(values.begin(), values.end());
    const double position = q * static_cast<double>(values.size() - 1);
    const auto lower = static_cast<std::size_t>(std::floor(position));
    const auto upper = std::min(lower + 1, values.size() - 1);
    const double fraction = position - static_cast<double>(lower);
    return values[lower] + (values[upper] - values[lower]) * fraction;
}

std::vector<BenchmarkEntry> runBenchmark(const GridGraph& graph, const SearchQuery& query,
                                         std::span<const AlgorithmId> algorithms, const BenchmarkConfig& config) {
    std::vector<BenchmarkEntry> entries;
    std::vector<int> runsPerSample;
    std::vector<std::vector<double>> perRunMicros(algorithms.size());

    for (AlgorithmId id : algorithms) {
        const SearchAlgorithm& algo = algorithm(id);
        BenchmarkEntry entry;
        entry.algorithm = id;
        entry.result = algo.search(graph, query);
        int runs = 0;
        if (entry.result.status != SearchStatus::InvalidInput) {
            for (int i = 0; i < config.warmupRuns; ++i) (void)timeBatchMicros(algo, graph, query, 1);
            // Calibrate: double the batch until one sample spans enough timer ticks.
            runs = 1;
            while (runs < config.maxRunsPerSample && timeBatchMicros(algo, graph, query, runs) < config.minSampleMicros) {
                runs *= 2;
            }
        }
        runsPerSample.push_back(runs);
        entries.push_back(std::move(entry));
    }

    // Interleave algorithms per sample so slow drift (thermal, GC, tab throttling) hits all equally.
    for (int s = 0; s < config.samples; ++s) {
        for (std::size_t i = 0; i < algorithms.size(); ++i) {
            if (runsPerSample[i] == 0) continue;
            const double micros = timeBatchMicros(algorithm(algorithms[i]), graph, query, runsPerSample[i]);
            perRunMicros[i].push_back(micros / runsPerSample[i]);
        }
    }

    for (std::size_t i = 0; i < entries.size(); ++i) {
        const auto& samples = perRunMicros[i];
        if (samples.empty()) continue;
        TimingSummary& t = entries[i].timing;
        t.medianMicros = quantile(samples, 0.5);
        t.p25Micros = quantile(samples, 0.25);
        t.p75Micros = quantile(samples, 0.75);
        t.minMicros = *std::min_element(samples.begin(), samples.end());
        t.samples = static_cast<int>(samples.size());
        t.runsPerSample = runsPerSample[i];
    }
    return entries;
}

}  // namespace pathcore
