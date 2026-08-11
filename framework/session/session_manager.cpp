#include "framework/session/session_manager.h"

#include <algorithm>

namespace zephyr::session {

SessionManager::SessionManager(std::size_t shard_count)
    : shard_counts_(shard_count, 0)
    , rng_(std::random_device{}()) {}

transport::TransportError
SessionManager::create_session(const net::Endpoint& endpoint,
                               ShardId shard, SessionId& out_id) {
    std::lock_guard lock(mutex_);
    SessionId id = allocate_id();

    Session session;
    session.id        = id;
    session.shard     = shard;
    session.endpoint  = endpoint;
    session.state     = ConnectionState::Connecting;
    session.created_at = Session::Clock::now();

    sessions_[id] = session;
    shard_counts_[shard.index]++;

    out_id = id;
    return transport::TransportError{};
}

Session* SessionManager::lookup(SessionId id) {
    std::lock_guard lock(mutex_);
    auto it = sessions_.find(id);
    if (it == sessions_.end()) return nullptr;
    return &it->second;
}

bool SessionManager::remove_session(SessionId id) {
    std::lock_guard lock(mutex_);
    auto it = sessions_.find(id);
    if (it == sessions_.end()) return false;

    shard_counts_[it->second.shard.index]--;
    sessions_.erase(it);
    return true;
}

void SessionManager::for_each_on_shard(
    ShardId shard, const std::function<void(Session&)>& fn) {
    std::lock_guard lock(mutex_);
    for (auto& [id, session] : sessions_) {
        if (session.shard == shard) {
            fn(session);
        }
    }
}

std::size_t SessionManager::count() const noexcept {
    std::lock_guard lock(mutex_);
    return sessions_.size();
}

std::size_t SessionManager::count_on_shard(ShardId shard) const noexcept {
    std::lock_guard lock(mutex_);
    return shard_counts_[shard.index];
}

SessionId SessionManager::allocate_id() {
    // Generate a random non-zero session id
    std::uniform_int_distribution<std::uint32_t> dist(1, 0xFFFFFFFF);
    SessionId id;
    do {
        id = SessionId{dist(rng_)};
    } while (sessions_.contains(id));
    return id;
}

}  // namespace zephyr::session
