#include <gtest/gtest.h>
#include "framework/platform/socket/socket_runtime.h"
#include "framework/platform/socket/socket_handle.h"
#include "framework/platform/io/windows/iocp_service.h"

#include <array>
#include <cstring>

using namespace zephyr;

class IocpPoolTest : public ::testing::Test {
protected:
    void SetUp() override {
        auto r = platform::SocketRuntime::create();
        ASSERT_TRUE(r.is_ok()) << r.error().message;
        runtime_ = std::move(r.value());

        platform::io::IocpService::Config cfg;
        cfg.buffer_count  = 8;
        cfg.buffer_size   = 1200;
        cfg.context_count = 8;
        auto svc = platform::io::IocpService::create(cfg);
        ASSERT_TRUE(svc.is_ok()) << svc.error().message;
        iocp_ = std::move(svc.value());
    }

    platform::io::IocpService::Config small_cfg() {
        platform::io::IocpService::Config cfg;
        cfg.buffer_count  = 2;
        cfg.buffer_size   = 512;
        cfg.context_count = 2;
        return cfg;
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

        iocp_->register_socket(s);
        return {std::move(handle), ntohs(bound.sin_port)};
    }

    platform::SocketRuntime runtime_;
    std::unique_ptr<platform::io::IocpService> iocp_;
};

TEST_F(IocpPoolTest, PooledReceive) {
    auto [recv_handle, recv_port] = make_bound_socket();

    // Submit receive (pool-backed)
    platform::io::IoContext ctx;
    ctx.socket = recv_handle.get();
    auto submit = iocp_->async_receive(ctx);
    ASSERT_TRUE(submit.is_ok()) << submit.error().message;

    // Send a packet
    platform::NativeSocket send_s = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    ASSERT_NE(send_s, platform::kInvalidSocket);
    platform::SocketHandle sh(send_s);

    const char* msg = "pool-data";
    int len = static_cast<int>(std::strlen(msg));
    sockaddr_in dest{};
    dest.sin_family = AF_INET;
    dest.sin_addr.s_addr = ::inet_addr("127.0.0.1");
    dest.sin_port = htons(recv_port);
    ::sendto(send_s, msg, len, 0,
             reinterpret_cast<sockaddr*>(&dest), sizeof(dest));

    auto completions = iocp_->poll(std::chrono::milliseconds(200));
    ASSERT_FALSE(completions.empty());
    auto& c = completions[0];
    EXPECT_EQ(c.error.code, 0);
    EXPECT_EQ(c.bytes_transferred, static_cast<std::uint32_t>(len));
    EXPECT_TRUE(c.lease.is_valid());  // pool-backed
    EXPECT_EQ(c.lease->size(), static_cast<std::size_t>(len));
    EXPECT_EQ(std::memcmp(c.lease->data(), msg, len), 0);
}

TEST_F(IocpPoolTest, PoolExhaustionReturnsError) {
    auto cfg = small_cfg();  // only 2 buffers
    auto r = platform::io::IocpService::create(cfg);
    ASSERT_TRUE(r.is_ok());
    auto svc = std::move(r.value());
    auto [handle, _] = make_bound_socket();
    svc->register_socket(handle.get());

    platform::io::IoContext ctx;
    ctx.socket = handle.get();

    // Acquire all 2 buffers
    ASSERT_TRUE(svc->async_receive(ctx).is_ok());
    ASSERT_TRUE(svc->async_receive(ctx).is_ok());

    // 3rd should fail — pool exhausted
    auto third = svc->async_receive(ctx);
    ASSERT_TRUE(third.is_err());
}

TEST_F(IocpPoolTest, LeaseReleasedOnCompletion) {
    auto [recv_handle, recv_port] = make_bound_socket();

    EXPECT_EQ(iocp_->buffer_pool().available(), 8u);

    // Submit receive
    platform::io::IoContext ctx;
    ctx.socket = recv_handle.get();
    ASSERT_TRUE(iocp_->async_receive(ctx).is_ok());
    EXPECT_EQ(iocp_->buffer_pool().available(), 7u);  // one in flight

    // Send + complete
    platform::NativeSocket send_s = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    platform::SocketHandle sh(send_s);
    const char* msg = "x";
    sockaddr_in dest{};
    dest.sin_family = AF_INET;
    dest.sin_addr.s_addr = ::inet_addr("127.0.0.1");
    dest.sin_port = htons(recv_port);
    ::sendto(send_s, msg, 1, 0,
             reinterpret_cast<sockaddr*>(&dest), sizeof(dest));

    {
        auto completions = iocp_->poll(std::chrono::milliseconds(200));
        ASSERT_FALSE(completions.empty());
        // lease in completion holds the buffer
    }
    // After completion is destroyed, buffer returns to pool
    EXPECT_EQ(iocp_->buffer_pool().available(), 8u);
}

TEST_F(IocpPoolTest, ManyPacketsSteadyState) {
    auto [recv_handle, recv_port] = make_bound_socket();

    // Steady-state: submit 4 receives, send 4 packets, poll, repeat
    for (int round = 0; round < 10; ++round) {
        // Submit receives
        for (int i = 0; i < 4; ++i) {
            platform::io::IoContext ctx;
            ctx.socket = recv_handle.get();
            ASSERT_TRUE(iocp_->async_receive(ctx).is_ok());
        }

        // Send 4 packets
        platform::NativeSocket send_s = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        platform::SocketHandle sh(send_s);
        sockaddr_in dest{};
        dest.sin_family = AF_INET;
        dest.sin_addr.s_addr = ::inet_addr("127.0.0.1");
        dest.sin_port = htons(recv_port);
        for (int i = 0; i < 4; ++i) {
            char buf[32];
            int n = snprintf(buf, sizeof(buf), "pkt-%d-%d", round, i);
            ::sendto(send_s, buf, n, 0,
                     reinterpret_cast<sockaddr*>(&dest), sizeof(dest));
        }

        // Poll and verify
        auto completions = iocp_->poll(std::chrono::milliseconds(200));
        EXPECT_GE(completions.size(), 4u);
    }

    // Pool should be back to full after all completions processed
    EXPECT_EQ(iocp_->buffer_pool().available(), 8u);
    EXPECT_EQ(iocp_->context_pool().available(), 8u);
}
