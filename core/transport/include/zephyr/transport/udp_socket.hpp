#pragma once

#include "zephyr/transport/socket_error.hpp"
#include "zephyr/transport/endpoint.hpp"

#include <sys/socket.h>
#include <poll.h>
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <span>

namespace zephyr::transport {

constexpr std::size_t kMaxDatagramBytes = 1200;

class UdpSocket {
public:
    UdpSocket() : fd_(-1) {}

    ~UdpSocket() { close(); }

    UdpSocket(const UdpSocket&) = delete;
    UdpSocket& operator=(const UdpSocket&) = delete;
    UdpSocket(UdpSocket&& other) noexcept : fd_(other.fd_) { other.fd_ = -1; }
    UdpSocket& operator=(UdpSocket&& other) noexcept {
        if (this != &other) { close(); fd_ = other.fd_; other.fd_ = -1; }
        return *this;
    }

    SocketError create() {
        fd_ = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        if (fd_ < 0) return SocketError::BindFailed;

        int flags = fcntl(fd_, F_GETFL, 0);
        if (flags < 0 || fcntl(fd_, F_SETFL, flags | O_NONBLOCK) < 0) {
            close();
            return SocketError::BindFailed;
        }
        return SocketError::None;
    }

    SocketError bind(const Endpoint& endpoint) {
        if (::bind(fd_, reinterpret_cast<const sockaddr*>(&endpoint.addr()),
                   endpoint.addr_len()) < 0) {
            return SocketError::BindFailed;
        }
        return SocketError::None;
    }

    SocketError send_to(const Endpoint& dest, std::span<const std::byte> data,
                        std::size_t& bytes_sent) {
        bytes_sent = 0;
        auto n = sendto(fd_, data.data(), data.size(), 0,
                         reinterpret_cast<const sockaddr*>(&dest.addr()),
                         dest.addr_len());
        if (n < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) return SocketError::WouldBlock;
            if (errno == EINTR) return SocketError::Interrupted;
            return SocketError::SendFailed;
        }
        bytes_sent = static_cast<std::size_t>(n);
        return SocketError::None;
    }

    SocketError recv_from(std::span<std::byte> buffer, Endpoint& source,
                          std::size_t& bytes_received) {
        bytes_received = 0;
        socklen_t addr_len = source.addr_len();
        auto n = recvfrom(fd_, buffer.data(), buffer.size(), 0,
                           reinterpret_cast<sockaddr*>(&source.addr()),
                           &addr_len);
        if (n < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) return SocketError::WouldBlock;
            if (errno == EINTR) return SocketError::Interrupted;
            return SocketError::ReceiveFailed;
        }
        bytes_received = static_cast<std::size_t>(n);
        return SocketError::None;
    }

    [[nodiscard]] bool poll_read(int timeout_ms) const {
        pollfd pfd{};
        pfd.fd = fd_;
        pfd.events = POLLIN;
        return ::poll(&pfd, 1, timeout_ms) > 0;
    }

    void close() {
        if (fd_ >= 0) {
            ::close(fd_);
            fd_ = -1;
        }
    }

    [[nodiscard]] int fd() const noexcept { return fd_; }
    [[nodiscard]] bool is_valid() const noexcept { return fd_ >= 0; }

private:
    int fd_;
};

}  // namespace zephyr::transport
