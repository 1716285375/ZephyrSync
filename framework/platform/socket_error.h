#pragma once

#include <string>

namespace zephyr::platform {

struct SocketError {
    int code = 0;
    std::string operation;
    std::string message;
};

}  // namespace zephyr::platform
