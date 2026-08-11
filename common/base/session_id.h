#pragma once

#include <cstdint>
#include <functional>

namespace zephyr::session {

/// Strongly-typed session identifier.
///
/// Wraps a u32 to prevent accidental mixing with other identifiers
/// (entity IDs, sequence numbers, etc.).  kInvalidSessionId (0) is
/// reserved — valid sessions start at 1.
struct SessionId {
    std::uint32_t value = 0;

    [[nodiscard]] bool operator==(SessionId other) const noexcept {
        return value == other.value;
    }
    [[nodiscard]] bool operator!=(SessionId other) const noexcept {
        return value != other.value;
    }

    /// True if this is a valid (non-zero) session.
    [[nodiscard]] explicit operator bool() const noexcept {
        return value != 0;
    }

    /// Hash support for unordered_map / unordered_set.
    [[nodiscard]] std::size_t hash() const noexcept {
        return std::hash<std::uint32_t>{}(value);
    }
};

constexpr SessionId kInvalidSessionId{0};

}  // namespace zephyr::session

// std::hash specialization
template <>
struct std::hash<zephyr::session::SessionId> {
    std::size_t operator()(zephyr::session::SessionId id) const noexcept {
        return id.hash();
    }
};
