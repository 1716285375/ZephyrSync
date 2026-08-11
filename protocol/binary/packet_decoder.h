#pragma once

#include "protocol/binary/byte_reader.h"
#include "protocol/binary/protocol_constants.h"
#include "framework/net/packet_metadata.h"
#include "framework/net/endpoint.h"
#include "common/base/transport_error.h"
#include "common/base/result.h"
#include "common/base/session_id.h"

#include <cstddef>
#include <cstdint>
#include <span>

namespace zephyr::protocol {

/// Decodes wire-format datagrams into transport-level Packets.
///
/// Reads: [PacketHeader 22B][MessageFrame 8B][payload]
/// Validates magic, version, and size consistency.
class PacketDecoder {
public:
    /// Decode raw bytes into a Packet.
    ///
    /// The payload span inside the returned Packet points directly
    /// into `data` — the caller must keep `data` alive while using
    /// the Packet.
    [[nodiscard]] common::Result<net::Packet, transport::TransportError>
    decode(std::span<const std::byte> data,
           const net::Endpoint& remote) const {
        if (data.size() < kPacketHeaderSize + MessageFrame::header_size) {
            return transport::TransportError{
                transport::TransportError::Code::InvalidPacket,
                "Datagram too small for headers"};
        }

        ByteReader reader(data);

        // Read transport header
        PacketHeader hdr{};
        if (!reader.read_header(hdr)) {
            return transport::TransportError{
                transport::TransportError::Code::InvalidPacket,
                "Failed to read packet header"};
        }

        // Validate
        if (hdr.magic != kProtocolMagic) {
            return transport::TransportError{
                transport::TransportError::Code::InvalidPacket,
                "Invalid protocol magic"};
        }
        if (hdr.protocol_version != kProtocolVersion) {
            return transport::TransportError{
                transport::TransportError::Code::InvalidPacket,
                "Protocol version mismatch"};
        }

        // Read message frame
        MessageFrame frame{};
        if (!reader.read_frame(frame)) {
            return transport::TransportError{
                transport::TransportError::Code::InvalidPacket,
                "Failed to read message frame"};
        }

        // Validate payload size
        if (frame.body_bytes > reader.remaining()) {
            return transport::TransportError{
                transport::TransportError::Code::InvalidPacket,
                "Declared body_bytes exceeds remaining data"};
        }

        // Build result
        net::Packet pkt;
        pkt.metadata.sequence     = hdr.packet_sequence;
        pkt.metadata.ack_sequence = hdr.ack_sequence;
        pkt.metadata.ack_bits     = hdr.ack_bits;
        pkt.metadata.sender_tick  = hdr.sender_tick;
        pkt.metadata.message_type = frame.message_type;
        pkt.metadata.payload_length = frame.body_bytes;
        pkt.payload = reader.tail().subspan(0, frame.body_bytes);
        pkt.remote  = remote;
        pkt.session_id = session::SessionId{hdr.session_id};

        return pkt;
    }
};

}  // namespace zephyr::protocol
