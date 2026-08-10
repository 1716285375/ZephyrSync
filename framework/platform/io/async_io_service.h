#pragma once

#include "framework/platform/io/io_context.h"
#include "framework/platform/io/io_completion.h"
#include "framework/platform/socket/socket_error.h"
#include "common/base/result.h"

#include <chrono>
#include <vector>

namespace zephyr::platform::io {

/// Abstract contract for asynchronous I/O backends.
///
/// Upper layers (NetworkShard, Session) program against this interface.
/// Concrete implementations: IocpService (Windows), EpollService (Linux).
///
/// Lifecycle:
///   1. create the service
///   2. register_socket() for each UDP socket
///   3. async_receive() / async_send() to submit I/O
///   4. poll() to collect completed I/O
///   5. stop() on shutdown
class AsyncIoService {
public:
    virtual ~AsyncIoService() = default;

    /// Associate a socket with this async I/O system.
    /// Must be called before any async_receive / async_send on the socket.
    virtual common::Result<common::Success, platform::SocketError>
    register_socket(platform::NativeSocket socket) = 0;

    /// Submit an asynchronous receive.
    /// The IoContext::buffer must remain valid until the completion arrives.
    virtual common::Result<common::Success, platform::SocketError>
    async_receive(IoContext& ctx) = 0;

    /// Submit an asynchronous send.
    /// The IoContext::buffer must remain valid until the completion arrives.
    virtual common::Result<common::Success, platform::SocketError>
    async_send(IoContext& ctx) = 0;

    /// Collect completed I/O events, blocking up to `timeout`.
    virtual std::vector<IoCompletion> poll(
        std::chrono::milliseconds timeout) = 0;

    /// Initiate graceful shutdown.
    virtual void stop() = 0;
};

}  // namespace zephyr::platform::io
