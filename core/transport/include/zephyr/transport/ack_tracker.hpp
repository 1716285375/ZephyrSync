#pragma once

#include "zephyr/base/sequence_number.hpp"

#include <cstdint>
#include <bitset>

namespace zephyr::transport {

constexpr std::size_t kAckHistorySize = 32;

class AckTracker {
public:
    void record_received(std::uint16_t sequence) noexcept {
        if (!has_reference_) {
            latest_received_ = sequence;
            has_reference_ = true;
            return;
        }

        if (base::sequence_more_recent_u16(sequence, latest_received_)) {
            std::uint16_t offset = sequence - latest_received_;
            if (offset <= kAckHistorySize) {
                received_bits_ <<= offset;
            } else {
                received_bits_.reset();
            }
            latest_received_ = sequence;
        } else {
            std::uint16_t offset = latest_received_ - sequence;
            if (offset > 0 && offset <= kAckHistorySize) {
                received_bits_.set(offset - 1);
            }
        }
    }

    [[nodiscard]] std::uint16_t latest_received() const noexcept { return latest_received_; }
    [[nodiscard]] std::uint32_t ack_bits() const noexcept {
        return static_cast<std::uint32_t>(received_bits_.to_ulong());
    }
    [[nodiscard]] bool has_reference() const noexcept { return has_reference_; }

private:
    std::uint16_t latest_received_{0};
    std::bitset<kAckHistorySize> received_bits_{};
    bool has_reference_{false};
};

}  // namespace zephyr::transport
