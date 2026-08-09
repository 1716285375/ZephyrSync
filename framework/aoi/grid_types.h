#pragma once

#include <cstdint>
#include <cmath>
#include <functional>

namespace zephyr::aoi {

using EntityId = std::uint32_t;

struct CellCoord {
    std::int32_t x = 0;
    std::int32_t y = 0;

    bool operator==(const CellCoord& o) const noexcept { return x == o.x && y == o.y; }
    bool operator!=(const CellCoord& o) const noexcept { return !(*this == o); }
};

struct SpatialEntry {
    EntityId entity_id = 0;
    CellCoord cell{};
    float position_x = 0.0f;
    float position_y = 0.0f;
    std::uint32_t category_mask = 0xFFFFFFFF;
};

struct GridConfig {
    float cell_size = 10.0f;
    float enter_radius = 20.0f;
    float exit_radius = 24.0f;
};

inline CellCoord cell_from_position(float x, float y, float cell_size) noexcept {
    return {
        static_cast<std::int32_t>(std::floor(x / cell_size)),
        static_cast<std::int32_t>(std::floor(y / cell_size))
    };
}

}  // namespace zephyr::aoi

// Hash for CellCoord
template <>
struct std::hash<zephyr::aoi::CellCoord> {
    std::size_t operator()(const zephyr::aoi::CellCoord& c) const noexcept {
        return static_cast<std::size_t>(c.x) * 0x1f1f1f1f
             ^ static_cast<std::size_t>(c.y);
    }
};
