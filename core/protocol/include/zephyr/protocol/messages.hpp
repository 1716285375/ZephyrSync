#pragma once

#include "zephyr/protocol/protocol_constants.hpp"

#include <cstdint>
#include <cstddef>

namespace zephyr::protocol {

struct PacketHeader {
    std::uint16_t magic           = kProtocolMagic;
    std::uint8_t  protocol_version = kProtocolVersion;
    std::uint8_t  packet_flags     = 0;
    std::uint32_t session_id       = 0;
    std::uint16_t packet_sequence  = 0;
    std::uint16_t ack_sequence     = 0;
    std::uint32_t ack_bits         = 0;
    std::uint32_t sender_tick      = 0;
    std::uint16_t payload_bytes    = 0;

    static constexpr std::size_t encoded_size = 22;
};

struct MessageFrame {
    std::uint8_t  message_type    = 0;
    std::uint8_t  channel         = 0;
    std::uint8_t  message_flags   = 0;
    std::uint8_t  reserved        = 0;
    std::uint16_t message_sequence = 0;
    std::uint16_t body_bytes      = 0;

    static constexpr std::size_t header_size = 8;
};

}  // namespace zephyr::protocol
