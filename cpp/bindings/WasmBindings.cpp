// The only translation unit that knows about Emscripten.
// Control data crosses as small JS objects; bulk data (cells, trace, path) crosses as
// typed-array views over linear memory, which JavaScript must copy out immediately
// because heap growth invalidates existing views.
#include <emscripten/bind.h>
#include <emscripten/val.h>

#include <cstdint>
#include <vector>

#include "pathcore/Benchmark.h"
#include "pathcore/MazeGenerator.h"

using emscripten::val;
using namespace pathcore;

namespace {

constexpr int kMaxTracedCells = 256 * 256;

val errorSummary(ErrorCode code) {
    val o = val::object();
    o.set("status", std::string(toString(SearchStatus::InvalidInput)));
    o.set("errorCode", static_cast<int>(code));
    o.set("error", std::string(toString(code)));
    return o;
}

val statsToJs(const SearchStats& s) {
    val o = val::object();
    o.set("expanded", static_cast<double>(s.expanded));
    o.set("discovered", static_cast<double>(s.discovered));
    o.set("generated", static_cast<double>(s.generated));
    o.set("edgesExamined", static_cast<double>(s.edgesExamined));
    o.set("frontierPops", static_cast<double>(s.frontierPops));
    o.set("stalePops", static_cast<double>(s.stalePops));
    o.set("maxFrontier", static_cast<double>(s.maxFrontier));
    o.set("frontierOperations", static_cast<double>(s.frontierOperations()));
    o.set("peakSearchBytes", static_cast<double>(s.peakSearchBytes));
    return o;
}

val summaryToJs(AlgorithmId id, const SearchResult& r) {
    if (r.status == SearchStatus::InvalidInput) {
        val o = errorSummary(r.error);
        o.set("algorithm", static_cast<int>(id));
        return o;
    }
    val o = val::object();
    o.set("algorithm", static_cast<int>(id));
    o.set("status", std::string(toString(r.status)));
    o.set("cost", r.cost);
    o.set("moves", static_cast<double>(r.moves()));
    o.set("optimalityGuaranteed", r.optimalityGuaranteed);
    o.set("stats", statsToJs(r.stats));
    return o;
}

bool readAlgorithm(const val& v, AlgorithmId& out) {
    const int id = v.as<int>();
    if (id < 0 || id >= kAlgorithmCount) return false;
    out = static_cast<AlgorithmId>(id);
    return true;
}

SearchQuery readQuery(const val& config) {
    SearchQuery q;
    q.start = {config["start"]["row"].as<int>(), config["start"]["col"].as<int>()};
    q.goal = {config["goal"]["row"].as<int>(), config["goal"]["col"].as<int>()};
    const int heuristic = config["heuristic"].as<int>();
    q.heuristic = (heuristic >= 0 && heuristic <= 2) ? static_cast<HeuristicKind>(heuristic) : HeuristicKind::Octile;
    q.heuristicWeight = config["heuristicWeight"].as<double>();
    return q;
}

class Engine {
public:
    // Sizes the input buffer and returns a Uint8Array view for JavaScript to fill.
    val prepareGrid(int rows, int cols) {
        if (rows < 1 || cols < 1 || rows > Grid::kMaxDimension || cols > Grid::kMaxDimension) return val::null();
        rows_ = rows;
        cols_ = cols;
        cells_.assign(static_cast<std::size_t>(rows) * static_cast<std::size_t>(cols), kDefaultWeight);
        return val(emscripten::typed_memory_view(cells_.size(), cells_.data()));
    }

    // config: { algorithm, start:{row,col}, goal:{row,col}, diagonal, heuristic, heuristicWeight, trace }
    val run(const val& config) {
        trace_.clear();
        path_.clear();
        AlgorithmId id{};
        if (!readAlgorithm(config["algorithm"], id)) return errorSummary(ErrorCode::UnknownAlgorithm);
        GridCreation creation = Grid::fromCells(rows_, cols_, cells_);
        if (!creation.grid) return errorSummary(creation.error);
        const bool traced = config["trace"].as<bool>();
        if (traced && creation.grid->size() > kMaxTracedCells) return errorSummary(ErrorCode::GridTooLargeForTrace);

        const GridGraph graph(*creation.grid, {config["diagonal"].as<bool>()});
        SearchResult result = algorithm(id).search(graph, readQuery(config), traced ? &trace_ : nullptr);
        path_ = std::move(result.path);
        result.path.clear();
        val summary = summaryToJs(id, result);
        summary.set("moves", path_.empty() ? 0.0 : static_cast<double>(path_.size() - 1));
        return summary;
    }

