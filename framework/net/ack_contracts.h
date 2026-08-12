#pragma once

#include <chrono>
#include <cstdint>

namespace zephyr::net {

/// A packet that has been acknowledged by the peer.
///
/// This is the contract type consumed by RTTEstimator:
///   sample_rtt = ack_time - send_time
struct AcknowledgedPacket {
    using Clock = std::chrono::steady_clock;
    using TimePoint = Clock::time_point;

    /// Sequence number of the acknowledged packet.
    std::uint16_t sequence = 0;

    /// When this packet was originally sent.
    TimePoint send_time{};

    /// When the peer's ACK arrived.
    TimePoint ack_time{};
};

}  // namespace zephyr::net
