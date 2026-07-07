#pragma once

#include <netinet/in.h>
#include <arpa/inet.h>
#include <cstring>
#include <string>
#include <cstdint>

namespace zephyr::transport {

class Endpoint {
public:
    Endpoint() {
        std::memset(&addr_, 0, sizeof(addr_));
        addr_.sin_family = AF_INET;
    }

    Endpoint(const char* ip, std::uint16_t port) {
        std::memset(&addr_, 0, sizeof(addr_));
        addr_.sin_family = AF_INET;
        addr_.sin_port = htons(port);
        inet_pton(AF_INET, ip, &addr_.sin_addr);
    }

    Endpoint(std::uint16_t port) {
        std::memset(&addr_, 0, sizeof(addr_));
        addr_.sin_family = AF_INET;
        addr_.sin_port = htons(port);
        addr_.sin_addr.s_addr = INADDR_ANY;
    }

    [[nodiscard]] const sockaddr_in& addr() const noexcept { return addr_; }
    [[nodiscard]] sockaddr_in& addr() noexcept { return addr_; }
    [[nodiscard]] socklen_t addr_len() const noexcept { return sizeof(addr_); }

    [[nodiscard]] std::string ip_str() const {
        char buf[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &addr_.sin_addr, buf, sizeof(buf));
        return buf;
    }

    [[nodiscard]] std::uint16_t port() const noexcept {
        return ntohs(addr_.sin_port);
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

}  // namespace zephyr::transport
