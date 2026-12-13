#pragma once

#include <algorithm>
#include <memory_resource>
#include <vector>

#include "pathcore/Recorder.h"
#include "pathcore/SearchResult.h"

namespace pathcore::detail {

template <class Fn>
SearchResult runWithRecorder(Trace* trace, Fn&& body) {
    if (trace != nullptr) {
        TraceRecorder recorder(*trace);
        return body(recorder);
    }
    NullRecorder recorder;
    return body(recorder);
}

[[nodiscard]] inline std::vector<NodeId> reconstructPath(const std::pmr::vector<NodeId>& parent,
                                                         NodeId start, NodeId goal) {
    std::vector<NodeId> path;
    for (NodeId n = goal; n != kInvalidNode; n = (n == start) ? kInvalidNode : parent[static_cast<std::size_t>(n)]) {
        path.push_back(n);
    }
    std::reverse(path.begin(), path.end());
    return path;
}

}  // namespace pathcore::detail
