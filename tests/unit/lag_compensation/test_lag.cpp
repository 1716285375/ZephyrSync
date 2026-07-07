#include <gtest/gtest.h>
#include "zephyr/lag_compensation/history_buffer.hpp"
#include "zephyr/lag_compensation/hit_detection.hpp"
#include "zephyr/lag_compensation/tick_mapper.hpp"

using namespace zephyr::lag_compensation;

TEST(HistoryBuffer, PushAndFind) {
    HistoryBuffer<32> buffer;
    HistoricalState s{};
    s.server_tick = 100;
    s.active = true;
    buffer.push(s);

    const auto* found = buffer.find(100);
    ASSERT_NE(found, nullptr);
    EXPECT_EQ(found->server_tick, 100);
}

TEST(HistoryBuffer, NotFound) {
    HistoryBuffer<32> buffer;
    EXPECT_EQ(buffer.find(50), nullptr);
}

TEST(HistoryBuffer, WrapAround) {
    HistoryBuffer<4> buffer;
    for (std::uint32_t i = 0; i < 10; ++i) {
        HistoricalState s{};
        s.server_tick = i;
        s.active = true;
        buffer.push(s);
    }
    EXPECT_EQ(buffer.size(), 4);
    EXPECT_EQ(buffer.find(0), nullptr);       // overwritten
    EXPECT_NE(buffer.find(9), nullptr);       // still present
}

TEST(HitDetection, DirectHit) {
    HistoryBuffer<32> history;
    HistoricalState target{};
    target.server_tick = 50;
    target.position_x = 10.0f;
    target.position_y = 0.0f;
    target.hit_radius = 0.45f;
    target.active = true;
    history.push(target);

    FireCommand cmd{};
    cmd.aim_angle = 0;  // aiming right (0 degrees = east)

    auto result = detect_hit(cmd, 50, 0.0f, 0.0f, history);
    EXPECT_TRUE(result.hit);
    EXPECT_NEAR(result.hit_distance, 10.0f, 0.5f);
}

TEST(HitDetection, Miss) {
    HistoryBuffer<32> history;
    HistoricalState target{};
    target.server_tick = 50;
    target.position_x = 0.0f;
    target.position_y = 10.0f;
    target.hit_radius = 0.45f;
    target.active = true;
    history.push(target);

    FireCommand cmd{};
    cmd.aim_angle = 0;  // aiming east, target is north

    auto result = detect_hit(cmd, 50, 0.0f, 0.0f, history);
    EXPECT_FALSE(result.hit);
}

TEST(TickMapper, BasicEstimation) {
    TickMapper mapper;
    // Client tick 100 arrived at server tick 105, RTT=100ms
    mapper.update_from_rtt(100, 105, 100.0f);
    // Half RTT = 50ms ≈ 3 ticks. Arrival at 105, so generated at ~102.
    // But 100ms / 16.67ms = 6 ticks. 105 - 6 = 99.
    auto estimated = mapper.estimate_server_tick(100);
    EXPECT_EQ(estimated, 99);
}
