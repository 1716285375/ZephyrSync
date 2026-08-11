#include <gtest/gtest.h>
#include "framework/platform/socket/socket_runtime.h"
#include "framework/platform/socket/socket_handle.h"
#include "framework/platform/io/windows/iocp_service.h"
#include "framework/platform/io/windows/worker_pool.h"

#include <array>
#include <atomic>
#include <cstring>
#include <thread>

using namespace zephyr;

class WorkerPoolTest : public ::testing::Test {
protected:
    void SetUp() override {
        auto r = platform::SocketRuntime::create();
        ASSERT_TRUE(r.is_ok()) << r.error().message;
        runtime_ = std::move(r.value());

        platform::io::IocpService::Config cfg;
        cfg.buffer_count  = 256;
        cfg.buffer_size   = 1200;
        cfg.context_count = 256;
        auto svc = platform::io::IocpService::create(cfg);
        ASSERT_TRUE(svc.is_ok()) << svc.error().message;
        iocp_ = std::move(svc.value());
    }

    platform::SocketRuntime runtime_;
    std::unique_ptr<platform::io::IocpService> iocp_;
};

TEST_F(WorkerPoolTest, StartStop) {
    platform::io::WorkerPool pool(*iocp_, 2);
    pool.start();
    EXPECT_EQ(pool.worker_count(), 2u);
    pool.stop();  // graceful shutdown
    // drain any remaining completions
    auto remaining = pool.drain();
    SUCCEED();
}

TEST_F(WorkerPoolTest, WorkerPoolEcho) {
    // Create bound socket
    platform::NativeSocket s = ::WSASocketW(
        AF_INET, SOCK_DGRAM, IPPROTO_UDP,
        nullptr, 0, WSA_FLAG_OVERLAPPED);
    ASSERT_NE(s, platform::kInvalidSocket);
    platform::SocketHandle handle(s);

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = ::inet_addr("127.0.0.1");
    addr.sin_port = 0;
    ::bind(s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr));
    sockaddr_in bound{};
    int len = sizeof(bound);
    ::getsockname(s, reinterpret_cast<sockaddr*>(&bound), &len);
    std::uint16_t port = ntohs(bound.sin_port);

    ASSERT_TRUE(iocp_->register_socket(s).is_ok());

    // Submit a receive
    platform::io::IoContext ctx;
    ctx.socket = s;
    ASSERT_TRUE(iocp_->async_receive(ctx).is_ok());

    // Start worker pool (2 threads)
    platform::io::WorkerPool pool(*iocp_, 2);
    pool.start();

    // Send a packet
    platform::NativeSocket send_s = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    platform::SocketHandle sh(send_s);
    const char* msg = "worker-test";
    int msg_len = static_cast<int>(std::strlen(msg));
    sockaddr_in dest{};
    dest.sin_family = AF_INET;
    dest.sin_addr.s_addr = ::inet_addr("127.0.0.1");
    dest.sin_port = htons(port);
    ::sendto(send_s, msg, msg_len, 0,
             reinterpret_cast<sockaddr*>(&dest), sizeof(dest));

    // Wait for completion via drain
    std::vector<platform::io::IoCompletion> completions;
    for (int retry = 0; retry < 10 && completions.empty(); ++retry) {
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        completions = pool.drain();
    }

    pool.stop();

    ASSERT_FALSE(completions.empty());
    auto& c = completions[0];
    EXPECT_EQ(c.operation, platform::io::IoOperation::Receive);
    EXPECT_EQ(c.error.code, 0);
    EXPECT_EQ(c.bytes_transferred, static_cast<std::uint32_t>(msg_len));
    EXPECT_TRUE(c.lease.is_valid());
    EXPECT_EQ(std::memcmp(c.lease->data(), msg, msg_len), 0);
}

