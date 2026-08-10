#pragma once

#include "framework/platform/socket/endpoint.h"
#include "framework/platform/socket/native_socket.h"
#include "framework/platform/socket/socket_error.h"
#include "common/base/result.h"

#include <cstddef>
#include <cstdint>
#include <span>

namespace zephyr::net {

constexpr std::size_t kMaxDatagramBytes = 1200;

class UdpSocket {
public:
    UdpSocket() = default;

    UdpSocket(UdpSocket&&) noexcept = default;
    UdpSocket& operator=(UdpSocket&&) noexcept = default;

    /// Create a non-blocking UDP socket.
    common::Result<common::Success, platform::SocketError> create();

    /// Bind to a local address.
    common::Result<common::Success, platform::SocketError> bind(
        const Endpoint& endpoint);

    /// Send a datagram. Returns bytes sent on success.
    common::Result<std::size_t, platform::SocketError> send_to(
        const Endpoint& dest, std::span<const std::byte> data);

    /// Receive a datagram. Returns bytes received on success,
    /// and populates `source` with the sender's address.
    common::Result<std::size_t, platform::SocketError> recv_from(
        std::span<std::byte> buffer, Endpoint& source);

    /// Wait up to `timeout_ms` milliseconds for readability.
    [[nodiscard]] bool poll_read(int timeout_ms) const;

    void close();

    [[nodiscard]] platform::NativeSocket::Handle fd() const noexcept {
        return socket_.get();
    }
    [[nodiscard]] bool is_valid() const noexcept {
        return socket_.is_valid();
    }

private:
    platform::NativeSocket socket_;
};

}  // namespace zephyr::net
