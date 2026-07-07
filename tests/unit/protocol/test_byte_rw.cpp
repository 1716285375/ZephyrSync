#include <gtest/gtest.h>
#include "zephyr/protocol/byte_writer.hpp"
#include "zephyr/protocol/byte_reader.hpp"
#include "zephyr/protocol/messages.hpp"

#include <array>

using namespace zephyr::protocol;

TEST(ByteReaderWriter, RoundTripU8) {
    std::array<std::byte, 64> buf{};
    ByteWriter writer(buf);
    EXPECT_TRUE(writer.write_u8(42));
    EXPECT_TRUE(writer.write_u8(255));
    EXPECT_TRUE(writer.write_u8(0));

    ByteReader reader(writer.data());
    std::uint8_t v{};
    EXPECT_TRUE(reader.read_u8(v));
    EXPECT_EQ(v, 42);
    EXPECT_TRUE(reader.read_u8(v));
    EXPECT_EQ(v, 255);
    EXPECT_TRUE(reader.read_u8(v));
    EXPECT_EQ(v, 0);
}

TEST(ByteReaderWriter, RoundTripU16) {
    std::array<std::byte, 64> buf{};
    ByteWriter writer(buf);
    EXPECT_TRUE(writer.write_u16(0x1234));
    EXPECT_TRUE(writer.write_u16(0xFFFF));
    EXPECT_TRUE(writer.write_u16(0x0000));

    ByteReader reader(writer.data());
    std::uint16_t v{};
    EXPECT_TRUE(reader.read_u16(v));
    EXPECT_EQ(v, 0x1234);
    EXPECT_TRUE(reader.read_u16(v));
    EXPECT_EQ(v, 0xFFFF);
    EXPECT_TRUE(reader.read_u16(v));
    EXPECT_EQ(v, 0x0000);
}

TEST(ByteReaderWriter, RoundTripU32) {
    std::array<std::byte, 64> buf{};
    ByteWriter writer(buf);
    EXPECT_TRUE(writer.write_u32(0xDEADBEEF));
    EXPECT_TRUE(writer.write_u32(0));

    ByteReader reader(writer.data());
    std::uint32_t v{};
    EXPECT_TRUE(reader.read_u32(v));
    EXPECT_EQ(v, 0xDEADBEEF);
    EXPECT_TRUE(reader.read_u32(v));
    EXPECT_EQ(v, 0);
}

TEST(ByteReaderWriter, RoundTripMixed) {
    std::array<std::byte, 64> buf{};
    ByteWriter writer(buf);
    EXPECT_TRUE(writer.write_u8(0xAA));
    EXPECT_TRUE(writer.write_u16(0xBBCC));
    EXPECT_TRUE(writer.write_u32(0xDDEEFF00));

    ByteReader reader(writer.data());
    std::uint8_t a{};
    std::uint16_t b{};
    std::uint32_t c{};
    EXPECT_TRUE(reader.read_u8(a));
    EXPECT_EQ(a, 0xAA);
    EXPECT_TRUE(reader.read_u16(b));
    EXPECT_EQ(b, 0xBBCC);
    EXPECT_TRUE(reader.read_u32(c));
    EXPECT_EQ(c, 0xDDEEFF00);
}

TEST(ByteReaderWriter, BufferOverflowPrevention) {
    std::array<std::byte, 3> buf{};
    ByteWriter writer(buf);
    EXPECT_TRUE(writer.write_u8(1));
    EXPECT_TRUE(writer.write_u16(2));
    EXPECT_FALSE(writer.write_u32(3));  // not enough space

    ByteReader reader(writer.data());
    std::uint8_t v8{};
    std::uint16_t v16{};
    std::uint32_t v32{};
    EXPECT_TRUE(reader.read_u8(v8));
    EXPECT_TRUE(reader.read_u16(v16));
    EXPECT_FALSE(reader.read_u32(v32));  // not enough data
}

TEST(PacketHeader, RoundTrip) {
    std::array<std::byte, 128> buf{};
    ByteWriter writer(buf);

    PacketHeader sent{};
    sent.magic = kProtocolMagic;
    sent.protocol_version = kProtocolVersion;
    sent.session_id = 0x12345678;
    sent.packet_sequence = 100;
    sent.ack_sequence = 99;
    sent.ack_bits = 0xAAAAAAAA;
    sent.sender_tick = 500;
    sent.payload_bytes = 10;

    EXPECT_TRUE(writer.write_header(sent));

    ByteReader reader(writer.data());
    PacketHeader recv{};
    recv.magic = 0;  // zero out defaults
    EXPECT_TRUE(reader.read_header(recv));

    EXPECT_EQ(recv.magic, sent.magic);
    EXPECT_EQ(recv.protocol_version, sent.protocol_version);
    EXPECT_EQ(recv.session_id, sent.session_id);
    EXPECT_EQ(recv.packet_sequence, sent.packet_sequence);
    EXPECT_EQ(recv.ack_sequence, sent.ack_sequence);
    EXPECT_EQ(recv.ack_bits, sent.ack_bits);
    EXPECT_EQ(recv.sender_tick, sent.sender_tick);
    EXPECT_EQ(recv.payload_bytes, sent.payload_bytes);
}

TEST(PacketHeader, RejectBadMagic) {
    // Create a packet with wrong magic
    std::array<std::byte, 128> buf{};
    ByteWriter writer(buf);
    PacketHeader hdr{};
    hdr.magic = 0x1234;  // wrong
    writer.write_header(hdr);

    ByteReader reader(writer.data());
    PacketHeader recv{};
    recv.magic = 0;
    EXPECT_TRUE(reader.read_header(recv));
    EXPECT_NE(recv.magic, kProtocolMagic);
}

TEST(PacketHeader, RejectShortPacket) {
    std::array<std::byte, 10> buf{};
    ByteReader reader(buf);
    PacketHeader hdr{};
    EXPECT_FALSE(reader.read_header(hdr));
}

TEST(MessageFrame, RoundTrip) {
    std::array<std::byte, 64> buf{};
    ByteWriter writer(buf);

    MessageFrame sent{};
    sent.message_type = static_cast<std::uint8_t>(MessageType::Ping);
    sent.channel = 0;
    sent.message_sequence = 42;
    sent.body_bytes = 0;

    EXPECT_TRUE(writer.write_frame(sent));

    ByteReader reader(writer.data());
    MessageFrame recv{};
    EXPECT_TRUE(reader.read_frame(recv));

    EXPECT_EQ(recv.message_type, sent.message_type);
    EXPECT_EQ(recv.channel, sent.channel);
    EXPECT_EQ(recv.message_sequence, sent.message_sequence);
    EXPECT_EQ(recv.body_bytes, sent.body_bytes);
}
