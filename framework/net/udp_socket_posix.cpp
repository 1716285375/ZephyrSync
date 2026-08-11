#include "framework/net/udp_socket.h"

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <unistd.h>
#include <poll.h>
#include <cerrno>
#include <cstring>

namespace zephyr::net {

common::Result<common::Success, platform::SocketError>
UdpSocket::create() {
    platform::NativeSocket s = ::socket(AF_INET, SOCK_DGRAM, 0);
    if (s < 0) {
        return platform::SocketError::from_last_error("socket");
    }

    int flags = ::fcntl(s, F_GETFL, 0);
    if (flags < 0) {
        ::close(s);
        return platform::SocketError::from_last_error("fcntl F_GETFL");
    }
    if (::fcntl(s, F_SETFL, flags | O_NONBLOCK) < 0) {
        ::close(s);
        return platform::SocketError::from_last_error("fcntl O_NONBLOCK");
    }

    handle_ = platform::SocketHandle(s);
    return common::Success{};
}

common::Result<common::Success, platform::SocketError>
UdpSocket::bind(const Endpoint& endpoint) {
    auto addr = endpoint.to_sockaddr_in();
    if (::bind(handle_.get(), reinterpret_cast<const sockaddr*>(&addr),
               sizeof(addr)) < 0) {
        return platform::SocketError::from_last_error("bind");
    }
    return common::Success{};
}

common::Result<std::size_t, platform::SocketError>
UdpSocket::send_to(const Endpoint& dest, std::span<const std::byte> data) {
    auto addr = dest.to_sockaddr_in();
    ssize_t n = ::sendto(handle_.get(), data.data(), data.size(), 0,
                         reinterpret_cast<const sockaddr*>(&addr),
                         sizeof(addr));
    if (n < 0) {
        return platform::SocketError::from_wsa_code(errno, "sendto");
    }
    return static_cast<std::size_t>(n);
}

common::Result<std::size_t, platform::SocketError>
UdpSocket::recv_from(std::span<std::byte> buffer, Endpoint& source) {
    sockaddr_in addr{};
    socklen_t addr_len = sizeof(addr);
    ssize_t n = ::recvfrom(handle_.get(), buffer.data(), buffer.size(), 0,
                           reinterpret_cast<sockaddr*>(&addr), &addr_len);
    if (n < 0) {
        return platform::SocketError::from_wsa_code(errno, "recvfrom");
    }
    source = Endpoint(addr);
    return static_cast<std::size_t>(n);
}

bool UdpSocket::poll_read(int timeout_ms) const {
    pollfd pfd{};
    pfd.fd = handle_.get();
    pfd.events = POLLIN;
    return ::poll(&pfd, 1, timeout_ms) > 0;
}

void UdpSocket::close() {
    handle_.close();
}

}  // namespace zephyr::net
