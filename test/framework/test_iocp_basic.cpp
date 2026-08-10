#include <gtest/gtest.h>
#include "framework/platform/socket/socket_runtime.h"
#include "framework/platform/socket/socket_handle.h"
#include "framework/platform/io/windows/iocp_service.h"
#include "framework/platform/io/windows/overlapped_context.h"

using namespace zephyr;

class IocpBasicTest : public ::testing::Test {
protected:
    void SetUp() override {
        auto r = platform::SocketRuntime::create();
        ASSERT_TRUE(r.is_ok()) << r.error().message;
        runtime_ = std::move(r.value());
    }

    platform::SocketRuntime runtime_;
};

TEST_F(IocpBasicTest, CreateService) {
    auto r = platform::io::IocpService::create();
    ASSERT_TRUE(r.is_ok()) << r.error().message;
    auto svc = std::move(r.value());
    EXPECT_NE(svc, nullptr);
}

TEST_F(IocpBasicTest, RegisterSocket) {
    auto r = platform::io::IocpService::create();
    ASSERT_TRUE(r.is_ok()) << r.error().message;
    auto svc = std::move(r.value());

    // Create a UDP socket with WSA_FLAG_OVERLAPPED
    platform::NativeSocket s = ::WSASocketW(
        AF_INET, SOCK_DGRAM, IPPROTO_UDP,
        nullptr, 0, WSA_FLAG_OVERLAPPED);
    ASSERT_NE(s, platform::kInvalidSocket);
    platform::SocketHandle handle(s);

    auto reg = svc->register_socket(handle.get());
    ASSERT_TRUE(reg.is_ok()) << reg.error().message;
}

TEST_F(IocpBasicTest, OverlappedContextLayout) {
    // Verify OVERLAPPED is at offset 0 (required for CONTAINING_RECORD)
    platform::io::OverlappedContext ctx;
    auto* base = reinterpret_cast<std::byte*>(&ctx);
    auto* ov   = reinterpret_cast<std::byte*>(&ctx.overlapped);
    EXPECT_EQ(ov - base, 0);
}

TEST_F(IocpBasicTest, OverlappedContextRoundTrip) {
    platform::io::OverlappedContext ctx;
    ctx.io.socket = platform::NativeSocket(42);
    ctx.io.operation = platform::io::IoOperation::Receive;

    auto* recovered = platform::io::OverlappedContext::from_overlapped(
        &ctx.overlapped);
    EXPECT_EQ(recovered, &ctx);
    EXPECT_EQ(recovered->io.socket, platform::NativeSocket(42));
}

TEST_F(IocpBasicTest, OverlappedContextBindBuffer) {
    platform::io::PacketBuffer buf(512);
    platform::io::OverlappedContext ctx;
    ctx.io.buffer = &buf;
    ctx.bind_buffer();

    EXPECT_NE(ctx.wsa_buf.buf, nullptr);
    EXPECT_EQ(ctx.wsa_buf.len, 512);
    // Should point into the buffer's data region
    EXPECT_EQ(reinterpret_cast<std::byte*>(ctx.wsa_buf.buf),
              buf.data());
}
