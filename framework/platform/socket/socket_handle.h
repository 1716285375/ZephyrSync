#pragma once

#include "framework/platform/socket/native_socket.h"

#ifndef _WIN32
#include <unistd.h>  // close()
#endif

namespace zephyr::platform {

/// RAII owner of a NativeSocket.
///
/// Wraps a raw NativeSocket and closes it on destruction.
/// Move-only — copy is deleted to prevent double-close.
///
/// Windows → closesocket()
/// Linux   → close()
class SocketHandle {
public:
    SocketHandle() noexcept : handle_(kInvalidSocket) {}
    explicit SocketHandle(NativeSocket s) noexcept : handle_(s) {}

    ~SocketHandle() { close(); }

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

    SocketHandle(const SocketHandle&)            = delete;
    SocketHandle& operator=(const SocketHandle&) = delete;

    [[nodiscard]] NativeSocket get() const noexcept { return handle_; }
    [[nodiscard]] bool is_valid() const noexcept {
        return handle_ != kInvalidSocket;
    }

    /// Release ownership — caller is responsible for closing.
    NativeSocket release() noexcept {
        NativeSocket h = handle_;
        handle_ = kInvalidSocket;
        return h;
    }

    void close() {
        if (handle_ != kInvalidSocket) {
#ifdef _WIN32
            ::closesocket(handle_);
#else
            ::close(handle_);
#endif
            handle_ = kInvalidSocket;
        }
    }

private:
    NativeSocket handle_ = kInvalidSocket;
};

}  // namespace zephyr::platform
