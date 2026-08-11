#pragma once

#include "framework/platform/io/async_io_service.h"
#include "framework/platform/io/buffer_pool.h"
#include "framework/platform/io/windows/context_pool.h"
#include "framework/platform/io/windows/overlapped_context.h"
#include "common/base/result.h"

#include <WinSock2.h>
#include <memory>
#include <mutex>
#include <unordered_set>

namespace zephyr::platform::io {

/// Windows IOCP-backed implementation of AsyncIoService.
///
/// Owns an I/O completion port handle, BufferPool, and ContextPool.
/// Supports both single-threaded poll() and multi-threaded WorkerPool.
class IocpService : public AsyncIoService {
public:
    struct Config {
        std::size_t buffer_count  = 64;
        std::size_t buffer_size   = 1200;
        std::size_t context_count = 64;
    };

    static common::Result<std::unique_ptr<IocpService>,
                          platform::SocketError>
    create(const Config& cfg = Config{});

    ~IocpService() override;

    // -- AsyncIoService interface -------------------------------------------
    common::Result<common::Success, platform::SocketError>
    register_socket(platform::NativeSocket socket) override;

    common::Result<common::Success, platform::SocketError>
    async_receive(IoContext& ctx) override;

    common::Result<common::Success, platform::SocketError>
    async_send(IoContext& ctx) override;

    std::vector<IoCompletion> poll(
        std::chrono::milliseconds timeout) override;

    void stop() override;
    // -----------------------------------------------------------------------

    /// Process a single completion entry (used by WorkerPool workers).
    /// Thread-safe — may be called concurrently by multiple workers.
    IoCompletion process_entry(const OVERLAPPED_ENTRY& entry);

    [[nodiscard]] HANDLE iocp_handle() const noexcept { return iocp_handle_; }
    [[nodiscard]] BufferPool& buffer_pool() noexcept { return buffer_pool_; }
    [[nodiscard]] ContextPool& context_pool() noexcept { return context_pool_; }

private:
    IocpService() = default;
    HANDLE      iocp_handle_ = nullptr;
    BufferPool  buffer_pool_{0, 0};
    ContextPool context_pool_{0};

    std::mutex                     outstanding_mutex_;
    std::unordered_set<OverlappedContext*> outstanding_;
};

}  // namespace zephyr::platform::io
