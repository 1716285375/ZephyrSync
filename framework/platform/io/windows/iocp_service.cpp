#include "framework/platform/io/windows/iocp_service.h"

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
// Stubs — implemented in Batch 3 and 4
// ============================================================
common::Result<common::Success, platform::SocketError>
IocpService::async_receive(IoContext& /*ctx*/) {
    return platform::SocketError{};
}

common::Result<common::Success, platform::SocketError>
IocpService::async_send(IoContext& /*ctx*/) {
    return platform::SocketError{};
}

std::vector<IoCompletion> IocpService::poll(
    std::chrono::milliseconds /*timeout*/) {
    return {};
}

void IocpService::stop() {}

}  // namespace zephyr::platform::io
