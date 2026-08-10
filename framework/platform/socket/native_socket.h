#pragma once

#include <WinSock2.h>

namespace zephyr::platform {

/// Platform-native socket handle type.
/// Windows: SOCKET (UINT_PTR), invalid = INVALID_SOCKET.
/// This is a raw handle — use SocketHandle for RAII lifecycle management.
using NativeSocket = SOCKET;

constexpr NativeSocket kInvalidSocket = INVALID_SOCKET;

}  // namespace zephyr::platform
