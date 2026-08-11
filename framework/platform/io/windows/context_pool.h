#pragma once

#include "framework/platform/io/windows/overlapped_context.h"
#include "framework/platform/socket/socket_error.h"
#include "common/base/result.h"

#include <cstddef>
#include <memory>
#include <vector>

namespace zephyr::platform::io {

/// Pre-allocated pool of OverlappedContext objects.
///
/// Replaces new/delete for OverlappedContext allocation.
/// Not thread-safe — designed for single-threaded or shard-local use.
class ContextPool {
public:
    explicit ContextPool(std::size_t count)
        : pool_(), free_list_() {
        pool_.reserve(count);
        free_list_.reserve(count);
        for (std::size_t i = 0; i < count; ++i) {
            pool_.push_back(std::make_unique<OverlappedContext>());
            free_list_.push_back(pool_.back().get());
        }
    }

    ContextPool(ContextPool&&)            = delete;
    ContextPool& operator=(ContextPool&&) = delete;
    ContextPool(const ContextPool&)       = delete;
    ContextPool& operator=(const ContextPool&) = delete;

    /// Borrow an OverlappedContext.  Returns error if exhausted.
    [[nodiscard]] common::Result<OverlappedContext*,
                                 platform::SocketError>
    acquire() {
        if (free_list_.empty()) {
            return platform::SocketError{
                -1, "ContextPool::acquire",
                "Pool exhausted — all contexts in flight"};
        }
        auto* ctx = free_list_.back();
        free_list_.pop_back();
        ctx->reset();
        return ctx;
    }

    /// Return a context to the pool.
    void release(OverlappedContext* ctx) {
        ctx->reset();
        free_list_.push_back(ctx);
    }

    [[nodiscard]] std::size_t available() const noexcept {
        return free_list_.size();
    }
    [[nodiscard]] std::size_t total() const noexcept {
        return pool_.size();
    }

private:
    std::vector<std::unique_ptr<OverlappedContext>> pool_;
    std::vector<OverlappedContext*>                 free_list_;
};

}  // namespace zephyr::platform::io
