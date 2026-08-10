#pragma once

#include "framework/platform/io/async_io_service.h"
#include "common/base/result.h"

#include <WinSock2.h>
#include <memory>

namespace zephyr::platform::io {

/// Windows IOCP-backed implementation of AsyncIoService.
///
/// Owns an I/O completion port handle.  I/O workers call poll() to
/// dequeue completions.  Created via the static factory create().
class IocpService : public AsyncIoService {
public:
    /// Create an IOCP handle and return a ready-to-use service.
    static common::Result<std::unique_ptr<IocpService>,
                          platform::SocketError>
    create();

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

private:
    IocpService() = default;
    HANDLE iocp_handle_ = nullptr;
};

}  // namespace zephyr::platform::io
