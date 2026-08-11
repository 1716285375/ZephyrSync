#include "framework/session/network_shard.h"

namespace zephyr::session {

NetworkShard::NetworkShard(std::size_t shard_count)
    : queues_(shard_count) {}

ShardId NetworkShard::shard_for(SessionId session_id) const noexcept {
    std::size_t idx = session_id.hash() % queues_.size();
    return ShardId{static_cast<std::uint32_t>(idx)};
}

void NetworkShard::route(platform::io::IoCompletion&& comp) {
    // Extract session_id from user_context for routing.
    // The IoContext that submitted this I/O should have stored
    // the session_id there.
    SessionId sid{static_cast<std::uint32_t>(comp.user_context)};
    ShardId target = shard_for(sid);
    queues_[target.index].push(std::move(comp));
}

std::vector<platform::io::IoCompletion>
NetworkShard::drain(ShardId shard) {
    return queues_[shard.index].drain();
}

std::size_t NetworkShard::total_pending() const noexcept {
    std::size_t total = 0;
    for (const auto& q : queues_) {
        total += q.pending();
    }
    return total;
}

}  // namespace zephyr::session
