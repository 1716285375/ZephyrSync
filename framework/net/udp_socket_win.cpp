#include "framework/net/udp_socket.h"

#include <WinSock2.h>
#include <WS2tcpip.h>

namespace zephyr::net {

common::Result<common::Success, platform::SocketError>
UdpSocket::create() {
    platform::NativeSocket s = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == platform::kInvalidSocket) {
        return platform::SocketError::from_last_error("socket");
    }

    u_long mode = 1;
    if (::ioctlsocket(s, FIONBIO, &mode) != 0) {
        auto err = platform::SocketError::from_last_error("ioctlsocket");
        ::closesocket(s);
        return err;
    }

    handle_ = platform::SocketHandle(s);
    return common::Success{};
}

common::Result<common::Success, platform::SocketError>
UdpSocket::bind(const Endpoint& endpoint) {
    auto addr = endpoint.to_sockaddr_in();
    if (::bind(handle_.get(), reinterpret_cast<const sockaddr*>(&addr),
               sizeof(addr)) == SOCKET_ERROR) {
        return platform::SocketError::from_last_error("bind");
    }
    return common::Success{};
}

common::Result<std::size_t, platform::SocketError>
UdpSocket::send_to(const Endpoint& dest, std::span<const std::byte> data) {
    auto addr = dest.to_sockaddr_in();
    int n = ::sendto(handle_.get(),
                     reinterpret_cast<const char*>(data.data()),
                     static_cast<int>(data.size()), 0,
                     reinterpret_cast<const sockaddr*>(&addr),
                     sizeof(addr));
    if (n == SOCKET_ERROR) {
        int err_code = ::WSAGetLastError();
        return platform::SocketError::from_wsa_code(err_code, "sendto");
    }
    return static_cast<std::size_t>(n);
}

common::Result<std::size_t, platform::SocketError>
UdpSocket::recv_from(std::span<std::byte> buffer, Endpoint& source) {
    sockaddr_in addr{};
    int addr_len = sizeof(addr);
    int n = ::recvfrom(handle_.get(),
                       reinterpret_cast<char*>(buffer.data()),
                       static_cast<int>(buffer.size()), 0,
                       reinterpret_cast<sockaddr*>(&addr), &addr_len);
    if (n == SOCKET_ERROR) {
        int err_code = ::WSAGetLastError();
        return platform::SocketError::from_wsa_code(err_code, "recvfrom");
    }
    source = Endpoint(addr);
    return static_cast<std::size_t>(n);
}

bool UdpSocket::poll_read(int timeout_ms) const {
    WSAPOLLFD pfd{};
    pfd.fd = handle_.get();
    pfd.events = POLLIN;
    return ::WSAPoll(&pfd, 1, timeout_ms) > 0;
}

void UdpSocket::close() {
    handle_.close();
}

}  // namespace zephyr::net
