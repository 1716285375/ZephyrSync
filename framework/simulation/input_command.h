#pragma once

#include <cstdint>

namespace zephyr::simulation {

struct InputCommand {
    std::uint16_t input_sequence = 0;
    std::uint32_t client_tick    = 0;
    std::int8_t   move_x         = 0;   // [-127, 127]
    std::int8_t   move_y         = 0;   // [-127, 127]
    std::uint16_t aim_angle      = 0;   // [0, 65535] => [0deg, 360deg)
    std::uint16_t buttons        = 0;   // bitmask
};

}  // namespace zephyr::simulation
