#pragma once

#ifdef _WIN32
#include <WinSock2.h>
#else
using SOCKET = int;
constexpr int INVALID_SOCKET = -1;
#endif

namespace zephyr::platform {

/// Platform-native socket handle type.
/// Windows: SOCKET (UINT_PTR), invalid = INVALID_SOCKET.
/// Linux:   int,             invalid = -1.
/// This is a raw handle — use SocketHandle for RAII lifecycle management.
using NativeSocket = SOCKET;

constexpr NativeSocket kInvalidSocket = INVALID_SOCKET;

}  // namespace zephyr::platform
