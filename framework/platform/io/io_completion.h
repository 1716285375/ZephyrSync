#pragma once

#include "framework/platform/io/io_operation.h"
#include "framework/platform/io/packet_buffer.h"
#include "framework/platform/io/buffer_pool.h"
#include "framework/platform/socket/native_socket.h"
#include "framework/platform/socket/socket_error.h"
#include "framework/net/endpoint.h"

#include <cstdint>

namespace zephyr::platform::io {

/// Result of a completed asynchronous I/O operation.
///
/// This is the unified completion type that upper layers see.
/// Both Windows IOCP and Linux epoll produce IoCompletion events.
///
/// When a BufferPool is in use, `lease` carries the pool-owned buffer.
/// The buffer data is available via `lease->data()` / `lease->span()`.
struct IoCompletion {
    /// What kind of operation completed.
    IoOperation operation = IoOperation::Receive;

    /// The socket this completion belongs to.
    platform::NativeSocket socket = platform::kInvalidSocket;

    /// Number of bytes transferred (received or sent).
    std::uint32_t bytes_transferred = 0;

    /// Outcome.  code == 0 means success.
    platform::SocketError error;

    /// The datagram data (populated from lease or standalone buffer).
    PacketBuffer buffer;

    /// Pool-backed lease — owns the buffer lifecycle.
    /// When this IoCompletion is destroyed, the lease returns to the pool.
    BufferLease lease;

    /// Remote endpoint (sender for recv, destination for send).
    net::Endpoint remote_endpoint;

    /// Opaque user tag carried through from IoContext.
    std::uint64_t user_context = 0;
};

}  // namespace zephyr::platform::io
