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
    auto svc = std::unique_ptr<IocpService>(new IocpService());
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
    auto ctx_result = context_pool_.acquire();
    if (ctx_result.is_err()) return ctx_result.error();
    auto* ov = ctx_result.value();

    auto buf_result = buffer_pool_.acquire();
    if (buf_result.is_err()) {
        context_pool_.release(ov);
        return buf_result.error();
    }
    ov->lease = std::move(buf_result.value());
    ov->io = ctx;
    ov->io.operation = IoOperation::Receive;
    ov->io.buffer = ov->lease.get();
    ov->bind_buffer();
    ov->addr_len = sizeof(ov->addr);
    ov->flags = 0;

    DWORD bytes = 0;
    DWORD flags = 0;
    int rc = ::WSARecvFrom(
        ov->io.socket, &ov->wsa_buf, 1, &bytes, &flags,
        reinterpret_cast<sockaddr*>(&ov->addr), &ov->addr_len,
        &ov->overlapped, nullptr);

    if (rc == 0 || ::WSAGetLastError() == WSA_IO_PENDING) {
        std::lock_guard lock(outstanding_mutex_);
        outstanding_.insert(ov);
        return common::Success{};
    }

    int err = ::WSAGetLastError();
    ov->lease = BufferLease{};
    context_pool_.release(ov);
    return platform::SocketError::from_wsa_code(err, "WSARecvFrom");
}

// ============================================================
// async_send
// ============================================================
common::Result<common::Success, platform::SocketError>
IocpService::async_send(IoContext& ctx) {
    auto ctx_result = context_pool_.acquire();
    if (ctx_result.is_err()) return ctx_result.error();
    auto* ov = ctx_result.value();

    ov->io = ctx;
    ov->io.operation = IoOperation::Send;
    ov->bind_send_buffer();

    auto addr = ctx.remote.to_sockaddr_in();
    std::memcpy(&ov->addr, &addr, sizeof(addr));
    ov->addr_len = sizeof(addr);

    DWORD bytes = 0;
    int rc = ::WSASendTo(
        ov->io.socket, &ov->wsa_buf, 1, &bytes, 0,
        reinterpret_cast<const sockaddr*>(&ov->addr), ov->addr_len,
        &ov->overlapped, nullptr);

    if (rc == 0 || ::WSAGetLastError() == WSA_IO_PENDING) {
        std::lock_guard lock(outstanding_mutex_);
        outstanding_.insert(ov);
        return common::Success{};
    }

    int err = ::WSAGetLastError();
    context_pool_.release(ov);
    return platform::SocketError::from_wsa_code(err, "WSASendTo");
}

// ============================================================
// process_entry  (thread-safe — called by workers)
// ============================================================
IoCompletion IocpService::process_entry(const OVERLAPPED_ENTRY& entry) {
    auto* ov = OverlappedContext::from_overlapped(entry.lpOverlapped);

    DWORD flags = 0;
    DWORD bytes = 0;
    BOOL result_ok = ::WSAGetOverlappedResult(
        ov->io.socket, &ov->overlapped, &bytes, FALSE, &flags);

    IoCompletion comp;
    comp.operation    = ov->io.operation;
    comp.socket       = ov->io.socket;
    comp.user_context = ov->io.user_context;

    if (result_ok && bytes > 0) {
        comp.bytes_transferred = bytes;
        if (ov->lease.is_valid()) {
            ov->lease->set_size(bytes);
            comp.buffer.copy_from(
                std::span<const std::byte>(ov->lease->data(), bytes));
            comp.lease = std::move(ov->lease);
        } else if (ov->io.buffer) {
            comp.buffer.copy_from(
                std::span<const std::byte>(ov->io.buffer->data(), bytes));
        }
    } else if (!result_ok) {
        comp.error = platform::SocketError::from_wsa_code(
            static_cast<int>(::WSAGetLastError()),
            ov->io.operation == IoOperation::Receive
                ? "WSARecvFrom complete" : "WSASendTo complete");
    }

    if (ov->addr_len > 0) {
        auto* addr_in = reinterpret_cast<sockaddr_in*>(&ov->addr);
        if (addr_in->sin_family == AF_INET) {
            comp.remote_endpoint = net::Endpoint(*addr_in);
        }
    }

    {
        std::lock_guard lock(outstanding_mutex_);
        outstanding_.erase(ov);
    }
    ov->lease = BufferLease{};
    context_pool_.release(ov);

    return comp;
}

// ============================================================
// poll  (single-threaded path)
// ============================================================
std::vector<IoCompletion> IocpService::poll(
    std::chrono::milliseconds timeout) {
    std::vector<IoCompletion> results;

    constexpr ULONG kMaxEntries = 64;
    OVERLAPPED_ENTRY entries[kMaxEntries];
    ULONG count = 0;
    DWORD ms = static_cast<DWORD>(timeout.count());

    ::GetQueuedCompletionStatusEx(
        iocp_handle_, entries, kMaxEntries, &count, ms, FALSE);

    for (ULONG i = 0; i < count; ++i) {
        results.push_back(process_entry(entries[i]));
    }
    return results;
}

// ============================================================
// stop
// ============================================================
void IocpService::stop() {
    std::lock_guard lock(outstanding_mutex_);
    for (auto* ov : outstanding_) {
        ::CancelIoEx(
            reinterpret_cast<HANDLE>(ov->io.socket), &ov->overlapped);
    }
}

}  // namespace zephyr::platform::io
