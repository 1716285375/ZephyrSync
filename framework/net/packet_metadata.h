#pragma once

#include "common/base/session_id.h"
#include "framework/net/endpoint.h"

#include <cstdint>
#include <span>

namespace zephyr::net {

/// Metadata extracted from a decoded transport packet header.
///
/// This is the transport-level view of a packet — protocol-agnostic
/// fields that ACK, RTT, and reliable delivery layers consume.
struct PacketMetadata {
    /// Sender-assigned sequence number for this packet.
    std::uint16_t sequence = 0;

    /// Latest sequence the sender has received from us.
    std::uint16_t ack_sequence = 0;

    /// Bitfield of last 32 sequences received by the sender.
    std::uint32_t ack_bits = 0;

    /// Sender's current simulation tick.
    std::uint32_t sender_tick = 0;

    /// Protocol-level message type (maps to MessageFrame::message_type).
    std::uint8_t message_type = 0;

    /// Number of payload bytes inside this datagram.
    std::uint16_t payload_length = 0;
};

/// A fully decoded datagram ready for transport-layer processing.
///
/// Produced by PacketDecoder, consumed by PacketTransport / Session.
struct Packet {
    /// Header metadata.
    PacketMetadata metadata;

    /// Pointer to the payload bytes (non-owning view into IoCompletion buffer).
    std::span<const std::byte> payload;

    /// The remote endpoint that sent this datagram.
    Endpoint remote;

    /// Owning session (routed by NetworkShard).
    session::SessionId session_id;
};

}  // namespace zephyr::net
