#pragma once

#include "framework/net/endpoint.h"
#include "framework/platform/native_socket.h"
#include "framework/platform/socket_error.h"

#include <WinSock2.h>
#include <WS2tcpip.h>
#include <cstddef>
#include <cstdint>
#include <span>

namespace zephyr::net {

constexpr std::size_t kMaxDatagramBytes = 1200;

class UdpSocket {
public:
    UdpSocket() = default;

    // Move-only (NativeSocket is move-only, so default-move works)
    UdpSocket(UdpSocket&&) noexcept = default;
    UdpSocket& operator=(UdpSocket&&) noexcept = default;

    platform::SocketError create() {
        SOCKET s = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        if (s == INVALID_SOCKET) {
            return platform::SocketError::from_last_error("socket");
        }

        u_long mode = 1;
        if (::ioctlsocket(s, FIONBIO, &mode) != 0) {
            auto err = platform::SocketError::from_last_error("ioctlsocket");
            ::closesocket(s);
            return err;
        }

        socket_ = platform::NativeSocket(s);
        return {};
    }

    platform::SocketError bind(const Endpoint& endpoint) {
        auto addr = endpoint.to_sockaddr_in();
        if (::bind(socket_.get(), reinterpret_cast<const sockaddr*>(&addr),
                   sizeof(addr)) == SOCKET_ERROR) {
            return platform::SocketError::from_last_error("bind");
        }
        return {};
    }

    platform::SocketError send_to(const Endpoint& dest,
                                  std::span<const std::byte> data,
                                  std::size_t& bytes_sent) {
        bytes_sent = 0;
        auto addr = dest.to_sockaddr_in();
        int n = ::sendto(socket_.get(),
                         reinterpret_cast<const char*>(data.data()),
                         static_cast<int>(data.size()), 0,
                         reinterpret_cast<const sockaddr*>(&addr),
                         sizeof(addr));
        if (n == SOCKET_ERROR) {
            int err_code = ::WSAGetLastError();
            if (err_code == WSAEWOULDBLOCK) {
                return platform::SocketError::from_wsa_code(err_code, "sendto");
            }
            return platform::SocketError::from_wsa_code(err_code, "sendto");
        }
        bytes_sent = static_cast<std::size_t>(n);
        return {};
    }

    platform::SocketError recv_from(std::span<std::byte> buffer,
                                    Endpoint& source,
                                    std::size_t& bytes_received) {
        bytes_received = 0;
        sockaddr_in addr{};
        int addr_len = sizeof(addr);
        int n = ::recvfrom(socket_.get(),
                           reinterpret_cast<char*>(buffer.data()),
                           static_cast<int>(buffer.size()), 0,
                           reinterpret_cast<sockaddr*>(&addr), &addr_len);
        if (n == SOCKET_ERROR) {
            int err_code = ::WSAGetLastError();
            if (err_code == WSAEWOULDBLOCK) {
                return platform::SocketError::from_wsa_code(err_code, "recvfrom");
            }
            return platform::SocketError::from_wsa_code(err_code, "recvfrom");
        }
        source = Endpoint(addr);
        bytes_received = static_cast<std::size_t>(n);
        return {};
    }

    [[nodiscard]] bool poll_read(int timeout_ms) const {
        WSAPOLLFD pfd{};
        pfd.fd = socket_.get();
        pfd.events = POLLIN;
        return ::WSAPoll(&pfd, 1, timeout_ms) > 0;
    }

    void close() { socket_.close(); }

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
