#pragma once

#ifdef _WIN32
#include <WinSock2.h>
#include <WS2tcpip.h>
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#endif

#include <string>
#include <cstdint>
#include <cstring>

namespace zephyr::net {

class Endpoint {
public:
    Endpoint() : addr_{} {
        addr_.sin_family = AF_INET;
    }

    Endpoint(const char* ip, std::uint16_t port) : addr_{} {
        addr_.sin_family = AF_INET;
        addr_.sin_port = htons(port);
        ::inet_pton(AF_INET, ip, &addr_.sin_addr);
    }

    explicit Endpoint(std::uint16_t port) : addr_{} {
        addr_.sin_family = AF_INET;
        addr_.sin_port = htons(port);
        addr_.sin_addr.s_addr = INADDR_ANY;
    }

    /// Construct from a received sockaddr_in (used by UdpSocket::recv_from).
    explicit Endpoint(const sockaddr_in& addr) : addr_(addr) {}

    [[nodiscard]] std::string ip_str() const {
        char buf[INET_ADDRSTRLEN];
        ::inet_ntop(AF_INET, &addr_.sin_addr, buf, sizeof(buf));
        return buf;
    }

    [[nodiscard]] std::uint16_t port() const noexcept {
        return ntohs(addr_.sin_port);
    }

    [[nodiscard]] const sockaddr_in& to_sockaddr_in() const noexcept {
        return addr_;
    }

    [[nodiscard]] bool operator==(const Endpoint& other) const noexcept {
        return addr_.sin_port == other.addr_.sin_port
            && addr_.sin_addr.s_addr == other.addr_.sin_addr.s_addr;
    }

    [[nodiscard]] bool operator!=(const Endpoint& other) const noexcept {
        return !(*this == other);
    }

private:
    sockaddr_in addr_{};
};

}  // namespace zephyr::net
