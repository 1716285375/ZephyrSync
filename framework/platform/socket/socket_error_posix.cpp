#include "framework/platform/socket/socket_error.h"

#include <cerrno>
#include <cstring>

namespace zephyr::platform {

SocketError SocketError::from_last_error(std::string operation) {
    int code = errno;
    return SocketError{code, std::move(operation), std::strerror(code)};
}

SocketError SocketError::from_wsa_code(int code, std::string operation) {
    return SocketError{code, std::move(operation), std::strerror(code)};
}

}  // namespace zephyr::platform
