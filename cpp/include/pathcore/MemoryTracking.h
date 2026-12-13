#pragma once

#include <cstddef>
#include <memory_resource>

namespace pathcore {

// Counts bytes requested by containers that use this resource and records the peak.
// Scope (stated wherever the number is shown): search-state containers only.
// Excludes allocator bookkeeping, fragmentation, the stack, the returned path and the WASM runtime.
class CountingResource final : public std::pmr::memory_resource {
public:
    explicit CountingResource(std::pmr::memory_resource* upstream = std::pmr::new_delete_resource()) noexcept
        : upstream_(upstream) {}

    [[nodiscard]] std::size_t currentBytes() const noexcept { return current_; }
    [[nodiscard]] std::size_t peakBytes() const noexcept { return peak_; }

private:
    void* do_allocate(std::size_t bytes, std::size_t alignment) override {
        void* p = upstream_->allocate(bytes, alignment);
        current_ += bytes;
        if (current_ > peak_) peak_ = current_;
        return p;
    }
    void do_deallocate(void* p, std::size_t bytes, std::size_t alignment) override {
        upstream_->deallocate(p, bytes, alignment);
        current_ -= bytes;
    }
    [[nodiscard]] bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        return this == &other;
    }

    std::pmr::memory_resource* upstream_;
    std::size_t current_ = 0;
    std::size_t peak_ = 0;
};

}  // namespace pathcore
