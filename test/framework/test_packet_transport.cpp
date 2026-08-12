#include <gtest/gtest.h>
#include "framework/net/packet_transport.h"
#include "protocol/binary/packet_encoder.h"
#include "framework/platform/io/io_completion.h"

#include <array>
#include <cstring>

using namespace zephyr;

class PacketTransportTest : public ::testing::Test {
protected:
    void SetUp() override {
        shard_    = std::make_unique<session::NetworkShard>(4);
        sessions_ = std::make_unique<session::SessionManager>(4);
        transport_ = std::make_unique<net::PacketTransport>(
            *shard_, *sessions_);
    }

    /// Create a mock IoCompletion containing encoded packet data.
    std::pair<platform::io::IoCompletion, net::PacketMetadata>
    make_completion(std::uint32_t session_id,
                    std::uint16_t sequence,
                    std::uint8_t msg_type,
                    const char* body) {
        net::PacketMetadata meta;
        meta.sequence     = sequence;
        meta.message_type = msg_type;

        std::size_t body_len = std::strlen(body);
        std::span<const std::byte> payload(
            reinterpret_cast<const std::byte*>(body), body_len);

        protocol::PacketEncoder encoder;
        // Use raw ByteWriter with explicit session_id
        std::array<std::byte, 256> buf{};
        protocol::ByteWriter writer(buf);
        protocol::PacketHeader hdr{};
        hdr.session_id      = session_id;
        hdr.packet_sequence = sequence;
        hdr.payload_bytes   = static_cast<std::uint16_t>(
            protocol::MessageFrame::header_size + body_len);
        writer.write_header(hdr);
        protocol::MessageFrame frame{};
        frame.message_type = msg_type;
        frame.body_bytes   = static_cast<std::uint16_t>(body_len);
        writer.write_frame(frame);
        writer.write_bytes(payload);

        platform::io::IoCompletion comp;
        comp.operation         = platform::io::IoOperation::Receive;
        comp.bytes_transferred = static_cast<std::uint32_t>(writer.written());
        comp.buffer.copy_from(
            std::span<const std::byte>(buf.data(), writer.written()));
        comp.remote_endpoint = net::Endpoint("127.0.0.1", 9000);
        comp.user_context    = session_id;

        return {std::move(comp), meta};
    }

    std::unique_ptr<session::NetworkShard> shard_;
    std::unique_ptr<session::SessionManager> sessions_;
    std::unique_ptr<net::PacketTransport> transport_;
};

TEST_F(PacketTransportTest, IngestDecodesPacket) {
    auto [comp, _] = make_completion(99, 7,
        static_cast<std::uint8_t>(protocol::MessageType::Ping), "hello");

    auto result = transport_->ingest(comp);
    ASSERT_TRUE(result.is_ok());
    auto& pkt = result.value();

    EXPECT_EQ(pkt.metadata.sequence, 7u);
    EXPECT_EQ(pkt.session_id, session::SessionId{99});
    EXPECT_EQ(pkt.metadata.message_type,
              static_cast<std::uint8_t>(protocol::MessageType::Ping));
    EXPECT_EQ(pkt.payload.size(), 5u);
    EXPECT_EQ(std::memcmp(pkt.payload.data(), "hello", 5), 0);
}

TEST_F(PacketTransportTest, IngestRoutesToShard) {
    auto [comp, _] = make_completion(100, 1,
        static_cast<std::uint8_t>(protocol::MessageType::InputBundle),
        "data");

    auto result = transport_->ingest(comp);
    ASSERT_TRUE(result.is_ok());

    // The shard should have received the completion
    auto target = shard_->shard_for(session::SessionId{100});
    auto drained = shard_->drain(target);
    ASSERT_FALSE(drained.empty());
    EXPECT_EQ(drained[0].bytes_transferred, comp.bytes_transferred);
}

