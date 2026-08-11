#pragma once

#include "framework/platform/io/async_io_service.h"
#include "framework/platform/io/buffer_pool.h"
#include "framework/platform/io/windows/context_pool.h"
#include "framework/platform/io/windows/overlapped_context.h"
#include "common/base/result.h"

#include <WinSock2.h>
#include <memory>
#include <unordered_set>

namespace zephyr::platform::io {

/// Windows IOCP-backed implementation of AsyncIoService.
///
/// Owns an I/O completion port handle, BufferPool, and ContextPool.
/// I/O workers call poll() to dequeue completions.
class IocpService : public AsyncIoService {
public:
    /// Configuration for the internal pools.
    struct Config {
        std::size_t buffer_count  = 64;
        std::size_t buffer_size   = 1200;
        std::size_t context_count = 64;
    };

    /// Create an IOCP handle with internal pools.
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

    [[nodiscard]] BufferPool& buffer_pool() noexcept { return buffer_pool_; }
    [[nodiscard]] ContextPool& context_pool() noexcept { return context_pool_; }

private:
    IocpService() = default;
    HANDLE      iocp_handle_ = nullptr;
    BufferPool  buffer_pool_{0, 0};
    ContextPool context_pool_{0};

    /// Track outstanding OverlappedContexts for cleanup on stop().
    std::unordered_set<OverlappedContext*> outstanding_;
};

}  // namespace zephyr::platform::io
