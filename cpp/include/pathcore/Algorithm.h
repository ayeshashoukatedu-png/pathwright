#pragma once

#include <memory>
#include <memory_resource>
#include <string_view>

#include "pathcore/GridGraph.h"
#include "pathcore/Recorder.h"
#include "pathcore/SearchResult.h"

namespace pathcore {

// Common interface. Virtual dispatch happens once per search, never per node:
// each implementation forwards to a template body instantiated with a recorder.
class SearchAlgorithm {
public:
    virtual ~SearchAlgorithm() = default;

    [[nodiscard]] virtual AlgorithmId id() const noexcept = 0;
    [[nodiscard]] std::string_view name() const noexcept { return toString(id()); }

    // Validates the query, runs the search, fills stats and the optimality flag.
    // trace == nullptr runs untraced (used for timing).
    [[nodiscard]] SearchResult search(const GridGraph& graph, const SearchQuery& query,
                                      Trace* trace = nullptr) const;

    // Whether the returned cost is provably minimal under this configuration.
    [[nodiscard]] virtual bool guaranteesOptimalCost(const GridGraph& graph,
                                                     const SearchQuery& query) const noexcept = 0;

protected:
    [[nodiscard]] virtual ErrorCode validateOptions(const SearchQuery&) const noexcept { return ErrorCode::None; }
    [[nodiscard]] virtual SearchResult doSearch(const GridGraph& graph, NodeId start, NodeId goal,
                                                const SearchQuery& query, Trace* trace,
                                                std::pmr::memory_resource* memory) const = 0;
};

class Dijkstra final : public SearchAlgorithm {
public:
    [[nodiscard]] AlgorithmId id() const noexcept override { return AlgorithmId::Dijkstra; }
    [[nodiscard]] bool guaranteesOptimalCost(const GridGraph&, const SearchQuery&) const noexcept override { return true; }

protected:
    [[nodiscard]] SearchResult doSearch(const GridGraph&, NodeId, NodeId, const SearchQuery&, Trace*,
                                        std::pmr::memory_resource*) const override;
};

class AStar final : public SearchAlgorithm {
public:
    [[nodiscard]] AlgorithmId id() const noexcept override { return AlgorithmId::AStar; }
    [[nodiscard]] bool guaranteesOptimalCost(const GridGraph&, const SearchQuery&) const noexcept override;

protected:
    [[nodiscard]] ErrorCode validateOptions(const SearchQuery& query) const noexcept override;
    [[nodiscard]] SearchResult doSearch(const GridGraph&, NodeId, NodeId, const SearchQuery&, Trace*,
                                        std::pmr::memory_resource*) const override;
};

class BreadthFirstSearch final : public SearchAlgorithm {
public:
    [[nodiscard]] AlgorithmId id() const noexcept override { return AlgorithmId::BFS; }
    [[nodiscard]] bool guaranteesOptimalCost(const GridGraph&, const SearchQuery&) const noexcept override;

protected:
    [[nodiscard]] SearchResult doSearch(const GridGraph&, NodeId, NodeId, const SearchQuery&, Trace*,
                                        std::pmr::memory_resource*) const override;
};

class DepthFirstSearch final : public SearchAlgorithm {
public:
    [[nodiscard]] AlgorithmId id() const noexcept override { return AlgorithmId::DFS; }
    [[nodiscard]] bool guaranteesOptimalCost(const GridGraph&, const SearchQuery&) const noexcept override { return false; }

protected:
    [[nodiscard]] SearchResult doSearch(const GridGraph&, NodeId, NodeId, const SearchQuery&, Trace*,
                                        std::pmr::memory_resource*) const override;
};

// Stateless algorithms: shared, immutable instances.
[[nodiscard]] const SearchAlgorithm& algorithm(AlgorithmId id) noexcept;

// Shared query validation (bounds, walls). Exposed for the bindings and tests.
[[nodiscard]] ErrorCode validateEndpoints(const Grid& grid, const SearchQuery& query) noexcept;

// Recomputes a path's cost from scratch; returns a negative value if any move is invalid.
[[nodiscard]] double computePathCost(const GridGraph& graph, const std::vector<NodeId>& path) noexcept;

}  // namespace pathcore