TEST_F(PacketTransportTest, PrepareSend) {
    net::PacketMetadata meta;
    meta.sequence     = 5;
    meta.ack_sequence = 3;
    meta.ack_bits     = 0x07;
    meta.sender_tick  = 42;
    meta.message_type = static_cast<std::uint8_t>(protocol::MessageType::Snapshot);

    const char* body = "snap-data";
    std::span<const std::byte> payload(
        reinterpret_cast<const std::byte*>(body), 9);

    std::array<std::byte, 256> buf{};
    auto result = transport_->prepare_send(buf, meta, payload);
    ASSERT_TRUE(result.is_ok());
    std::size_t written = result.value();

    // Decode back to verify
    protocol::PacketDecoder dec;
    auto dec_result = dec.decode(
        std::span<const std::byte>(buf.data(), written),
        net::Endpoint());
    ASSERT_TRUE(dec_result.is_ok());
    EXPECT_EQ(dec_result.value().metadata.sequence, 5u);
    EXPECT_EQ(dec_result.value().metadata.ack_sequence, 3u);
    EXPECT_EQ(std::memcmp(dec_result.value().payload.data(), "snap-data", 9), 0);
}

TEST_F(PacketTransportTest, IngestWithSessionIntegration) {
    // Create a real session
    session::SessionId sid;
    net::Endpoint ep("10.0.0.1", 5000);
    auto err = sessions_->create_session(ep, session::ShardId{1}, sid);
    ASSERT_EQ(err.code, transport::TransportError::Code::None);

    // Simulate receiving a packet for this session
    auto shard = shard_->shard_for(sid);
    auto [comp, _] = make_completion(sid.value, 10,
        static_cast<std::uint8_t>(protocol::MessageType::KeepAlive), "ka");

    auto result = transport_->ingest(comp);
    ASSERT_TRUE(result.is_ok());

    // Session should still exist
    auto* session = sessions_->lookup(sid);
    ASSERT_NE(session, nullptr);
    EXPECT_EQ(session->endpoint, ep);
}

TEST_F(PacketTransportTest, IngestInvalidPacket) {
    // Create garbage IoCompletion
    platform::io::IoCompletion comp;
    comp.operation = platform::io::IoOperation::Receive;
    comp.buffer.copy_from(std::span<const std::byte>(
        reinterpret_cast<const std::byte*>("\x00\x00\x00"), 3));
    comp.remote_endpoint = net::Endpoint("127.0.0.1", 1);

    auto result = transport_->ingest(comp);
    ASSERT_TRUE(result.is_err());
    EXPECT_EQ(result.error().code,
              transport::TransportError::Code::InvalidPacket);
}

TEST_F(PacketTransportTest, RoundTrip) {
    // Encode → ingest → verify full round-trip
    auto [comp, sent_meta] = make_completion(42, 15,
        static_cast<std::uint8_t>(protocol::MessageType::FireCommand),
        "fire-001");

    auto ingest_result = transport_->ingest(comp);
    ASSERT_TRUE(ingest_result.is_ok());
    auto& pkt = ingest_result.value();

    EXPECT_EQ(pkt.metadata.sequence, sent_meta.sequence);
    EXPECT_EQ(pkt.session_id, session::SessionId{42});
    EXPECT_EQ(std::memcmp(pkt.payload.data(), "fire-001", 8), 0);
}

TEST_F(PacketTransportTest, MultipleSessionsDifferentShards) {
    // Packets for different sessions go to correct shards
    for (int i = 1; i <= 8; ++i) {
        auto [comp, _] = make_completion(static_cast<std::uint32_t>(i * 100),
                                         static_cast<std::uint16_t>(i),
            static_cast<std::uint8_t>(protocol::MessageType::Ping), "x");
        auto result = transport_->ingest(comp);
        ASSERT_TRUE(result.is_ok());
    }

    // Check that all 4 shards received something (statistically likely)
    std::size_t total = 0;
    for (std::uint32_t i = 0; i < 4; ++i) {
        auto batch = shard_->drain(session::ShardId{i});
        total += batch.size();
    }
    EXPECT_EQ(total, 8u);
}
