#include <gtest/gtest.h>
#include "framework/net/ack_tracker.h"
#include "framework/net/sent_packet_tracker.h"
#include "common/base/sequence_number.h"

#include <chrono>

using namespace zephyr;
using Clock = std::chrono::steady_clock;

// ============================================================
// Existing AckTracker (received-side) — lock behavior
// ============================================================
TEST(AckTracker, FirstReceiveSetsReference) {
    net::AckTracker t;
    EXPECT_FALSE(t.has_reference());
    t.record_received(100);
    EXPECT_TRUE(t.has_reference());
    EXPECT_EQ(t.latest_received(), 100u);
    EXPECT_EQ(t.ack_bits(), 0u);
}

TEST(AckTracker, SequentialReceives) {
    net::AckTracker t;
    t.record_received(1);
    t.record_received(2);
    t.record_received(3);
    EXPECT_EQ(t.latest_received(), 3u);
    // Bits should show 2 and 1 as received before 3
    EXPECT_EQ(t.ack_bits() & 0b11, 0b11u);
}

TEST(AckTracker, DuplicateIgnored) {
    net::AckTracker t;
    t.record_received(5);
    std::uint32_t bits_before = t.ack_bits();
    t.record_received(5);  // duplicate
    EXPECT_EQ(t.latest_received(), 5u);
    EXPECT_EQ(t.ack_bits(), bits_before);
}

TEST(AckTracker, OutOfOrderOldSequence) {
    net::AckTracker t;
    t.record_received(10);
    t.record_received(9);   // older than latest
    EXPECT_EQ(t.latest_received(), 10u);
    // Bit 0 should be set (sequence 9 = latest - 1)
    EXPECT_EQ(t.ack_bits() & 0b1, 0b1u);

    t.record_received(7);   // latest - 3
    EXPECT_EQ(t.ack_bits() & 0b100, 0b100u);
}

TEST(AckTracker, Bitfield32Positions) {
    net::AckTracker t;
    t.record_received(100);
    // Record sequences 68..99 (32 positions back)
    for (int i = 1; i <= 32; ++i) {
        t.record_received(static_cast<std::uint16_t>(100 - i));
    }
    // All 32 bits should be set
    EXPECT_EQ(t.ack_bits(), 0xFFFFFFFFu);
    EXPECT_EQ(t.latest_received(), 100u);
}

TEST(AckTracker, BeyondHistoryWindow) {
    net::AckTracker t;
    t.record_received(1000);
    t.record_received(900);  // 100 back — beyond 32 window
    EXPECT_EQ(t.ack_bits(), 0u);  // too old, not tracked
}

TEST(AckTracker, WrapAround) {
    net::AckTracker t;
    t.record_received(65534);
    t.record_received(65535);
    t.record_received(0);     // wrap
    t.record_received(1);
    EXPECT_EQ(t.latest_received(), 1u);
    // Bits: 0 (seq 0), 65535 (seq 1 back), 65534 (2 back)
    EXPECT_EQ(t.ack_bits() & 0b111, 0b111u);
}

TEST(AckTracker, WrapAroundRecentComparison) {
    // Verify sequence_more_recent handles wrap
    EXPECT_TRUE(common::sequence_more_recent_u16(1, 65535));
    EXPECT_TRUE(common::sequence_more_recent_u16(0, 65535));
    EXPECT_FALSE(common::sequence_more_recent_u16(65535, 0));
}

// ============================================================
// SentPacketTracker — ACK matching for RTT
// ============================================================
TEST(SentPacketTracker, SingleAck) {
    net::SentPacketTracker st;
    auto t0 = Clock::now();
    st.record_sent(100, t0);
    EXPECT_EQ(st.tracked_count(), 1u);

    auto t1 = t0 + std::chrono::milliseconds(50);
    auto acks = st.process_acks(100, 0, t1);
    ASSERT_EQ(acks.size(), 1u);
    EXPECT_EQ(acks[0].sequence, 100u);
    EXPECT_EQ(acks[0].send_time, t0);
    EXPECT_EQ(acks[0].ack_time, t1);
    EXPECT_EQ(st.tracked_count(), 0u);
}

TEST(SentPacketTracker, AckBitsMultiple) {
    net::SentPacketTracker st;
    auto t0 = Clock::now();
    // Sent 98, 99, 100
    st.record_sent(98, t0);
    st.record_sent(99, t0 + std::chrono::milliseconds(1));
    st.record_sent(100, t0 + std::chrono::milliseconds(2));

    // Peer ACKs 100 with bits for 99, 98 (bits 0 and 1)
    std::uint32_t bits = 0b11;
    auto acks = st.process_acks(100, bits,
                                t0 + std::chrono::milliseconds(10));
    ASSERT_EQ(acks.size(), 3u);
    EXPECT_EQ(st.tracked_count(), 0u);
}

TEST(SentPacketTracker, UnackedRemains) {
    net::SentPacketTracker st;
    auto t0 = Clock::now();
    st.record_sent(50, t0);
    st.record_sent(51, t0);
    st.record_sent(52, t0);

    // ACK only 52 (with no bits)
    auto acks = st.process_acks(52, 0, t0);
    ASSERT_EQ(acks.size(), 1u);
    EXPECT_EQ(st.tracked_count(), 2u);  // 50, 51 still unacked
}

TEST(SentPacketTracker, DuplicateAckIgnored) {
    net::SentPacketTracker st;
    auto t0 = Clock::now();
    st.record_sent(10, t0);

    auto first = st.process_acks(10, 0, t0);
    ASSERT_EQ(first.size(), 1u);

    // Same ACK again — nothing to report
    auto second = st.process_acks(10, 0, t0);
    EXPECT_TRUE(second.empty());
}

TEST(SentPacketTracker, WrapAround) {
    net::SentPacketTracker st;
    auto t0 = Clock::now();
    st.record_sent(65535, t0);
    st.record_sent(0, t0 + std::chrono::milliseconds(1));

    auto acks = st.process_acks(0, 0, t0 + std::chrono::milliseconds(5));
    ASSERT_EQ(acks.size(), 1u);
    EXPECT_EQ(acks[0].sequence, 0u);
    EXPECT_EQ(st.tracked_count(), 1u);  // 65535 still unacked
}

TEST(SentPacketTracker, RingBufferReuse) {
    net::SentPacketTracker st;
    auto t0 = Clock::now();

    // Fill ring buffer (256 entries)
    for (int i = 0; i < 256; ++i) {
        st.record_sent(static_cast<std::uint16_t>(i), t0);
    }
    EXPECT_EQ(st.tracked_count(), 256u);

    // New entry reuses slot 0
    st.record_sent(256, t0);
    // seq 0 is gone (replaced by 256 % 256 = 0 slot)
    auto acks = st.process_acks(0, 0, t0);
    EXPECT_TRUE(acks.empty());
}

TEST(SentPacketTracker, Clear) {
    net::SentPacketTracker st;
    st.record_sent(1, Clock::now());
    st.record_sent(2, Clock::now());
    st.clear();
    EXPECT_EQ(st.tracked_count(), 0u);
}