TEST_F(WorkerPoolTest, StressTest) {
    // Create receiver
    platform::NativeSocket recv_s = ::WSASocketW(
        AF_INET, SOCK_DGRAM, IPPROTO_UDP,
        nullptr, 0, WSA_FLAG_OVERLAPPED);
    ASSERT_NE(recv_s, platform::kInvalidSocket);
    platform::SocketHandle recv_handle(recv_s);

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = ::inet_addr("127.0.0.1");
    addr.sin_port = 0;
    ::bind(recv_s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr));
    sockaddr_in bound{};
    int len = sizeof(bound);
    ::getsockname(recv_s, reinterpret_cast<sockaddr*>(&bound), &len);
    std::uint16_t port = ntohs(bound.sin_port);
    ASSERT_TRUE(iocp_->register_socket(recv_s).is_ok());

    // Submit many receives
    constexpr int kPacketCount = 200;
    for (int i = 0; i < kPacketCount; ++i) {
        platform::io::IoContext ctx;
        ctx.socket = recv_s;
        ASSERT_TRUE(iocp_->async_receive(ctx).is_ok());
    }

    // Start workers
    platform::io::WorkerPool pool(*iocp_, 4);
    pool.start();

    // Send from multiple threads
    std::atomic<int> sent_count{0};
    auto sender = [&](int start, int count) {
        platform::NativeSocket s = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        platform::SocketHandle sh(s);
        sockaddr_in dest{};
        dest.sin_family = AF_INET;
        dest.sin_addr.s_addr = ::inet_addr("127.0.0.1");
        dest.sin_port = htons(port);

        for (int i = start; i < start + count; ++i) {
            char buf[32];
            int n = snprintf(buf, sizeof(buf), "stress-%d", i);
            int rc = ::sendto(s, buf, n, 0,
                             reinterpret_cast<sockaddr*>(&dest), sizeof(dest));
            if (rc > 0) sent_count.fetch_add(1);
        }
    };

    std::thread t1(sender, 0, 50);
    std::thread t2(sender, 50, 50);
    std::thread t3(sender, 100, 50);
    std::thread t4(sender, 150, 50);
    t1.join(); t2.join(); t3.join(); t4.join();

    // Collect completions
    std::vector<platform::io::IoCompletion> all;
    auto deadline = std::chrono::steady_clock::now() +
                    std::chrono::seconds(3);
    while (all.size() < static_cast<std::size_t>(sent_count.load())) {
        auto batch = pool.drain();
        for (auto& c : batch) all.push_back(std::move(c));
        if (std::chrono::steady_clock::now() > deadline) break;
    }

    pool.stop();

    EXPECT_GE(all.size(), static_cast<std::size_t>(sent_count.load()));
    for (auto& c : all) {
        EXPECT_EQ(c.error.code, 0);
        EXPECT_GT(c.bytes_transferred, 0u);
    }
}

TEST_F(WorkerPoolTest, CallbackHandler) {
    platform::NativeSocket s = ::WSASocketW(
        AF_INET, SOCK_DGRAM, IPPROTO_UDP,
        nullptr, 0, WSA_FLAG_OVERLAPPED);
    ASSERT_NE(s, platform::kInvalidSocket);
    platform::SocketHandle handle(s);

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = ::inet_addr("127.0.0.1");
    addr.sin_port = 0;
    ::bind(s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr));
    sockaddr_in bound{};
    int len = sizeof(bound);
    ::getsockname(s, reinterpret_cast<sockaddr*>(&bound), &len);
    std::uint16_t port = ntohs(bound.sin_port);
    ASSERT_TRUE(iocp_->register_socket(s).is_ok());

    platform::io::IoContext ctx;
    ctx.socket = s;
    ASSERT_TRUE(iocp_->async_receive(ctx).is_ok());

    std::atomic<int> received{0};
    platform::io::WorkerPool pool(*iocp_, 1);
    pool.set_handler([&](platform::io::IoCompletion&& c) {
        if (c.error.code == 0) received.fetch_add(1);
    });
    pool.start();

    // Send
    platform::NativeSocket send_s = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    platform::SocketHandle sh(send_s);
    sockaddr_in dest{};
    dest.sin_family = AF_INET;
    dest.sin_addr.s_addr = ::inet_addr("127.0.0.1");
    dest.sin_port = htons(port);
    ::sendto(send_s, "hi", 2, 0,
             reinterpret_cast<sockaddr*>(&dest), sizeof(dest));

    // Wait for handler
    for (int retry = 0; retry < 20 && received == 0; ++retry) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    pool.stop();
    EXPECT_EQ(received.load(), 1);
}

TEST_F(WorkerPoolTest, DrainEmptyWhenIdle) {
    platform::io::WorkerPool pool(*iocp_, 1);
    pool.start();

    auto result = pool.drain();
    EXPECT_TRUE(result.empty());

    pool.stop();
}
