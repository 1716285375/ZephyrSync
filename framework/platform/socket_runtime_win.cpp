#include "framework/platform/socket_runtime.h"

#include <WinSock2.h>
#include <WS2tcpip.h>

namespace zephyr::platform {

common::Result<SocketRuntime, SocketError> SocketRuntime::create() noexcept {
    WSADATA wsa_data{};
    int result = ::WSAStartup(MAKEWORD(2, 2), &wsa_data);
    if (result != 0) {
        return SocketError{result, "WSAStartup",
                           "Failed to initialize Winsock 2.2"};
    }
    SocketRuntime rt;
    rt.owns_runtime_ = true;
    return rt;
}

SocketRuntime::SocketRuntime(SocketRuntime&& other) noexcept
    : owns_runtime_(other.owns_runtime_) {
    other.owns_runtime_ = false;
}

SocketRuntime& SocketRuntime::operator=(SocketRuntime&& other) noexcept {
    if (this != &other) {
        if (owns_runtime_) {
            ::WSACleanup();
        }
        owns_runtime_ = other.owns_runtime_;
        other.owns_runtime_ = false;
    }
    return *this;
}

SocketRuntime::~SocketRuntime() {
    if (owns_runtime_) {
        ::WSACleanup();
    }
}

}  // namespace zephyr::platform
