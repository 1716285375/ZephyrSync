#pragma once

#include "framework/platform/io/io_operation.h"
#include "framework/platform/io/packet_buffer.h"
#include "framework/platform/socket/native_socket.h"
#include "framework/net/endpoint.h"

#include <cstdint>

namespace zephyr::platform::io {

/// Describes one in-flight asynchronous I/O operation.
///
/// Platform-agnostic — does NOT contain OVERLAPPED or any other
/// OS-specific completion structure.  The Windows backend wraps
/// this in an OverlappedContext that adds WSABUF / sockaddr_storage /
/// OVERLAPPED.
///
/// The buffer pointer is non-owning.  The actual buffer is owned by
/// the OverlappedContext (or later by a BufferPool lease) and must
/// outlive the I/O operation.
struct IoContext {
    IoOperation operation = IoOperation::Receive;
    platform::NativeSocket socket = platform::kInvalidSocket;
    PacketBuffer* buffer = nullptr;
    net::Endpoint remote;
    std::uint64_t user_context = 0;
};

}  // namespace zephyr::platform::io
