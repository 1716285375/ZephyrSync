#pragma once

#include <cstdint>
#include <concepts>
#include <limits>

namespace zephyr::common {

template <std::unsigned_integral T>
constexpr bool sequence_more_recent(T a, T b) noexcept {
    using Signed = std::make_signed_t<T>;
    constexpr auto kHalfRange = T{1} << (std::numeric_limits<T>::digits - 1);
    auto diff = static_cast<Signed>(a - b);
    return diff > 0 && static_cast<T>(diff) < kHalfRange;
}

constexpr bool sequence_more_recent_u16(std::uint16_t a, std::uint16_t b) noexcept {
    return static_cast<std::int16_t>(a - b) > 0;
}

}  // namespace zephyr::common
