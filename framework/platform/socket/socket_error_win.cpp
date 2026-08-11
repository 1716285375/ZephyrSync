#include "framework/platform/socket/socket_error.h"

#ifdef _WIN32

#include <WinSock2.h>
#include <Windows.h>

namespace zephyr::platform {
namespace {

std::string format_system_message(int code) {
    char* buf = nullptr;
    DWORD flags = FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM |
                  FORMAT_MESSAGE_IGNORE_INSERTS;
    DWORD len = ::FormatMessageA(flags, nullptr, static_cast<DWORD>(code), 0,
                                 reinterpret_cast<char*>(&buf), 0, nullptr);
    std::string msg;
    if (buf && len > 0) {
        // FormatMessageA typically appends \r\n, trim it
        msg.assign(buf, len);
        while (!msg.empty() && (msg.back() == '\r' || msg.back() == '\n')) {
            msg.pop_back();
        }
        ::LocalFree(buf);
    }
    return msg;
}

}  // namespace

SocketError SocketError::from_last_error(std::string operation) {
    int code = ::WSAGetLastError();
    return SocketError{code, std::move(operation), format_system_message(code)};
}

SocketError SocketError::from_wsa_code(int code, std::string operation) {
    return SocketError{code, std::move(operation), format_system_message(code)};
}

}  // namespace zephyr::platform

#endif  // _WIN32
