#include "framework/platform/socket/socket_runtime.h"

namespace zephyr::platform {

common::Result<SocketRuntime, SocketError> SocketRuntime::create() noexcept {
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
        owns_runtime_ = other.owns_runtime_;
        other.owns_runtime_ = false;
    }
    return *this;
}

SocketRuntime::~SocketRuntime() = default;

}  // namespace zephyr::platform
