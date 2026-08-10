#include <gtest/gtest.h>
#include "framework/platform/io/io_operation.h"
#include "framework/platform/io/packet_buffer.h"
#include "framework/platform/io/io_context.h"
#include "framework/platform/io/io_completion.h"

using namespace zephyr;

TEST(IoOperation, DistinctValues) {
    EXPECT_NE(static_cast<int>(platform::io::IoOperation::Receive),
              static_cast<int>(platform::io::IoOperation::Send));
}

TEST(PacketBuffer, DefaultEmpty) {
    platform::io::PacketBuffer buf;
    EXPECT_EQ(buf.size(), 0);
    EXPECT_EQ(buf.capacity(), 0);
}

TEST(PacketBuffer, CapacityConstructor) {
    platform::io::PacketBuffer buf(1200);
    EXPECT_EQ(buf.size(), 0);
    EXPECT_EQ(buf.capacity(), 1200);
    EXPECT_NE(buf.data(), nullptr);
}

TEST(PacketBuffer, CopyFrom) {
    platform::io::PacketBuffer buf(128);
    const char* msg = "hello";
    std::array<std::byte, 5> src{};
    std::memcpy(src.data(), msg, 5);

    buf.copy_from(std::span<const std::byte>(src.data(), 5));
    EXPECT_EQ(buf.size(), 5);
    EXPECT_EQ(buf.capacity(), 128);
    EXPECT_EQ(std::memcmp(buf.data(), "hello", 5), 0);
}

TEST(PacketBuffer, Span) {
    platform::io::PacketBuffer buf(64);
    buf.copy_from(std::span<const std::byte>(
        reinterpret_cast<const std::byte*>("test"), 4));

    auto sp = buf.span();
    EXPECT_EQ(sp.size(), 4);
    EXPECT_EQ(sp[0], std::byte('t'));
}

TEST(PacketBuffer, Clear) {
    platform::io::PacketBuffer buf(64);
    buf.copy_from(std::span<const std::byte>(
        reinterpret_cast<const std::byte*>("data"), 4));
    buf.clear();
    EXPECT_EQ(buf.size(), 0);
    EXPECT_EQ(buf.capacity(), 64);
}

TEST(PacketBuffer, Move) {
    platform::io::PacketBuffer a(128);
    a.copy_from(std::span<const std::byte>(
        reinterpret_cast<const std::byte*>("move"), 4));

    platform::io::PacketBuffer b = std::move(a);
    // a is moved-from, b owns the data
    EXPECT_EQ(b.size(), 4);
    EXPECT_EQ(b.capacity(), 128);
}

TEST(IoContext, DefaultFields) {
    platform::io::IoContext ctx;
    EXPECT_EQ(ctx.operation, platform::io::IoOperation::Receive);
    EXPECT_EQ(ctx.socket, platform::kInvalidSocket);
    EXPECT_EQ(ctx.buffer, nullptr);
    EXPECT_EQ(ctx.user_context, 0);
}

TEST(IoCompletion, DefaultFields) {
    platform::io::IoCompletion comp;
    EXPECT_EQ(comp.operation, platform::io::IoOperation::Receive);
    EXPECT_EQ(comp.bytes_transferred, 0);
    EXPECT_EQ(comp.error.code, 0);
    EXPECT_EQ(comp.buffer.size(), 0);
    EXPECT_EQ(comp.user_context, 0);
}
