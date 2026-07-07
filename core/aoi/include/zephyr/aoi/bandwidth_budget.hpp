#pragma once

#include <cstdint>
#include <cstddef>
#include <algorithm>

namespace zephyr::aoi {

struct BandwidthBudget {
    static constexpr std::size_t kDefaultBytesPerSecond = 64 * 1024;  // 64 KB/s
    static constexpr std::size_t kWindowSeconds = 1;

    BandwidthBudget(std::size_t bytes_per_second = kDefaultBytesPerSecond)
        : budget_per_window_(bytes_per_second) {}

    bool try_spend(std::size_t bytes) noexcept {
        if (used_ + bytes > budget_per_window_) return false;
        used_ += bytes;
        return true;
    }

    void reset() noexcept { used_ = 0; }

    [[nodiscard]] std::size_t remaining() const noexcept {
        return used_ < budget_per_window_ ? budget_per_window_ - used_ : 0;
    }

    [[nodiscard]] float utilization() const noexcept {
        return static_cast<float>(used_) / static_cast<float>(budget_per_window_);
    }

private:
    std::size_t budget_per_window_;
    std::size_t used_ = 0;
};

struct EntityPriority {
    EntityId entity_id = 0;
    float score = 0.0f;
    bool is_new = false;       // Priority for newly entered entities
    bool is_local_player = false;
};

inline float compute_priority_score(float distance, bool is_new, bool is_local_player) noexcept {
    float score = 0.0f;
    if (is_local_player) return 1000.0f;

    // Base: closer entities have higher priority
    score += std::max(0.0f, 100.0f - distance * 2.0f);

    // New spawns get a boost
    if (is_new) score += 200.0f;

    return score;
}

}  // namespace zephyr::aoi
