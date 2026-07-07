#include <gtest/gtest.h>
#include "zephyr/base/sequence_number.hpp"

using namespace zephyr::base;

TEST(SequenceNumber, NormalComparison) {
    EXPECT_TRUE(sequence_more_recent_u16(10, 5));
    EXPECT_FALSE(sequence_more_recent_u16(5, 10));
    EXPECT_FALSE(sequence_more_recent_u16(5, 5));
}

TEST(SequenceNumber, WrapAround) {
    // 65535 wraps to 0, 0 is more recent than 65535
    EXPECT_TRUE(sequence_more_recent_u16(0, 65535));
    // 1 is more recent than 65535
    EXPECT_TRUE(sequence_more_recent_u16(1, 65535));
    // 65535 is NOT more recent than 0
    EXPECT_FALSE(sequence_more_recent_u16(65535, 0));
}

TEST(SequenceNumber, HalfRangeBoundary) {
    // Exactly half range (32768) apart — neither is "more recent"
    EXPECT_FALSE(sequence_more_recent_u16(32768, 0));
    EXPECT_FALSE(sequence_more_recent_u16(0, 32768));
    // 32769 is 1 ahead of 32768 → more recent
    EXPECT_TRUE(sequence_more_recent_u16(32769, 32768));
    // 32768 is 65535 behind 32769 → not more recent
    EXPECT_FALSE(sequence_more_recent_u16(32768, 32769));
}

TEST(SequenceNumber, GenericUnsigned) {
    EXPECT_TRUE(sequence_more_recent<std::uint16_t>(10, 5));
    EXPECT_FALSE(sequence_more_recent<std::uint16_t>(5, 10));
    EXPECT_TRUE(sequence_more_recent<std::uint32_t>(100, 50));
    EXPECT_FALSE(sequence_more_recent<std::uint32_t>(50, 100));
}
