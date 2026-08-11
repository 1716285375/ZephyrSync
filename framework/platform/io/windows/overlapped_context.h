#pragma once

#include "framework/platform/io/io_context.h"
#include "framework/platform/io/buffer_pool.h"

#include <WinSock2.h>
#include <WS2tcpip.h>

namespace zephyr::platform::io {

/// Windows-specific extension of IoContext for overlapped I/O.
///
/// Owns everything needed for one WSARecvFrom / WSASendTo operation:
///   - OVERLAPPED (must be the first member — CONTAINING_RECORD)
///   - IoContext (platform-agnostic payload)
///   - BufferLease (pool-backed buffer, if using a pool)
///   - WSABUF pointing into the buffer
///   - sockaddr_storage for remote address
///
/// Allocated from ContextPool or the heap.  Must survive until
/// IOCP returns the completion via GetQueuedCompletionStatusEx.
struct OverlappedContext {
    /// MUST be first — used with CONTAINING_RECORD to recover `this`
    /// from the lpOverlapped pointer in completion events.
    OVERLAPPED overlapped;

    /// Platform-agnostic operation description.
    IoContext io;

    /// Pool-backed buffer lease (may be empty).
    BufferLease lease;

    /// Winsock buffer descriptor pointing into the lease's buffer.
    WSABUF wsa_buf;

    /// Remote address storage for recvfrom / sendto.
    sockaddr_storage addr;

    /// sizeof(sockaddr_storage).
    int addr_len = sizeof(sockaddr_storage);

    /// Flags for WSARecvFrom.
    DWORD flags = 0;

    OverlappedContext() {
        std::memset(&overlapped, 0, sizeof(overlapped));
        std::memset(&addr, 0, sizeof(addr));
        wsa_buf.buf = nullptr;
        wsa_buf.len = 0;
    }

    /// Populate WSABUF from the lease's buffer.
    void bind_buffer() {
        if (lease.is_valid()) {
            wsa_buf.buf = reinterpret_cast<char*>(lease->data());
            wsa_buf.len = static_cast<ULONG>(lease->capacity());
        } else if (io.buffer) {
            wsa_buf.buf = reinterpret_cast<char*>(io.buffer->data());
            wsa_buf.len = static_cast<ULONG>(io.buffer->capacity());
        }
    }

    /// Bind WSABUF for send (uses size, not capacity).
    void bind_send_buffer() {
        if (lease.is_valid()) {
            wsa_buf.buf = reinterpret_cast<char*>(lease->data());
            wsa_buf.len = static_cast<ULONG>(lease->size());
        } else if (io.buffer) {
            wsa_buf.buf = reinterpret_cast<char*>(io.buffer->data());
            wsa_buf.len = static_cast<ULONG>(io.buffer->size());
        }
    }

    /// Reset all fields for reuse (called by ContextPool on release).
    void reset() {
        lease = BufferLease{};
        io = IoContext{};
        std::memset(&overlapped, 0, sizeof(overlapped));
        std::memset(&addr, 0, sizeof(addr));
        wsa_buf.buf = nullptr;
        wsa_buf.len = 0;
        flags = 0;
    }

    /// Recover OverlappedContext* from the lpOverlapped field
    /// in an OVERLAPPED_ENTRY.
    static OverlappedContext* from_overlapped(OVERLAPPED* ov) {
        return reinterpret_cast<OverlappedContext*>(
            reinterpret_cast<std::byte*>(ov) -
            offsetof(OverlappedContext, overlapped));
    }
};

}  // namespace zephyr::platform::io
