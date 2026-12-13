#pragma once

#include <cstdint>
#include <vector>

#include "pathcore/Types.h"

namespace pathcore {

enum class TraceEvent : std::uint32_t { Discover = 0, Expand = 1 };

// Packed event: low 2 bits = TraceEvent, upper 30 bits = node id.
[[nodiscard]] constexpr std::uint32_t encodeEvent(TraceEvent e, NodeId n) noexcept {
    return (static_cast<std::uint32_t>(n) << 2) | static_cast<std::uint32_t>(e);
}
[[nodiscard]] constexpr TraceEvent eventType(std::uint32_t packed) noexcept {
    return static_cast<TraceEvent>(packed & 0x3u);
}
[[nodiscard]] constexpr NodeId eventNode(std::uint32_t packed) noexcept {
    return static_cast<NodeId>(packed >> 2);
}

// Exploration sequence consumed by the frontend player.
// frontierSizes[k] is the frontier size right after the k-th expansion.
struct Trace {
    std::vector<std::uint32_t> events;
    std::vector<std::uint32_t> frontierSizes;
    void clear() noexcept {
        events.clear();
        frontierSizes.clear();
    }
};

// Algorithms are templates over the recorder type. NullRecorder's empty inline
// members compile away, so timed benchmark runs carry zero tracing overhead.
struct NullRecorder {
    void onDiscover(NodeId) noexcept {}
    void onExpand(NodeId, std::size_t) noexcept {}
};

class TraceRecorder {
public:
    explicit TraceRecorder(Trace& trace) noexcept : trace_(trace) {}
    void onDiscover(NodeId n) { trace_.events.push_back(encodeEvent(TraceEvent::Discover, n)); }
    void onExpand(NodeId n, std::size_t frontierSize) {
        trace_.events.push_back(encodeEvent(TraceEvent::Expand, n));
        trace_.frontierSizes.push_back(static_cast<std::uint32_t>(frontierSize));
    }

private:
    Trace& trace_;
};

}  // namespace pathcore
