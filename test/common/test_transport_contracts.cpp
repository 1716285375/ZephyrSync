#include <gtest/gtest.h>
#include "common/base/session_id.h"
#include "common/base/transport_error.h"
#include "framework/net/packet_metadata.h"

#include <unordered_map>
#include <unordered_set>

using namespace zephyr;

// ============================================================
// SessionId
// ============================================================
TEST(SessionId, InvalidIsZero) {
    EXPECT_EQ(session::kInvalidSessionId.value, 0u);
    EXPECT_FALSE(static_cast<bool>(session::kInvalidSessionId));
}

TEST(SessionId, ValidIsNonZero) {
    session::SessionId id{42};
    EXPECT_EQ(id.value, 42u);
    EXPECT_TRUE(static_cast<bool>(id));
}

TEST(SessionId, Equality) {
    session::SessionId a{1};
    session::SessionId b{1};
    session::SessionId c{2};
    EXPECT_EQ(a, b);
    EXPECT_NE(a, c);
    EXPECT_NE(a, session::kInvalidSessionId);
}

TEST(SessionId, Hashable) {
    std::unordered_set<session::SessionId> set;
    set.insert(session::SessionId{1});
    set.insert(session::SessionId{2});
    EXPECT_EQ(set.size(), 2u);
    EXPECT_TRUE(set.contains(session::SessionId{1}));
}

TEST(SessionId, MapKey) {
    std::unordered_map<session::SessionId, std::string> map;
    map[session::SessionId{100}] = "test";
    EXPECT_EQ(map.at(session::SessionId{100}), "test");
}

// ============================================================
// TransportError
// ============================================================
TEST(TransportError, DefaultIsNone) {
    transport::TransportError err;
    EXPECT_EQ(err.code, transport::TransportError::Code::None);
}

TEST(TransportError, DistinctCodes) {
    using C = transport::TransportError::Code;
    EXPECT_NE(static_cast<int>(C::None), static_cast<int>(C::UnknownSession));
    EXPECT_NE(static_cast<int>(C::InvalidPacket), static_cast<int>(C::BufferFull));
}

// ============================================================
// Packet / PacketMetadata
// ============================================================
TEST(PacketMetadata, DefaultZero) {
    net::PacketMetadata meta;
    EXPECT_EQ(meta.sequence, 0u);
    EXPECT_EQ(meta.ack_sequence, 0u);
    EXPECT_EQ(meta.ack_bits, 0u);
    EXPECT_EQ(meta.sender_tick, 0u);
    EXPECT_EQ(meta.payload_length, 0u);
}

TEST(Packet, ReferencesAreNonOwning) {
    std::array<std::byte, 64> buf{};
    net::Endpoint ep("127.0.0.1", 9000);

    net::Packet pkt;
    pkt.metadata.sequence = 42;
    pkt.payload = std::span<const std::byte>(buf.data(), 10);
    pkt.remote = ep;
    pkt.session_id = session::SessionId{5};

    EXPECT_EQ(pkt.metadata.sequence, 42u);
    EXPECT_EQ(pkt.payload.size(), 10u);
    EXPECT_EQ(pkt.payload.data(), buf.data());  // same pointer
    EXPECT_EQ(pkt.remote, ep);
    EXPECT_EQ(pkt.session_id.value, 5u);
}

// ============================================================
// Cross-header compatibility
// ============================================================
TEST(Contracts, SessionIdInPacket) {
    // Verify Packet can hold a SessionId from common/base/
    net::Packet pkt;
    pkt.session_id = session::SessionId{99};
    EXPECT_EQ(pkt.session_id.value, 99u);
}
