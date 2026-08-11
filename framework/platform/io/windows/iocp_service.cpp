#include "framework/platform/io/windows/iocp_service.h"

#include <WinSock2.h>
#include <WS2tcpip.h>

namespace zephyr::platform::io {

// ============================================================
// Factory
// ============================================================
common::Result<std::unique_ptr<IocpService>, platform::SocketError>
IocpService::create(const Config& cfg) {
    HANDLE h = ::CreateIoCompletionPort(INVALID_HANDLE_VALUE, nullptr, 0, 0);
    if (h == nullptr) {
        return platform::SocketError::from_last_error(
            "CreateIoCompletionPort");
    }
    auto svc = std::unique_ptr<IocpService>(
        new IocpService());  // private ctor — need friend or raw new
    svc->iocp_handle_  = h;
    svc->buffer_pool_  = BufferPool(cfg.buffer_count, cfg.buffer_size);
    svc->context_pool_ = ContextPool(cfg.context_count);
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
    // Acquire a context from the pool
    auto ctx_result = context_pool_.acquire();
    if (ctx_result.is_err()) {
        return ctx_result.error();
    }
    auto* ov = ctx_result.value();

    // Acquire a buffer from the pool
    auto buf_result = buffer_pool_.acquire();
    if (buf_result.is_err()) {
        context_pool_.release(ov);
        return buf_result.error();
    }
    ov->lease = std::move(buf_result.value());

    ov->io = ctx;
    ov->io.operation = IoOperation::Receive;
    ov->io.buffer = ov->lease.get();  // point to pool buffer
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
        outstanding_.insert(ov);
        return common::Success{};
    }

    int err = ::WSAGetLastError();
    if (err == WSA_IO_PENDING) {
        outstanding_.insert(ov);
        return common::Success{};
    }

    // Hard failure — return resources to pools
    ov->lease = BufferLease{};  // return buffer
    context_pool_.release(ov);
    return platform::SocketError::from_wsa_code(err, "WSARecvFrom");
}

// ============================================================
// async_send
// ============================================================
common::Result<common::Success, platform::SocketError>
IocpService::async_send(IoContext& ctx) {
    auto ctx_result = context_pool_.acquire();
    if (ctx_result.is_err()) {
        return ctx_result.error();
    }
    auto* ov = ctx_result.value();

    ov->io = ctx;
    ov->io.operation = IoOperation::Send;

    // For send, use caller-provided buffer directly
    ov->bind_send_buffer();

    // Convert remote Endpoint → sockaddr_storage
    auto addr = ctx.remote.to_sockaddr_in();
    std::memcpy(&ov->addr, &addr, sizeof(addr));
    ov->addr_len = sizeof(addr);

    DWORD bytes = 0;
    int rc = ::WSASendTo(
        ov->io.socket,
        &ov->wsa_buf, 1,
        &bytes,
        0,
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

    context_pool_.release(ov);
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
        return results;
    }

    for (ULONG i = 0; i < count; ++i) {
        auto* ov = OverlappedContext::from_overlapped(
            entries[i].lpOverlapped);

        DWORD flags = 0;
        DWORD bytes = 0;
        BOOL result_ok = ::WSAGetOverlappedResult(
            ov->io.socket,
            &ov->overlapped,
            &bytes,
            FALSE,
            &flags);

        IoCompletion comp;
        comp.operation    = ov->io.operation;
        comp.socket       = ov->io.socket;
        comp.user_context = ov->io.user_context;

        if (result_ok && bytes > 0) {
            comp.bytes_transferred = bytes;
            if (ov->lease.is_valid()) {
                // Pool-backed: set size on the lease's buffer
                ov->lease->set_size(bytes);
                // Also populate buffer view for convenience
                comp.buffer.copy_from(
                    std::span<const std::byte>(
                        ov->lease->data(), bytes));
                // Transfer lease ownership to completion
                comp.lease = std::move(ov->lease);
            } else if (ov->io.buffer) {
                comp.buffer.copy_from(
                    std::span<const std::byte>(
                        ov->io.buffer->data(), bytes));
            }
        } else if (!result_ok) {
            comp.error = platform::SocketError::from_wsa_code(
                static_cast<int>(::WSAGetLastError()),
                ov->io.operation == IoOperation::Receive
                    ? "WSARecvFrom complete"
                    : "WSASendTo complete");
        }

        if (ov->addr_len > 0) {
            auto* addr_in = reinterpret_cast<sockaddr_in*>(&ov->addr);
            if (addr_in->sin_family == AF_INET) {
                comp.remote_endpoint = net::Endpoint(*addr_in);
            }
        }

        outstanding_.erase(ov);

        // BufferLease destructor returns buffer, then context back to pool
        ov->lease = BufferLease{};
        context_pool_.release(ov);

        results.push_back(std::move(comp));
    }

    return results;
}

// ============================================================
// stop
// ============================================================
void IocpService::stop() {
    for (auto* ov : outstanding_) {
        ::CancelIoEx(
            reinterpret_cast<HANDLE>(ov->io.socket),
            &ov->overlapped);
    }
}

}  // namespace zephyr::platform::io
