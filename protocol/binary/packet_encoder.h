#pragma once

#include "protocol/binary/byte_writer.h"
#include "framework/net/packet_metadata.h"
#include "common/base/transport_error.h"
#include "common/base/result.h"

#include <cstddef>
#include <cstdint>
#include <span>

namespace zephyr::protocol {

/// Encodes transport-level packets into wire-format datagrams.
///
/// Produces: [PacketHeader 22B][MessageFrame 8B][payload]
/// Total wire size: 30 + payload.size() bytes.
class PacketEncoder {
public:
    /// Encode a packet into `buffer`.
    ///
    /// Returns the number of bytes written on success.
    /// Returns TransportError::PacketTooLarge if buffer is too small.
    [[nodiscard]] common::Result<std::size_t, transport::TransportError>
    encode(std::span<std::byte> buffer,
           const net::PacketMetadata& meta,
           std::span<const std::byte> payload) const {
        constexpr std::size_t kHeaderSize =
            PacketHeader::encoded_size + MessageFrame::header_size;
        if (buffer.size() < kHeaderSize + payload.size()) {
            return transport::TransportError{
                transport::TransportError::Code::PacketTooLarge,
                "Buffer too small for payload"};
        }

        ByteWriter writer(buffer);

        // Write transport header
        PacketHeader hdr{};
        hdr.packet_sequence = meta.sequence;
        hdr.ack_sequence    = meta.ack_sequence;
        hdr.ack_bits        = meta.ack_bits;
        hdr.sender_tick     = meta.sender_tick;
        hdr.payload_bytes   = static_cast<std::uint16_t>(
            MessageFrame::header_size + payload.size());
        if (!writer.write_header(hdr)) {
            return transport::TransportError{
                transport::TransportError::Code::InvalidPacket,
                "Failed to write packet header"};
        }

        // Write message frame
        MessageFrame frame{};
        frame.message_type = meta.message_type;
        frame.body_bytes   = static_cast<std::uint16_t>(payload.size());
        if (!writer.write_frame(frame)) {
            return transport::TransportError{
                transport::TransportError::Code::InvalidPacket,
                "Failed to write message frame"};
        }

        // Write payload
        if (!writer.write_bytes(payload)) {
            return transport::TransportError{
                transport::TransportError::Code::InvalidPacket,
                "Failed to write payload"};
        }

        return writer.written();
    }
};

}  // namespace zephyr::protocol
