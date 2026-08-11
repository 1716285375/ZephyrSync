#include <gtest/gtest.h>
#include "framework/session/network_shard.h"
#include "framework/session/shard_id.h"
#include "common/base/session_id.h"

#include <thread>
#include <vector>

using namespace zephyr;

TEST(ShardId, Equality) {
    session::ShardId a{0};
    session::ShardId b{0};
    session::ShardId c{1};
    EXPECT_EQ(a, b);
    EXPECT_NE(a, c);
}

TEST(NetworkShard, ShardCount) {
    session::NetworkShard ns(4);
    EXPECT_EQ(ns.shard_count(), 4u);
}

TEST(NetworkShard, ShardForDeterministic) {
    session::NetworkShard ns(4);
    session::SessionId a{42};
    session::SessionId b{42};
    // Same session always maps to same shard
    EXPECT_EQ(ns.shard_for(a), ns.shard_for(b));
}

TEST(NetworkShard, ShardForDistribution) {
    session::NetworkShard ns(4);
    // Different sessions should spread across shards
    std::array<int, 4> counts{};
    for (std::uint32_t i = 1; i <= 100; ++i) {
        auto sid = ns.shard_for(session::SessionId{i});
        counts[sid.index]++;
    }
    // All shards should have some sessions (statistical)
    for (int c : counts) {
        EXPECT_GT(c, 10);  // at least ~25%
    }
}

TEST(NetworkShard, RouteAndDrain) {
    session::NetworkShard ns(2);

    // Create a mock IoCompletion
    platform::io::IoCompletion comp;
    comp.user_context = static_cast<std::uint64_t>(99);  // session 99
    comp.operation = platform::io::IoOperation::Receive;
    comp.bytes_transferred = 42;

    ns.route(std::move(comp));

    // Find which shard it went to
    auto target = ns.shard_for(session::SessionId{99});
    auto drained = ns.drain(target);
    ASSERT_EQ(drained.size(), 1u);
    EXPECT_EQ(drained[0].user_context, 99u);
    EXPECT_EQ(drained[0].bytes_transferred, 42u);
}

TEST(NetworkShard, DrainEmpty) {
    session::NetworkShard ns(2);
    auto result = ns.drain(session::ShardId{0});
    EXPECT_TRUE(result.empty());
}

TEST(NetworkShard, MultipleShards) {
    session::NetworkShard ns(3);

    // Route to different sessions
    for (std::uint32_t i = 1; i <= 10; ++i) {
        platform::io::IoCompletion comp;
        comp.user_context = i;
        ns.route(std::move(comp));
    }

    // Drain all shards, sum should be 10
    std::size_t total = 0;
    for (std::uint32_t i = 0; i < 3; ++i) {
        auto batch = ns.drain(session::ShardId{i});
        total += batch.size();
    }
    EXPECT_EQ(total, 10u);
    EXPECT_EQ(ns.total_pending(), 0u);
}

TEST(NetworkShard, ThreadSafety) {
    session::NetworkShard ns(4);
    constexpr int kMessages = 500;

    // Multiple producers push to shards
    auto producer = [&](int start, int count) {
        for (int i = start; i < start + count; ++i) {
            platform::io::IoCompletion comp;
            comp.user_context = static_cast<std::uint64_t>(i);
            ns.route(std::move(comp));
        }
    };

    std::thread t1(producer, 0, 125);
    std::thread t2(producer, 125, 125);
    std::thread t3(producer, 250, 125);
    std::thread t4(producer, 375, 125);
    t1.join(); t2.join(); t3.join(); t4.join();

    // Single consumer drains
    std::size_t drained = 0;
    for (int retry = 0; retry < 10 && drained < kMessages; ++retry) {
        for (std::uint32_t i = 0; i < 4; ++i) {
            auto batch = ns.drain(session::ShardId{i});
            drained += batch.size();
        }
    }
    EXPECT_EQ(drained, kMessages);
}

TEST(NetworkShard, TotalPending) {
    session::NetworkShard ns(2);
    EXPECT_EQ(ns.total_pending(), 0u);

    platform::io::IoCompletion c1, c2;
    c1.user_context = 1;
    c2.user_context = 2;
    ns.route(std::move(c1));
    ns.route(std::move(c2));

    EXPECT_EQ(ns.total_pending(), 2u);
}

TEST(NetworkShard, SessionZeroToShardZero) {
    // kInvalidSessionId (0) always maps to shard 0
    session::NetworkShard ns(8);
    EXPECT_EQ(ns.shard_for(session::kInvalidSessionId),
              session::ShardId{0});
}
