#pragma once

namespace zephyr::net {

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

}  // namespace zephyr::net
