#pragma once

#include "common/base/session_id.h"
#include "framework/session/shard_id.h"
#include "framework/net/endpoint.h"

#include <chrono>
#include <cstdint>
#include <string>

namespace zephyr::session {

/// Lifecycle state of a client session.
enum class ConnectionState : std::uint8_t {
    /// Initial state — not yet connected.
    Disconnected = 0,

    /// Connection handshake in progress.
    Connecting = 1,

    /// Fully connected and exchanging game data.
    Connected = 2,

    /// No data received within the expected window.
    TimedOut = 3,

    /// Graceful disconnect in progress.
    Closing = 4,
};

/// Per-session state owned by a NetworkShard.
///
/// Stores identity, connection state, and timestamps.
/// Transport-level data (ACK, RTT, reliable channel) is added
/// by later layers via composition.
struct Session {
    /// Unique session identifier (assigned by SessionManager).
    SessionId id = kInvalidSessionId;

    /// Owning shard index.
    ShardId shard;

    /// Remote client endpoint.
    net::Endpoint endpoint;

    /// Current connection state.
    ConnectionState state = ConnectionState::Disconnected;

    /// Clock for timestamps.
    using Clock = std::chrono::steady_clock;
    using TimePoint = Clock::time_point;

    /// When this session was created.
    TimePoint created_at{};

    /// Last time we received data from the client.
    TimePoint last_receive_at{};

    /// Last time we sent data to the client.
    TimePoint last_send_at{};

    /// Human-readable label for logging.
    std::string to_string() const {
        return "Session{" + std::to_string(id.value) + "}";
    }
};

}  // namespace zephyr::session
