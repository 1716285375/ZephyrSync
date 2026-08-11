#include "framework/platform/io/windows/iocp_service.h"

#include <WinSock2.h>
#include <WS2tcpip.h>

namespace zephyr::platform::io {

// ============================================================
// Factory
// ============================================================
common::Result<std::unique_ptr<IocpService>, platform::SocketError>
IocpService::create() {
    HANDLE h = ::CreateIoCompletionPort(INVALID_HANDLE_VALUE, nullptr, 0, 0);
    if (h == nullptr) {
        return platform::SocketError::from_last_error(
            "CreateIoCompletionPort");
    }
    auto svc = std::unique_ptr<IocpService>(new IocpService());
    svc->iocp_handle_ = h;
    return svc;
}

IocpService::~IocpService() {
    stop();
    if (iocp_handle_ != nullptr) {
        ::CloseHandle(iocp_handle_);
    }
}

// ============================================================
// register_socket
// ============================================================
common::Result<common::Success, platform::SocketError>
IocpService::register_socket(platform::NativeSocket socket) {
    HANDLE existing = ::CreateIoCompletionPort(
        reinterpret_cast<HANDLE>(socket), iocp_handle_, 0, 0);
    if (existing == nullptr) {
        return platform::SocketError::from_last_error(
            "CreateIoCompletionPort (register)");
    }
    return common::Success{};
}

// ============================================================
// async_receive
// ============================================================
common::Result<common::Success, platform::SocketError>
IocpService::async_receive(IoContext& ctx) {
    auto* ov = new OverlappedContext();
    ov->io = ctx;
    ov->io.operation = IoOperation::Receive;
    ov->bind_buffer();
    ov->addr_len = sizeof(ov->addr);
    ov->flags = 0;

    DWORD bytes = 0;
    DWORD flags = 0;
    int rc = ::WSARecvFrom(
        ov->io.socket,
        &ov->wsa_buf, 1,
        &bytes,
        &flags,
        reinterpret_cast<sockaddr*>(&ov->addr),
        &ov->addr_len,
        &ov->overlapped,
        nullptr);

    if (rc == 0) {
        // Completed immediately (uncommon for UDP recv, but valid)
        outstanding_.insert(ov);
        return common::Success{};
    }

    int err = ::WSAGetLastError();
    if (err == WSA_IO_PENDING) {
        // Normal async path — completion will arrive via GQCSEx
        outstanding_.insert(ov);
        return common::Success{};
    }

    // Hard failure — buffer / socket problem
    delete ov;
    return platform::SocketError::from_wsa_code(err, "WSARecvFrom");
}

// ============================================================
// async_send
// ============================================================
common::Result<common::Success, platform::SocketError>
IocpService::async_send(IoContext& ctx) {
    auto* ov = new OverlappedContext();
    ov->io = ctx;
    ov->io.operation = IoOperation::Send;

    // WSABUF: use the buffer's current size (data to send), not capacity
    if (ctx.buffer) {
        ov->wsa_buf.buf = reinterpret_cast<char*>(ctx.buffer->data());
        ov->wsa_buf.len = static_cast<ULONG>(ctx.buffer->size());
    }

    // Convert remote Endpoint → sockaddr_storage
    auto addr = ctx.remote.to_sockaddr_in();
    std::memcpy(&ov->addr, &addr, sizeof(addr));
    ov->addr_len = sizeof(addr);

    DWORD bytes = 0;
    int rc = ::WSASendTo(
        ov->io.socket,
        &ov->wsa_buf, 1,
        &bytes,
        0,  // flags
        reinterpret_cast<const sockaddr*>(&ov->addr),
        ov->addr_len,
        &ov->overlapped,
        nullptr);

    if (rc == 0) {
        outstanding_.insert(ov);
        return common::Success{};
    }

    int err = ::WSAGetLastError();
    if (err == WSA_IO_PENDING) {
        outstanding_.insert(ov);
        return common::Success{};
    }

    delete ov;
    return platform::SocketError::from_wsa_code(err, "WSASendTo");
}

// ============================================================
// poll
// ============================================================
std::vector<IoCompletion> IocpService::poll(
    std::chrono::milliseconds timeout) {
    std::vector<IoCompletion> results;

    constexpr ULONG kMaxEntries = 64;
    OVERLAPPED_ENTRY entries[kMaxEntries];
    ULONG count = 0;
    DWORD ms = static_cast<DWORD>(timeout.count());

    BOOL ok = ::GetQueuedCompletionStatusEx(
        iocp_handle_, entries, kMaxEntries, &count, ms, FALSE);

    if (!ok && count == 0) {
        return results;  // timeout or error, no completions
    }

    for (ULONG i = 0; i < count; ++i) {
        auto* ov = OverlappedContext::from_overlapped(
            entries[i].lpOverlapped);

        // Query final result
        DWORD flags = 0;
        DWORD bytes = 0;
        BOOL result_ok = ::WSAGetOverlappedResult(
            ov->io.socket,
            &ov->overlapped,
            &bytes,
            FALSE,   // don't wait — completion is already dequeued
            &flags);

        IoCompletion comp;
        comp.operation    = ov->io.operation;
        comp.socket       = ov->io.socket;
        comp.user_context = ov->io.user_context;

        if (result_ok && bytes > 0) {
            comp.bytes_transferred = bytes;
            comp.buffer = PacketBuffer(ov->io.buffer->capacity());
            comp.buffer.copy_from(
                std::span<const std::byte>(ov->io.buffer->data(), bytes));
        } else if (!result_ok) {
            comp.error = platform::SocketError::from_wsa_code(
                static_cast<int>(::WSAGetLastError()),
                ov->io.operation == IoOperation::Receive
                    ? "WSARecvFrom complete"
                    : "WSASendTo complete");
        }

        // Build remote endpoint from the received address
        if (ov->addr_len > 0) {
            auto* addr_in = reinterpret_cast<sockaddr_in*>(&ov->addr);
            if (addr_in->sin_family == AF_INET) {
                comp.remote_endpoint = net::Endpoint(*addr_in);
            }
        }

        outstanding_.erase(ov);
        delete ov;
        results.push_back(std::move(comp));
    }

    return results;
}

// ============================================================
// stop
// ============================================================
void IocpService::stop() {
    // Cancel all outstanding I/O and clean up
    for (auto* ov : outstanding_) {
        ::CancelIoEx(
            reinterpret_cast<HANDLE>(ov->io.socket),
            &ov->overlapped);
        // Do NOT delete here — the cancellation itself may produce
        // a completion that needs to be drained first.
    }
    // After canceling, drain remaining completions in a tight loop.
    // For now (single-threaded), the caller is responsible for
    // calling poll() until no more completions arrive.
}

}  // namespace zephyr::platform::io
