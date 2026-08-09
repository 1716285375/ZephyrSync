#pragma once

#include <cstdint>
#include <algorithm>
#include <cmath>

namespace zephyr::replication {

// Position: [-1024m, 1023.96875m], 1/32m precision
constexpr float kPositionMin  = -1024.0f;
constexpr float kPositionMax  =  1023.96875f;
constexpr float kPositionPrec =  1.0f / 32.0f;

inline std::int16_t quantize_position(float value) noexcept {
    float clamped = std::clamp(value, kPositionMin, kPositionMax);
    return static_cast<std::int16_t>(std::round(clamped * 32.0f));
}

inline float dequantize_position(std::int16_t encoded) noexcept {
    return static_cast<float>(encoded) / 32.0f;
}

// Velocity: [-64m/s, 63.984375m/s], 1/64 precision
constexpr float kVelocityMin  = -64.0f;
constexpr float kVelocityMax  =  63.984375f;
constexpr float kVelocityPrec =  1.0f / 64.0f;

inline std::int16_t quantize_velocity(float value) noexcept {
    float clamped = std::clamp(value, kVelocityMin, kVelocityMax);
    return static_cast<std::int16_t>(std::round(clamped * 64.0f));
}

inline float dequantize_velocity(std::int16_t encoded) noexcept {
    return static_cast<float>(encoded) / 64.0f;
}

// Rotation: [0deg, 360deg), uint16: 0->0deg, 65535->~360deg
inline std::uint16_t quantize_rotation(float degrees) noexcept {
    float normalized = std::fmod(degrees, 360.0f);
    if (normalized < 0.0f) normalized += 360.0f;
    return static_cast<std::uint16_t>(std::round(normalized * (65536.0f / 360.0f)));
}

inline float dequantize_rotation(std::uint16_t encoded) noexcept {
    return static_cast<float>(encoded) * (360.0f / 65536.0f);
}

// Changed mask bits
enum class EntityChangedMask : std::uint8_t {
    kPositionX  = 1 << 0,
    kPositionY  = 1 << 1,
    kVelocityX  = 1 << 2,
    kVelocityY  = 1 << 3,
    kRotation   = 1 << 4,
    kHealth     = 1 << 5,
    kStateFlags = 1 << 6,
};

inline std::uint8_t compute_changed_mask(
    float a_x, float a_y, float a_vx, float a_vy, float a_rot, std::uint16_t a_hp, std::uint16_t a_flags,
    float b_x, float b_y, float b_vx, float b_vy, float b_rot, std::uint16_t b_hp, std::uint16_t b_flags) noexcept
{
    std::uint8_t mask = 0;
    if (quantize_position(a_x) != quantize_position(b_x))       mask |= static_cast<std::uint8_t>(EntityChangedMask::kPositionX);
    if (quantize_position(a_y) != quantize_position(b_y))       mask |= static_cast<std::uint8_t>(EntityChangedMask::kPositionY);
    if (quantize_velocity(a_vx) != quantize_velocity(b_vx))     mask |= static_cast<std::uint8_t>(EntityChangedMask::kVelocityX);
    if (quantize_velocity(a_vy) != quantize_velocity(b_vy))     mask |= static_cast<std::uint8_t>(EntityChangedMask::kVelocityY);
    if (quantize_rotation(a_rot) != quantize_rotation(b_rot))   mask |= static_cast<std::uint8_t>(EntityChangedMask::kRotation);
    if (a_hp != b_hp)                                           mask |= static_cast<std::uint8_t>(EntityChangedMask::kHealth);
    if (a_flags != b_flags)                                     mask |= static_cast<std::uint8_t>(EntityChangedMask::kStateFlags);
    return mask;
}

}  // namespace zephyr::replication
