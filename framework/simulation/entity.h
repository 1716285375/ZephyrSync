#pragma once

#include <cstdint>

namespace zephyr::simulation {

using EntityId = std::uint32_t;

constexpr EntityId kInvalidEntityId = 0;

struct Vector2 {
    float x = 0.0f;
    float y = 0.0f;

    Vector2 operator+(const Vector2& o) const noexcept { return {x + o.x, y + o.y}; }
    Vector2 operator-(const Vector2& o) const noexcept { return {x - o.x, y - o.y}; }
    Vector2 operator*(float s) const noexcept { return {x * s, y * s}; }
    Vector2& operator+=(const Vector2& o) noexcept { x += o.x; y += o.y; return *this; }

    float length_sq() const noexcept { return x * x + y * y; }
};

struct Entity {
    EntityId   id        = kInvalidEntityId;
    Vector2    position{};
    Vector2    velocity{};
    float      rotation  = 0.0f;
    std::uint16_t health = 100;
    bool       active    = false;
};

}  // namespace zephyr::simulation
