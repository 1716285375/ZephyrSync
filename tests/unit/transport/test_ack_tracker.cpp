#include <gtest/gtest.h>
#include "zephyr/transport/ack_tracker.hpp"

using namespace zephyr::transport;

TEST(AckTracker, InitialState) {
    AckTracker tracker;
    EXPECT_FALSE(tracker.has_reference());
    EXPECT_EQ(tracker.ack_bits(), 0);
}

TEST(AckTracker, SequentialPackets) {
    AckTracker tracker;
    tracker.record_received(0);
    EXPECT_EQ(tracker.latest_received(), 0);
    EXPECT_EQ(tracker.ack_bits(), 0);

    tracker.record_received(1);
    EXPECT_EQ(tracker.latest_received(), 1);
    // Should track that packet 0 was received before packet 1
}

TEST(AckTracker, OutOfOrderPackets) {
    AckTracker tracker;
    tracker.record_received(5);
    tracker.record_received(3);  // older, bit set
    EXPECT_EQ(tracker.latest_received(), 5);
    EXPECT_NE(tracker.ack_bits() & (1 << 1), 0u);  // offset 5-3=2, bit index 1
}

TEST(AckTracker, WrapAround) {
    AckTracker tracker;
    tracker.record_received(65534);
    tracker.record_received(65535);
    tracker.record_received(0);    // wraps, now latest
    EXPECT_EQ(tracker.latest_received(), 0);
}

TEST(AckTracker, LargeGap) {
    AckTracker tracker;
    tracker.record_received(0);
    tracker.record_received(100);  // gap > 32
    EXPECT_EQ(tracker.latest_received(), 100);
    EXPECT_EQ(tracker.ack_bits(), 0);  // bits cleared due to large gap
}
