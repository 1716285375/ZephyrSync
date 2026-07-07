#pragma once

namespace zephyr::transport {

enum class SocketError {
    None,
    WouldBlock,
    Interrupted,
    InvalidAddress,
    BindFailed,
    SendFailed,
    ReceiveFailed,
    Closed,
};

}  // namespace zephyr::transport
