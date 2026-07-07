#pragma once

#include <cstdint>
#include <array>
#include <cmath>

namespace zephyr::lag_compensation {

struct HistoricalState {
    std::uint32_t server_tick = 0;
    float position_x = 0.0f;
    float position_y = 0.0f;
    float rotation_deg = 0.0f;
    float hit_radius = 0.45f;
    bool active = false;
};

template <std::size_t Capacity>
class HistoryBuffer {
public:
    void push(const HistoricalState& state) noexcept {
        buffer_[write_index_] = state;
        write_index_ = (write_index_ + 1) % Capacity;
        if (count_ < Capacity) ++count_;
    }

    const HistoricalState* find(std::uint32_t server_tick) const noexcept {
        for (std::size_t i = 0; i < count_; ++i) {
            std::size_t idx = (write_index_ + Capacity - 1 - i) % Capacity;
            if (buffer_[idx].server_tick == server_tick) {
                return &buffer_[idx];
            }
        }
        return nullptr;
    }

    const HistoricalState* interpolate(std::uint32_t server_tick) const noexcept {
        const HistoricalState* before = nullptr;
        const HistoricalState* after = nullptr;

        for (std::size_t i = 0; i < count_; ++i) {
            std::size_t idx = (write_index_ + Capacity - 1 - i) % Capacity;
            std::uint32_t t = buffer_[idx].server_tick;

            if (t <= server_tick && (!before || t > before->server_tick)) {
                before = &buffer_[idx];
            }
            if (t >= server_tick && (!after || t < after->server_tick)) {
                after = &buffer_[idx];
            }
        }

        if (before && after && before != after) {
            return before;  // MVP: return closest before state
        }
        return before ? before : after;
    }

    void clear() noexcept { count_ = 0; write_index_ = 0; }
    [[nodiscard]] std::size_t size() const noexcept { return count_; }

private:
    std::array<HistoricalState, Capacity> buffer_{};
    std::size_t write_index_ = 0;
    std::size_t count_ = 0;
};

}  // namespace zephyr::lag_compensation
