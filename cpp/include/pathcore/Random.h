#pragma once

#include <cstdint>

namespace pathcore {

// SplitMix64 with our own bounded mapping. Standard <random> distributions are
// implementation-defined, so the same seed would give different mazes under
// libstdc++ (native) and libc++ (Emscripten). This generator is identical everywhere.
class Random {
public:
    explicit Random(std::uint64_t seed) noexcept : state_(seed) {}

    std::uint64_t next() noexcept {
        std::uint64_t z = (state_ += 0x9E3779B97F4A7C15ull);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        return z ^ (z >> 31);
    }

    // Unbiased integer in [0, bound) by rejection; bound must be > 0.
    std::uint32_t below(std::uint32_t bound) noexcept {
        const std::uint32_t threshold = (0u - bound) % bound;
        for (;;) {
            const auto r = static_cast<std::uint32_t>(next() >> 32);
            if (r >= threshold) return r % bound;
        }
    }

    // Uniform double in [0, 1) with 53 random bits.
    double unit() noexcept { return static_cast<double>(next() >> 11) * 0x1.0p-53; }

private:
    std::uint64_t state_;
};

}  // namespace pathcore
