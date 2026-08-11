#include <gtest/gtest.h>
#include "framework/platform/socket/socket_runtime.h"
#include "framework/platform/socket/socket_handle.h"
#include "framework/platform/io/windows/iocp_service.h"
#include "framework/platform/io/windows/overlapped_context.h"
#include "framework/net/endpoint.h"

#include <array>
#include <cstring>

using namespace zephyr;

class IocpSendTest : public ::testing::Test {
protected:
    void SetUp() override {
        auto r = platform::SocketRuntime::create();
        ASSERT_TRUE(r.is_ok()) << r.error().message;
        runtime_ = std::move(r.value());

        r = platform::io::IocpService::create();
        ASSERT_TRUE(r.is_ok()) << r.error().message;
        iocp_ = std::move(r.value());
    }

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
        addr.sin_port = 0;
        ::bind(s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr));

        sockaddr_in bound{};
        int len = sizeof(bound);
        ::getsockname(s, reinterpret_cast<sockaddr*>(&bound), &len);

        auto reg = iocp_->register_socket(s);
        EXPECT_TRUE(reg.is_ok()) << reg.error().message;
        return {std::move(handle), ntohs(bound.sin_port)};
    }

    platform::SocketRuntime runtime_;
    std::unique_ptr<platform::io::IocpService> iocp_;
};

TEST_F(IocpSendTest, SingleDatagramSend) {
    auto [recv_handle, recv_port] = make_bound_socket();

    // Post a receive so the send has somewhere to go
    platform::io::PacketBuffer recv_buf(1200);
    platform::io::IoContext recv_ctx;
    recv_ctx.socket = recv_handle.get();
    recv_ctx.buffer = &recv_buf;
    ASSERT_TRUE(iocp_->async_receive(recv_ctx).is_ok());

    // Create sender socket and register
    auto [send_handle, _] = make_bound_socket();

    // Prepare send data
    const char* msg = "hello-async-send";
    int msg_len = static_cast<int>(std::strlen(msg));
    platform::io::PacketBuffer send_buf(1200);
    send_buf.copy_from(std::span<const std::byte>(
        reinterpret_cast<const std::byte*>(msg), msg_len));

    platform::io::IoContext send_ctx;
    send_ctx.operation = platform::io::IoOperation::Send;
    send_ctx.socket = send_handle.get();
    send_ctx.buffer = &send_buf;
    send_ctx.remote = net::Endpoint("127.0.0.1", recv_port);

    auto submit = iocp_->async_send(send_ctx);
    ASSERT_TRUE(submit.is_ok()) << submit.error().message;

    // Poll for both completions
    auto completions = iocp_->poll(std::chrono::milliseconds(200));
    ASSERT_GE(completions.size(), 2u);

    // Find send and recv completions
    bool found_send = false;
    bool found_recv = false;
    for (auto& c : completions) {
        if (c.operation == platform::io::IoOperation::Send) {
            found_send = true;
            EXPECT_EQ(c.error.code, 0);
            EXPECT_EQ(c.bytes_transferred,
                      static_cast<std::uint32_t>(msg_len));
        }
        if (c.operation == platform::io::IoOperation::Receive) {
            found_recv = true;
            EXPECT_EQ(c.error.code, 0);
            EXPECT_EQ(c.bytes_transferred,
                      static_cast<std::uint32_t>(msg_len));
            EXPECT_EQ(std::memcmp(c.buffer.data(), msg, msg_len), 0);
        }
    }
    EXPECT_TRUE(found_send);
    EXPECT_TRUE(found_recv);
}

TEST_F(IocpSendTest, SendToUnreachableNoCrash) {
    auto [send_handle, _] = make_bound_socket();

    const char* msg = "nobody-listening";
    int msg_len = static_cast<int>(std::strlen(msg));
    platform::io::PacketBuffer send_buf(1200);
    send_buf.copy_from(std::span<const std::byte>(
        reinterpret_cast<const std::byte*>(msg), msg_len));

    platform::io::IoContext send_ctx;
    send_ctx.operation = platform::io::IoOperation::Send;
    send_ctx.socket = send_handle.get();
    send_ctx.buffer = &send_buf;
    send_ctx.remote = net::Endpoint("127.0.0.1", 19999);  // nobody here

    auto submit = iocp_->async_send(send_ctx);
    ASSERT_TRUE(submit.is_ok()) << submit.error().message;

    // Send to unreachable UDP port — on localhost this typically
    // "succeeds" (datagram is sent, just nobody receives it).
    // The completion should arrive without crashing.
    auto completions = iocp_->poll(std::chrono::milliseconds(200));
    ASSERT_GE(completions.size(), 1u);
    EXPECT_EQ(completions[0].operation, platform::io::IoOperation::Send);
    // code==0 is expected (UDP send "succeeds" even without a listener)
}
