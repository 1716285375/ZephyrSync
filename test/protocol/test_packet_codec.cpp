#include <gtest/gtest.h>
#include "protocol/binary/packet_encoder.h"
#include "protocol/binary/packet_decoder.h"
#include "protocol/binary/protocol_constants.h"
#include "framework/net/packet_metadata.h"

#include <array>
#include <cstring>

using namespace zephyr;

// ============================================================
// PacketEncoder
// ============================================================
TEST(PacketEncoder, EncodeRoundTrip) {
    protocol::PacketEncoder encoder;

    net::PacketMetadata meta;
    meta.sequence     = 1;
    meta.ack_sequence = 0;
    meta.ack_bits     = 0;
    meta.sender_tick  = 42;
    meta.message_type = static_cast<std::uint8_t>(protocol::MessageType::Ping);

    const char* body = "hello";
    std::span<const std::byte> payload(
        reinterpret_cast<const std::byte*>(body), 5);

    std::array<std::byte, 256> buf{};
    auto result = encoder.encode(buf, meta, payload);
    ASSERT_TRUE(result.is_ok());

    std::size_t written = result.value();
    // 22 header + 8 frame + 5 payload = 35
    EXPECT_EQ(written, 35u);
}

TEST(PacketEncoder, BufferTooSmall) {
    protocol::PacketEncoder encoder;
    net::PacketMetadata meta;
    std::array<std::byte, 10> tiny{};
    std::array<std::byte, 64> big_payload{};

    auto result = encoder.encode(tiny, meta, big_payload);
    ASSERT_TRUE(result.is_err());
    EXPECT_EQ(result.error().code,
              transport::TransportError::Code::PacketTooLarge);
}

TEST(PacketEncoder, MultiplePackets) {
    protocol::PacketEncoder encoder;

    for (int i = 0; i < 5; ++i) {
        net::PacketMetadata meta;
        meta.sequence = static_cast<std::uint16_t>(i);
        meta.message_type =
            static_cast<std::uint8_t>(protocol::MessageType::InputBundle);

        std::array<std::byte, 256> buf{};
        char body[16];
        snprintf(body, sizeof(body), "pkt-%d", i);
        std::span<const std::byte> payload(
            reinterpret_cast<const std::byte*>(body), std::strlen(body));

        auto result = encoder.encode(buf, meta, payload);
        ASSERT_TRUE(result.is_ok());
        EXPECT_EQ(result.value(), 30u + std::strlen(body));
    }
}

// ============================================================
// PacketDecoder
// ============================================================
TEST(PacketDecoder, DecodeValid) {
    // First encode, then decode
    protocol::PacketEncoder encoder;
    net::PacketMetadata meta;
    meta.sequence     = 7;
    meta.ack_sequence = 3;
    meta.ack_bits     = 0x0F;
    meta.sender_tick  = 100;
    meta.message_type = static_cast<std::uint8_t>(protocol::MessageType::Pong);

    const char* msg = "test-data";
    std::span<const std::byte> payload(
        reinterpret_cast<const std::byte*>(msg), 9);

    std::array<std::byte, 256> buf{};
    auto enc_result = encoder.encode(buf, meta, payload);
    ASSERT_TRUE(enc_result.is_ok());
    std::size_t len = enc_result.value();

    // Decode
    protocol::PacketDecoder decoder;
    net::Endpoint remote("127.0.0.1", 9000);
    auto dec_result = decoder.decode(
        std::span<const std::byte>(buf.data(), len), remote);
    ASSERT_TRUE(dec_result.is_ok());

    auto& pkt = dec_result.value();
    EXPECT_EQ(pkt.metadata.sequence, 7u);
    EXPECT_EQ(pkt.metadata.ack_sequence, 3u);
    EXPECT_EQ(pkt.metadata.ack_bits, 0x0Fu);
    EXPECT_EQ(pkt.metadata.sender_tick, 100u);
    EXPECT_EQ(pkt.metadata.message_type,
              static_cast<std::uint8_t>(protocol::MessageType::Pong));
    EXPECT_EQ(pkt.metadata.payload_length, 9u);
    EXPECT_EQ(pkt.payload.size(), 9u);
    EXPECT_EQ(std::memcmp(pkt.payload.data(), "test-data", 9), 0);
    EXPECT_EQ(pkt.remote, remote);
    EXPECT_EQ(pkt.session_id, session::SessionId{0});
}

TEST(PacketDecoder, InvalidMagic) {
    protocol::PacketDecoder decoder;
    net::Endpoint ep;

    std::array<std::byte, 64> buf{};
    // Write garbage
    buf[0] = std::byte{0x00};
    buf[1] = std::byte{0x00};

    auto result = decoder.decode(
        std::span<const std::byte>(buf.data(), buf.size()), ep);
    ASSERT_TRUE(result.is_err());
    EXPECT_EQ(result.error().code,
              transport::TransportError::Code::InvalidPacket);
}

TEST(PacketDecoder, TooSmall) {
    protocol::PacketDecoder decoder;
    net::Endpoint ep;
    std::array<std::byte, 5> tiny{};

    auto result = decoder.decode(
        std::span<const std::byte>(tiny.data(), tiny.size()), ep);
    ASSERT_TRUE(result.is_err());
    EXPECT_EQ(result.error().code,
              transport::TransportError::Code::InvalidPacket);
}

TEST(PacketDecoder, NonOwningPointer) {
    // Verify payload points into the original buffer
    protocol::PacketEncoder encoder;
    net::PacketMetadata meta;
    const char* msg = "pointer-test";
    std::span<const std::byte> payload(
        reinterpret_cast<const std::byte*>(msg), 12);

    std::array<std::byte, 256> buf{};
    auto enc = encoder.encode(buf, meta, payload);
    ASSERT_TRUE(enc.is_ok());

    protocol::PacketDecoder decoder;
    net::Endpoint ep;
    auto dec = decoder.decode(
        std::span<const std::byte>(buf.data(), enc.value()), ep);
    ASSERT_TRUE(dec.is_ok());

    // Payload should be inside the original buffer, not a copy
    auto& pkt = dec.value();
    EXPECT_GE(pkt.payload.data(), buf.data());
    EXPECT_LT(pkt.payload.data(), buf.data() + buf.size());
}

// ============================================================
// Round-trip with SessionId
// ============================================================
TEST(PacketCodec, SessionIdRoundTrip) {
    protocol::PacketEncoder encoder;

    net::PacketMetadata meta;
    meta.sequence = 1;

    std::array<std::byte, 256> buf{};
    // Fill with specific session_id in header
    protocol::ByteWriter writer(buf);
    protocol::PacketHeader hdr{};
    hdr.session_id      = 12345;
    hdr.packet_sequence = 1;
    hdr.payload_bytes   = protocol::MessageFrame::header_size;
    writer.write_header(hdr);
    protocol::MessageFrame frame{};
    frame.body_bytes = 0;
    writer.write_frame(frame);

    protocol::PacketDecoder decoder;
    net::Endpoint ep;
    auto result = decoder.decode(
        std::span<const std::byte>(buf.data(), writer.written()), ep);
    ASSERT_TRUE(result.is_ok());
    EXPECT_EQ(result.value().session_id, session::SessionId{12345});
}
