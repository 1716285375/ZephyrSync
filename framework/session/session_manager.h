#pragma once

#include "framework/session/session.h"
#include "common/base/result.h"
#include "common/base/transport_error.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <mutex>
#include <random>
#include <unordered_map>
#include <vector>

namespace zephyr::session {

/// Owns and manages all client sessions.
///
/// Thread-safe — create/lookup/remove may be called from
/// different shard workers.  The lookup path is lock-free
/// in the common case (returning a pointer that is stable
/// until remove is called).
///
/// Lifecycle:
///   1. SessionManager is created with N shards
///   2. create_session(endpoint, shard) → SessionId
///   3. lookup(session_id) → Session*
///   4. remove_session(session_id)
class SessionManager {
public:
    explicit SessionManager(std::size_t shard_count);

    /// Create a new session on the given shard.
    /// Returns the assigned SessionId.
    [[nodiscard]] transport::TransportError
    create_session(const net::Endpoint& endpoint, ShardId shard,
                   SessionId& out_id);

    /// Look up a session by id.  Returns nullptr if not found.
    [[nodiscard]] Session* lookup(SessionId id);

    /// Remove a session.  Returns true if it existed.
    bool remove_session(SessionId id);

    /// Call `fn` for every session on a given shard.
    void for_each_on_shard(ShardId shard,
                           const std::function<void(Session&)>& fn);

    /// Total session count across all shards.
    [[nodiscard]] std::size_t count() const noexcept;

    /// Session count on a specific shard.
    [[nodiscard]] std::size_t count_on_shard(ShardId shard) const noexcept;

private:
    SessionId allocate_id();

    mutable std::mutex mutex_;
    std::unordered_map<SessionId, Session> sessions_;
    std::vector<std::size_t> shard_counts_;
    std::mt19937 rng_;
};

}  // namespace zephyr::session
