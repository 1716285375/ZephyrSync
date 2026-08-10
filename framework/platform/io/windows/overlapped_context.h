#pragma once

#include "framework/platform/io/io_context.h"

#include <WinSock2.h>
#include <WS2tcpip.h>

namespace zephyr::platform::io {

/// Windows-specific extension of IoContext for overlapped I/O.
///
/// Owns everything needed for one WSARecvFrom / WSASendTo operation:
///   - OVERLAPPED (must be the first member — CONTAINING_RECORD)
///   - IoContext (platform-agnostic payload)
///   - WSABUF pointing into the buffer
///   - sockaddr_storage for remote address
///
/// Allocated on the heap when I/O is submitted.  Must survive until
/// IOCP returns the completion via GetQueuedCompletionStatusEx.
/// Freed after the completion is processed.
struct OverlappedContext {
    /// MUST be first — used with CONTAINING_RECORD to recover `this`
    /// from the lpOverlapped pointer in completion events.
    OVERLAPPED overlapped;

    /// Platform-agnostic operation description.
    IoContext io;

    /// Winsock buffer descriptor pointing into io.buffer.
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

    /// Populate WSABUF from the IoContext buffer pointer.
    void bind_buffer() {
        if (io.buffer) {
            wsa_buf.buf = reinterpret_cast<char*>(io.buffer->data());
            wsa_buf.len = static_cast<ULONG>(io.buffer->capacity());
        }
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
