#pragma once

#include "framework/platform/socket/socket_error.h"
#include "common/base/result.h"

namespace zephyr::platform {

class SocketRuntime {
public:
    static common::Result<SocketRuntime, SocketError> create() noexcept;

    ~SocketRuntime();

    // Move-only
    SocketRuntime(SocketRuntime&& other) noexcept;
    SocketRuntime& operator=(SocketRuntime&& other) noexcept;

    // No copy
    SocketRuntime(const SocketRuntime&) = delete;
    SocketRuntime& operator=(const SocketRuntime&) = delete;

private:
    SocketRuntime() = default;

    bool owns_runtime_ = false;
};

}  // namespace zephyr::platform
