#pragma once

#include <cstddef>
#include <cstdint>

namespace zephyr::session {

/// Identifies a shard within a NetworkShard instance.
/// Values are always in [0, N-1] where N is the total shard count.
struct ShardId {
    std::uint32_t index = 0;

    [[nodiscard]] bool operator==(ShardId other) const noexcept {
        return index == other.index;
    }
    [[nodiscard]] bool operator!=(ShardId other) const noexcept {
        return index != other.index;
    }
};

}  // namespace zephyr::session
