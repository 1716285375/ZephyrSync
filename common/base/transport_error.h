#pragma once

#include <cstdint>
#include <string>

namespace zephyr::transport {

/// Errors returned by transport-layer operations.
///
/// Distinct from platform::SocketError (which covers socket-level
/// failures).  TransportError is about session, routing, and
/// protocol-level problems.
struct TransportError {
    enum class Code : std::uint8_t {
        /// No error — operation succeeded.
        None = 0,

        /// The session ID is not recognised by the local shard.
        UnknownSession = 1,

        /// Packet decoding failed (invalid magic, version mismatch,
        /// truncated payload).
        InvalidPacket = 2,

        /// Payload exceeds the maximum allowed datagram size.
        PacketTooLarge = 3,

        /// The target session exists but is in a state that cannot
        /// accept new packets (closed, timed out).
        SessionClosed = 4,

        /// The session's send buffer is full (back-pressure).
        BufferFull = 5,

        /// No data received within the expected window.
        Timeout = 6,
    };

    Code code = Code::None;
    std::string message;
};

}  // namespace zephyr::transport
