#include <gtest/gtest.h>
#include "framework/platform/socket/socket_runtime.h"
#include "framework/platform/socket/socket_handle.h"
#include "framework/platform/io/windows/iocp_service.h"
#include "framework/platform/io/windows/overlapped_context.h"
#include "framework/net/endpoint.h"

#include <array>
#include <cstring>

using namespace zephyr;

class IocpRecvTest : public ::testing::Test {
protected:
    void SetUp() override {
        auto r = platform::SocketRuntime::create();
        ASSERT_TRUE(r.is_ok()) << r.error().message;
        runtime_ = std::move(r.value());

        r = platform::io::IocpService::create();
        ASSERT_TRUE(r.is_ok()) << r.error().message;
        iocp_ = std::move(r.value());
    }

    /// Create an overlapped UDP socket, bind to 127.0.0.1:port,
    /// and register with IOCP. Returns bound port.
    std::pair<platform::SocketHandle, std::uint16_t>
    make_bound_socket() {
        platform::NativeSocket s = ::WSASocketW(
            AF_INET, SOCK_DGRAM, IPPROTO_UDP,
            nullptr, 0, WSA_FLAG_OVERLAPPED);
        EXPECT_NE(s, platform::kInvalidSocket);
        platform::SocketHandle handle(s);

        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = ::inet_addr("127.0.0.1");
        addr.sin_port = 0;  // OS picks port
        int rc = ::bind(s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr));
        EXPECT_EQ(rc, 0);

        // Read back the assigned port
        sockaddr_in bound{};
        int len = sizeof(bound);
        ::getsockname(s, reinterpret_cast<sockaddr*>(&bound), &len);
        std::uint16_t port = ntohs(bound.sin_port);

        auto reg = iocp_->register_socket(s);
        EXPECT_TRUE(reg.is_ok()) << reg.error().message;

        return {std::move(handle), port};
    }

    platform::SocketRuntime runtime_;
    std::unique_ptr<platform::io::IocpService> iocp_;
};

TEST_F(IocpRecvTest, SingleDatagramReceive) {
    // 1. Create and bind socket A (receiver)
    auto [recv_handle, recv_port] = make_bound_socket();

    // 2. Prepare receive buffer and submit async_receive
    platform::io::PacketBuffer recv_buf(1200);
    platform::io::IoContext ctx;
    ctx.operation = platform::io::IoOperation::Receive;
    ctx.socket = recv_handle.get();
    ctx.buffer = &recv_buf;

    auto submit = iocp_->async_receive(ctx);
    ASSERT_TRUE(submit.is_ok()) << submit.error().message;

    // 3. Send a datagram from socket B
    platform::NativeSocket send_sock = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    ASSERT_NE(send_sock, platform::kInvalidSocket);
    platform::SocketHandle send_handle(send_sock);

    const char* msg = "hello-iocp";
    int msg_len = static_cast<int>(std::strlen(msg));

    sockaddr_in dest{};
    dest.sin_family = AF_INET;
    dest.sin_addr.s_addr = ::inet_addr("127.0.0.1");
    dest.sin_port = htons(recv_port);
    int sent = ::sendto(send_sock, msg, msg_len, 0,
                        reinterpret_cast<sockaddr*>(&dest), sizeof(dest));
    ASSERT_GT(sent, 0);

    // 4. Poll IOCP — the receive should complete quickly on localhost
    auto completions = iocp_->poll(std::chrono::milliseconds(200));
    ASSERT_FALSE(completions.empty());

    auto& comp = completions[0];
    EXPECT_EQ(comp.operation, platform::io::IoOperation::Receive);
    EXPECT_EQ(comp.socket, recv_handle.get());
    EXPECT_EQ(comp.error.code, 0);
    EXPECT_GT(comp.bytes_transferred, 0u);
    EXPECT_EQ(comp.bytes_transferred, static_cast<std::uint32_t>(msg_len));
    EXPECT_EQ(std::memcmp(comp.buffer.data(), msg, msg_len), 0);
}

TEST_F(IocpRecvTest, MultipleDatagrams) {
    auto [recv_handle, recv_port] = make_bound_socket();

    // Submit 3 receives
    platform::io::PacketBuffer buf_a(1200);
    platform::io::PacketBuffer buf_b(1200);
    platform::io::PacketBuffer buf_c(1200);

    {
        platform::io::IoContext ctx;
        ctx.socket = recv_handle.get();
        ctx.buffer = &buf_a;
        ASSERT_TRUE(iocp_->async_receive(ctx).is_ok());
    }
    {
        platform::io::IoContext ctx;
        ctx.socket = recv_handle.get();
        ctx.buffer = &buf_b;
        ASSERT_TRUE(iocp_->async_receive(ctx).is_ok());
    }
    {
        platform::io::IoContext ctx;
        ctx.socket = recv_handle.get();
        ctx.buffer = &buf_c;
        ASSERT_TRUE(iocp_->async_receive(ctx).is_ok());
    }

    // Send 3 packets
    platform::NativeSocket send_sock = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    ASSERT_NE(send_sock, platform::kInvalidSocket);
    platform::SocketHandle send_handle(send_sock);

    sockaddr_in dest{};
    dest.sin_family = AF_INET;
    dest.sin_addr.s_addr = ::inet_addr("127.0.0.1");
    dest.sin_port = htons(recv_port);

    auto send_msg = [&](const char* m) {
        int n = static_cast<int>(std::strlen(m));
        int rc = ::sendto(send_sock, m, n, 0,
                          reinterpret_cast<sockaddr*>(&dest), sizeof(dest));
        ASSERT_GT(rc, 0);
    };
    send_msg("aaa");
    send_msg("bbbbbb");
    send_msg("ccccccccc");

    // Poll — should get 3 completions
    auto completions = iocp_->poll(std::chrono::milliseconds(200));
    EXPECT_GE(completions.size(), 3u);

    // Collect received payloads
    std::string received;
    for (auto& c : completions) {
        if (c.error.code == 0 && c.bytes_transferred > 0) {
            received += std::string(
                reinterpret_cast<const char*>(c.buffer.data()),
                c.bytes_transferred);
            received += ",";
        }
    }
    // Verify all three messages arrived (order not guaranteed for UDP,
    // but on localhost they usually arrive in order)
    EXPECT_TRUE(received.find("aaa") != std::string::npos);
    EXPECT_TRUE(received.find("bbbbbb") != std::string::npos);
    EXPECT_TRUE(received.find("ccccccccc") != std::string::npos);
}

TEST_F(IocpRecvTest, PollTimeoutReturnsEmpty) {
    auto [recv_handle, _] = make_bound_socket();

    // Submit receive but don't send anything
    platform::io::PacketBuffer buf(512);
    platform::io::IoContext ctx;
    ctx.socket = recv_handle.get();
    ctx.buffer = &buf;
    ASSERT_TRUE(iocp_->async_receive(ctx).is_ok());

    // Short poll — nothing should arrive
    auto completions = iocp_->poll(std::chrono::milliseconds(10));
    EXPECT_TRUE(completions.empty());
}
