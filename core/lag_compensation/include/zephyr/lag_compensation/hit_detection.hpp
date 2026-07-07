#pragma once

#include "zephyr/lag_compensation/history_buffer.hpp"

#include <cstdint>
#include <cmath>
#include <vector>

namespace zephyr::lag_compensation {

struct FireCommand {
    std::uint16_t input_sequence = 0;
    std::uint32_t client_tick    = 0;
    std::uint16_t weapon_id      = 0;
    std::uint16_t aim_angle      = 0;       // [0, 65535]
    std::uint16_t shot_sequence  = 0;
};

struct HitResult {
    bool hit = false;
    std::uint32_t target_entity = 0;
    float hit_distance = 0.0f;
    std::uint32_t rewind_tick = 0;
};

constexpr std::uint32_t kMaxRewindTicks = 15;    // 250ms @ 60Hz
constexpr float kMaxWeaponRange = 50.0f;

inline HitResult detect_hit(const FireCommand& cmd,
                            std::uint32_t rewind_tick,
                            float origin_x, float origin_y,
                            const HistoryBuffer<32>& target_history) {
    HitResult result{};
    result.rewind_tick = rewind_tick;

    const auto* target_state = target_history.interpolate(rewind_tick);
    if (!target_state || !target_state->active) return result;

    float aim_rad = static_cast<float>(cmd.aim_angle) * (2.0f * 3.14159265f / 65536.0f);
    float dir_x = std::cos(aim_rad);
    float dir_y = std::sin(aim_rad);

    // Ray-circle intersection
    float to_target_x = target_state->position_x - origin_x;
    float to_target_y = target_state->position_y - origin_y;

    float proj = to_target_x * dir_x + to_target_y * dir_y;
    if (proj < 0.0f || proj > kMaxWeaponRange) return result;

    float closest_x = origin_x + dir_x * proj;
    float closest_y = origin_y + dir_y * proj;

    float dist_x = closest_x - target_state->position_x;
    float dist_y = closest_y - target_state->position_y;
    float dist_sq = dist_x * dist_x + dist_y * dist_y;

    float radius = target_state->hit_radius;
    if (dist_sq <= radius * radius) {
        result.hit = true;
        result.hit_distance = proj;
    }
    return result;
}

}  // namespace zephyr::lag_compensation
