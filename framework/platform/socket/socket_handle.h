#pragma once

#include "framework/platform/socket/native_socket.h"

namespace zephyr::platform {

/// RAII owner of a NativeSocket.
///
/// Wraps a raw NativeSocket and calls closesocket() on destruction.
/// Move-only — copy is deleted to prevent double-close.
///
/// Usage:
///   SocketHandle handle(::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP));
///   ::bind(handle.get(), ...);
///   // closesocket() called automatically on scope exit
class SocketHandle {
public:
    SocketHandle() noexcept : handle_(kInvalidSocket) {}
    explicit SocketHandle(NativeSocket s) noexcept : handle_(s) {}

    ~SocketHandle() { close(); }

    // Move-only
    SocketHandle(SocketHandle&& other) noexcept
        : handle_(other.handle_) {
        other.handle_ = kInvalidSocket;
    }

    SocketHandle& operator=(SocketHandle&& other) noexcept {
        if (this != &other) {
            close();
            handle_ = other.handle_;
            other.handle_ = kInvalidSocket;
        }
        return *this;
    }

    // No copy
    SocketHandle(const SocketHandle&) = delete;
    SocketHandle& operator=(const SocketHandle&) = delete;

    [[nodiscard]] NativeSocket get() const noexcept { return handle_; }
    [[nodiscard]] bool is_valid() const noexcept {
        return handle_ != kInvalidSocket;
    }

    /// Release ownership — caller is responsible for closesocket().
    NativeSocket release() noexcept {
        NativeSocket h = handle_;
        handle_ = kInvalidSocket;
        return h;
    }

    void close() {
        if (handle_ != kInvalidSocket) {
            ::closesocket(handle_);
            handle_ = kInvalidSocket;
        }
    }

private:
    NativeSocket handle_ = kInvalidSocket;
};

}  // namespace zephyr::platform
