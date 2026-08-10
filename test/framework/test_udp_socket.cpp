#include <gtest/gtest.h>
#include "framework/platform/socket/socket_runtime.h"
#include "framework/net/udp_socket.h"
#include "framework/platform/socket/endpoint.h"

#include <array>
#include <cstring>

using namespace zephyr;

TEST(UdpSocket, PingPong) {
    // 1. Initialize socket runtime
    auto rt_result = platform::SocketRuntime::create();
    ASSERT_TRUE(rt_result.is_ok()) << rt_result.error().message;
    auto runtime = std::move(rt_result.value());

    // 2. Create and bind socket A on loopback
    net::UdpSocket socket_a;
    auto r = socket_a.create();
    ASSERT_TRUE(r.is_ok()) << r.error().message;

    net::Endpoint bind_ep("127.0.0.1", 9000);
    r = socket_a.bind(bind_ep);
    ASSERT_TRUE(r.is_ok()) << r.error().message;

    // 3. Create socket B (ephemeral port)
    net::UdpSocket socket_b;
    r = socket_b.create();
    ASSERT_TRUE(r.is_ok()) << r.error().message;

    // 4. B sends a datagram to A
    const char* msg = "hello";
    std::array<std::byte, 128> send_buf{};
    std::memcpy(send_buf.data(), msg, 5);

    auto send_result = socket_b.send_to(
        bind_ep, std::span<const std::byte>(send_buf.data(), 5));
    ASSERT_TRUE(send_result.is_ok()) << send_result.error().message;
    EXPECT_EQ(send_result.value(), 5);

    // 5. A receives the datagram
    std::array<std::byte, net::kMaxDatagramBytes> recv_buf{};
    net::Endpoint sender;

    // Poll with a short timeout — the datagram should be ready immediately
    // on loopback
    ASSERT_TRUE(socket_a.poll_read(100));

    auto recv_result = socket_a.recv_from(recv_buf, sender);
    ASSERT_TRUE(recv_result.is_ok()) << recv_result.error().message;
    EXPECT_EQ(recv_result.value(), 5);

    // 6. Verify content
    EXPECT_EQ(std::memcmp(recv_buf.data(), "hello", 5), 0);

    // 7. Verify sender endpoint is populated (port is ephemeral, but IP is
    //    loopback)
    EXPECT_EQ(sender.ip_str(), "127.0.0.1");
}
