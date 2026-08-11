#pragma once

#include "framework/session/shard_id.h"
#include "common/base/session_id.h"
#include "framework/platform/io/io_completion.h"

#include <cstddef>
#include <cstdint>
#include <mutex>
#include <vector>

namespace zephyr::session {

/// One shard's incoming work queue.
///
/// Worker threads push IoCompletions here.  The game thread drains
/// them with drain().  Protected by a mutex — contention is low
/// because each session maps to exactly one shard.
class ShardQueue {
public:
    /// Push a completion into this shard's queue (called from I/O workers).
    void push(platform::io::IoCompletion&& comp) {
        std::lock_guard lock(mutex_);
        queue_.push_back(std::move(comp));
    }

    /// Drain all pending completions (called from game thread).
    [[nodiscard]] std::vector<platform::io::IoCompletion> drain() {
        std::lock_guard lock(mutex_);
        std::vector<platform::io::IoCompletion> result;
        result.swap(queue_);
        return result;
    }

    [[nodiscard]] std::size_t pending() const noexcept {
        std::lock_guard lock(mutex_);
        return queue_.size();
    }

private:
    mutable std::mutex                         mutex_;
    std::vector<platform::io::IoCompletion> queue_;
};

/// Routes incoming I/O completions to N shards by session_id hash.
///
/// Creates N ShardQueues.  Callers (typically the WorkerPool's
/// completion handler) call route() to push completions into the
/// correct shard.  The game thread calls drain(shard_id) to pull
/// completions.
class NetworkShard {
public:
    /// Create `shard_count` shards.
    explicit NetworkShard(std::size_t shard_count);

    /// Map a session_id to its owning shard.
    [[nodiscard]] ShardId shard_for(SessionId session_id) const noexcept;

    /// Route a completion to the correct shard (thread-safe).
    void route(platform::io::IoCompletion&& comp);

    /// Drain completions from a specific shard.
    [[nodiscard]] std::vector<platform::io::IoCompletion>
    drain(ShardId shard);

    [[nodiscard]] std::size_t shard_count() const noexcept {
        return queues_.size();
    }

    /// Total pending completions across all shards.
    [[nodiscard]] std::size_t total_pending() const noexcept;

private:
    std::vector<ShardQueue> queues_;
};

}  // namespace zephyr::session
