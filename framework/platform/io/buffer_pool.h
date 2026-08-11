#pragma once

#include "framework/platform/io/packet_buffer.h"
#include "framework/platform/socket/socket_error.h"
#include "common/base/result.h"

#include <cstddef>
#include <mutex>
#include <vector>

namespace zephyr::platform::io {

class BufferPool;

// ============================================================
/// Move-only handle to a buffer borrowed from a BufferPool.
///
/// On destruction (or move-assignment), the buffer is automatically
/// returned to the pool.  This avoids shared_ptr atomic overhead
/// on the hot networking path.
class BufferLease {
public:
    BufferLease() = default;

    ~BufferLease() {
        if (pool_ && buffer_) {
            pool_->release(buffer_);
        }
    }

    BufferLease(BufferLease&& other) noexcept
        : pool_(other.pool_), buffer_(other.buffer_) {
        other.pool_   = nullptr;
        other.buffer_ = nullptr;
    }

    BufferLease& operator=(BufferLease&& other) noexcept {
        if (this != &other) {
            if (pool_ && buffer_) pool_->release(buffer_);
            pool_   = other.pool_;
            buffer_ = other.buffer_;
            other.pool_   = nullptr;
            other.buffer_ = nullptr;
        }
        return *this;
    }

    BufferLease(const BufferLease&)            = delete;
    BufferLease& operator=(const BufferLease&) = delete;

    [[nodiscard]] PacketBuffer* operator->() noexcept { return buffer_; }
    [[nodiscard]] const PacketBuffer* operator->() const noexcept {
        return buffer_;
    }
    [[nodiscard]] PacketBuffer& operator*() noexcept { return *buffer_; }
    [[nodiscard]] const PacketBuffer& operator*() const noexcept {
        return *buffer_;
    }
    [[nodiscard]] PacketBuffer* get() noexcept { return buffer_; }
    [[nodiscard]] const PacketBuffer* get() const noexcept {
        return buffer_;
    }
    [[nodiscard]] bool is_valid() const noexcept { return buffer_ != nullptr; }

private:
    friend class BufferPool;
    BufferLease(BufferPool* pool, PacketBuffer* buf)
        : pool_(pool), buffer_(buf) {}

    BufferPool*   pool_   = nullptr;
    PacketBuffer* buffer_ = nullptr;
};

// ============================================================
/// Thread-safe pre-allocated pool of PacketBuffer instances.
class BufferPool {
public:
    BufferPool(std::size_t count, std::size_t buffer_capacity)
        : buffers_(), free_list_() {
        buffers_.reserve(count);
        free_list_.reserve(count);
        for (std::size_t i = 0; i < count; ++i) {
            buffers_.emplace_back(buffer_capacity);
            free_list_.push_back(&buffers_.back());
        }
    }

    BufferPool(BufferPool&&)            = delete;
    BufferPool& operator=(BufferPool&&) = delete;
    BufferPool(const BufferPool&)       = delete;
    BufferPool& operator=(const BufferPool&) = delete;

    [[nodiscard]] common::Result<BufferLease, platform::SocketError>
    acquire() {
        std::lock_guard lock(mutex_);
        if (free_list_.empty()) {
            return platform::SocketError{
                -1, "BufferPool::acquire",
                "Pool exhausted — all buffers in flight"};
        }
        auto* buf = free_list_.back();
        free_list_.pop_back();
        buf->clear();
        return BufferLease(this, buf);
    }

    [[nodiscard]] std::size_t available() const noexcept {
        std::lock_guard lock(mutex_);
        return free_list_.size();
    }
    [[nodiscard]] std::size_t total() const noexcept {
        return buffers_.size();
    }

private:
    friend class BufferLease;

    void release(PacketBuffer* buf) {
        std::lock_guard lock(mutex_);
        buf->clear();
        free_list_.push_back(buf);
    }

    mutable std::mutex        mutex_;
    std::vector<PacketBuffer>  buffers_;
    std::vector<PacketBuffer*> free_list_;
};

}  // namespace zephyr::platform::io
