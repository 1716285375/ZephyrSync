#pragma once

#include <cstdint>

namespace zephyr::common {

using Tick = std::uint32_t;

constexpr double kTickRate = 60.0;
constexpr double kSnapshotRate = 20.0;
constexpr std::int64_t kTickIntervalNs = 16'666'667;
constexpr int kSnapshotIntervalTicks = 3;

}  // namespace zephyr::common