    [[nodiscard]] val events() const { return val(emscripten::typed_memory_view(trace_.events.size(), trace_.events.data())); }
    [[nodiscard]] val frontierSizes() const {
        return val(emscripten::typed_memory_view(trace_.frontierSizes.size(), trace_.frontierSizes.data()));
    }
    [[nodiscard]] val path() const { return val(emscripten::typed_memory_view(path_.size(), path_.data())); }

    // config: query fields + { algorithms:[ids], warmupRuns, samples, minSampleMicros }
    val benchmark(const val& config) {
        GridCreation creation = Grid::fromCells(rows_, cols_, cells_);
        if (!creation.grid) return errorSummary(creation.error);
        std::vector<AlgorithmId> ids;
        const val list = config["algorithms"];
        const int count = list["length"].as<int>();
        for (int i = 0; i < count; ++i) {
            AlgorithmId id{};
            if (!readAlgorithm(list[i], id)) return errorSummary(ErrorCode::UnknownAlgorithm);
            ids.push_back(id);
        }
        BenchmarkConfig bench;
        bench.warmupRuns = config["warmupRuns"].as<int>();
        bench.samples = config["samples"].as<int>();
        bench.minSampleMicros = config["minSampleMicros"].as<double>();

        const GridGraph graph(*creation.grid, {config["diagonal"].as<bool>()});
        const auto entries = runBenchmark(graph, readQuery(config), ids, bench);

        val out = val::array();
        for (const auto& e : entries) {
            val item = summaryToJs(e.algorithm, e.result);
            val timing = val::object();
            timing.set("medianMicros", e.timing.medianMicros);
            timing.set("p25Micros", e.timing.p25Micros);
            timing.set("p75Micros", e.timing.p75Micros);
            timing.set("minMicros", e.timing.minMicros);
            timing.set("samples", e.timing.samples);
            timing.set("runsPerSample", e.timing.runsPerSample);
            item.set("timing", timing);
            out.call<void>("push", item);
        }
        return out;
    }

    // config: { kind: "maze" | "scatter", rows, cols, seed, wallDensity, weightDensity, weight }
    // On success the generated cells become the engine's grid and a view is returned.
    val generate(const val& config) {
        const int rows = config["rows"].as<int>();
        const int cols = config["cols"].as<int>();
        const auto seed = static_cast<std::uint64_t>(config["seed"].as<double>());
        GridCreation creation;
        if (config["kind"].as<std::string>() == "maze") {
            creation = recursiveBacktrackerMaze(rows, cols, seed);
        } else {
            const ScatterOptions options{config["wallDensity"].as<double>(), config["weightDensity"].as<double>(),
                                         static_cast<CellWeight>(config["weight"].as<int>())};
            creation = scatterObstacles(rows, cols, options, seed);
        }
        if (!creation.grid) return val::null();
        rows_ = rows;
        cols_ = cols;
        const auto cells = creation.grid->cells();
        cells_.assign(cells.begin(), cells.end());
        return val(emscripten::typed_memory_view(cells_.size(), cells_.data()));
    }

private:
    int rows_ = 0;
    int cols_ = 0;
    std::vector<CellWeight> cells_;
    Trace trace_;
    std::vector<NodeId> path_;
};

}  // namespace

EMSCRIPTEN_BINDINGS(pathcore) {
    emscripten::class_<Engine>("Engine")
        .constructor<>()
        .function("prepareGrid", &Engine::prepareGrid)
        .function("run", &Engine::run)
        .function("events", &Engine::events)
        .function("frontierSizes", &Engine::frontierSizes)
        .function("path", &Engine::path)
        .function("benchmark", &Engine::benchmark)
        .function("generate", &Engine::generate);
}
