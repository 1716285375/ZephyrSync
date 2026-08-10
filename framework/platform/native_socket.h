#pragma once

#include <WinSock2.h>

namespace zephyr::platform {

class NativeSocket {
public:
    using Handle = SOCKET;
    static constexpr Handle kInvalid = INVALID_SOCKET;

    NativeSocket() noexcept : handle_(kInvalid) {}
    explicit NativeSocket(Handle h) noexcept : handle_(h) {}

    ~NativeSocket() { close(); }

    // Move-only
    NativeSocket(NativeSocket&& other) noexcept
        : handle_(other.handle_) {
        other.handle_ = kInvalid;
    }

    NativeSocket& operator=(NativeSocket&& other) noexcept {
        if (this != &other) {
            close();
            handle_ = other.handle_;
            other.handle_ = kInvalid;
        }
        return *this;
    }

    // No copy
    NativeSocket(const NativeSocket&) = delete;
    NativeSocket& operator=(const NativeSocket&) = delete;

    [[nodiscard]] Handle get() const noexcept { return handle_; }
    [[nodiscard]] bool is_valid() const noexcept { return handle_ != kInvalid; }

    /// Release ownership — caller is responsible for closesocket().
    Handle release() noexcept {
        Handle h = handle_;
        handle_ = kInvalid;
        return h;
    }

    void close() {
        if (handle_ != kInvalid) {
            ::closesocket(handle_);
            handle_ = kInvalid;
        }
    }

private:
    Handle handle_ = kInvalid;
};

}  // namespace zephyr::platform
