#pragma once

#include "framework/platform/io/io_completion.h"
#include "framework/session/network_shard.h"
#include "framework/session/session_manager.h"
#include "protocol/binary/packet_encoder.h"
#include "protocol/binary/packet_decoder.h"
#include "common/base/result.h"
#include "common/base/transport_error.h"

#include <cstddef>
#include <span>

namespace zephyr::net {

/// Bridges platform I/O, packet codec, and session management.
///
/// Receives raw IoCompletions from the async I/O layer and converts
/// them into routed Packets via:
///   IoCompletion → PacketDecoder → NetworkShard → Session
///
/// For outgoing data:
///   Session + metadata + payload → PacketEncoder → wire bytes
class PacketTransport {
public:
    PacketTransport(session::NetworkShard& shard,
                    session::SessionManager& sessions)
        : shard_(shard), sessions_(sessions) {}

    /// Process an incoming IoCompletion.
    ///
    /// Decodes the raw datagram and routes it to the owning shard.
    /// The shard then queues it for the game thread to process.
    ///
    /// Returns the decoded Packet on success, or TransportError.
    [[nodiscard]] common::Result<net::Packet, transport::TransportError>
    ingest(platform::io::IoCompletion& comp) {
        // Decode
        auto result = decoder_.decode(
            std::span<const std::byte>(comp.buffer.data(),
                                       comp.bytes_transferred),
            comp.remote_endpoint);
        if (result.is_err()) {
            return result.error();
        }

        auto pkt = std::move(result.value());

        // Ensure session_id is set from the packet header
        // (PacketDecoder already extracts it from PacketHeader)

        // Route to the correct shard
        shard_.route(std::move(comp));

        return pkt;
    }

    /// Encode an outgoing packet into a wire-format buffer.
    ///
    /// Writes the encoded datagram into `out_buffer` and returns
    /// the number of bytes written.
    [[nodiscard]] common::Result<std::size_t, transport::TransportError>
    prepare_send(std::span<std::byte> out_buffer,
                 const net::PacketMetadata& meta,
                 std::span<const std::byte> payload) {
        return encoder_.encode(out_buffer, meta, payload);
    }

    [[nodiscard]] session::NetworkShard& shard() noexcept { return shard_; }
    [[nodiscard]] session::SessionManager& sessions() noexcept {
        return sessions_;
    }

private:
    session::NetworkShard& shard_;
    session::SessionManager& sessions_;
    protocol::PacketDecoder decoder_;
    protocol::PacketEncoder encoder_;
};

}  // namespace zephyr::net
