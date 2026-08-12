#pragma once

#include "framework/net/ack_contracts.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace zephyr::net {

/// Tracks recently sent packets so that incoming ACKs can be
/// matched back to send times (for RTT sampling).
///
/// Handles sequence wrap-around via a ring buffer indexed by
/// sequence % kMaxTracked.
class SentPacketTracker {
public:
    static constexpr std::size_t kMaxTracked = 256;

    /// Record that a packet was sent at `send_time`.
    void record_sent(std::uint16_t sequence,
                     AcknowledgedPacket::TimePoint send_time) {
        auto& e = entries_[sequence % kMaxTracked];
        e.valid = true;
        e.sequence = sequence;
        e.send_time = send_time;
    }

    /// Process a peer ACK (latest sequence + 32-bit bitfield).
    ///
    /// Produces AcknowledgedPacket entries for every acknowledged
    /// packet that is still tracked.  The caller (Session) feeds
    /// these to the RTTEstimator.
    [[nodiscard]] std::vector<AcknowledgedPacket> process_acks(
        std::uint16_t ack_sequence,
        std::uint32_t ack_bits,
        AcknowledgedPacket::TimePoint ack_time) {
        std::vector<AcknowledgedPacket> result;

        // 1. The latest acknowledged sequence itself
        collect_ack(ack_sequence, ack_time, result);

        // 2. The 32 preceding sequences encoded in the bitfield
        for (int i = 0; i < 32; ++i) {
            if (ack_bits & (1u << i)) {
                std::uint16_t seq = static_cast<std::uint16_t>(
                    ack_sequence - (i + 1));
                collect_ack(seq, ack_time, result);
            }
        }

        return result;
    }

    /// Number of tracked (unacked) packets.
    [[nodiscard]] std::size_t tracked_count() const noexcept {
        std::size_t count = 0;
        for (const auto& e : entries_) {
            if (e.valid) ++count;
        }
        return count;
    }

    /// Clear all tracked packets.
    void clear() noexcept {
        for (auto& e : entries_) e.valid = false;
    }

private:
    struct Entry {
        bool valid = false;
        std::uint16_t sequence = 0;
        AcknowledgedPacket::TimePoint send_time{};
    };

    void collect_ack(std::uint16_t seq,
                     AcknowledgedPacket::TimePoint ack_time,
                     std::vector<AcknowledgedPacket>& out) {
        auto& e = entries_[seq % kMaxTracked];
        if (e.valid && e.sequence == seq) {
            out.push_back(AcknowledgedPacket{
                seq, e.send_time, ack_time});
            e.valid = false;  // consumed — no duplicate ACK processing
        }
    }

    std::array<Entry, kMaxTracked> entries_{};
};

}  // namespace zephyr::net
