#pragma once

#include <string>

namespace zephyr::platform {

struct SocketError {
    int code = 0;
    std::string operation;
    std::string message;

    /// Wrap ::WSAGetLastError() as a SocketError.
    static SocketError from_last_error(std::string operation);

    /// Wrap an explicit WSA error code (e.g. WSAStartup return value).
    static SocketError from_wsa_code(int code, std::string operation);
};

}  // namespace zephyr::platform
