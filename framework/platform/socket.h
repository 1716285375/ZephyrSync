#pragma once

namespace zephyr::platform {

class SocketRuntime {
public:
    SocketRuntime() = default;
    ~SocketRuntime() = default;
    SocketRuntime(const SocketRuntime&) = delete;
    SocketRuntime& operator=(const SocketRuntime&) = delete;
    SocketRuntime(SocketRuntime&&) = delete;
    SocketRuntime& operator=(SocketRuntime&&) = delete;
};

}  // namespace zephyr::platform
