#pragma once

#include <cstdint>
#include <algorithm>

namespace zephyr::lag_compensation {

struct TickMapper {
    std::int64_t client_to_server_offset = 0;  // client_tick - server_tick estimate

    void update_from_rtt(std::uint32_t client_tick, std::uint32_t server_tick_at_recv,
                         float rtt_ms) noexcept {
        // Half RTT to estimate when the input was generated
        float half_rtt_ticks = (rtt_ms / 1000.0f) * 60.0f;
        auto estimated_server_tick = server_tick_at_recv -
            static_cast<std::int32_t>(half_rtt_ticks);
        client_to_server_offset = static_cast<std::int64_t>(client_tick) -
            static_cast<std::int64_t>(estimated_server_tick);
    }

    [[nodiscard]] std::uint32_t estimate_server_tick(std::uint32_t client_tick) const noexcept {
        auto estimated = static_cast<std::int64_t>(client_tick) - client_to_server_offset;
        return static_cast<std::uint32_t>(std::max<std::int64_t>(0, estimated));
    }
};

}  // namespace zephyr::lag_compensation
