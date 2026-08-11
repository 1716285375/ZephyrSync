#include <gtest/gtest.h>
#include "framework/session/session_manager.h"
#include "framework/session/network_shard.h"

using namespace zephyr;

class SessionManagerTest : public ::testing::Test {
protected:
    session::SessionManager mgr_{4};  // 4 shards
};

TEST_F(SessionManagerTest, CreateSession) {
    session::SessionId id;
    net::Endpoint ep("127.0.0.1", 9000);
    auto err = mgr_.create_session(ep, session::ShardId{2}, id);
    EXPECT_EQ(err.code, transport::TransportError::Code::None);
    EXPECT_NE(id, session::kInvalidSessionId);
    EXPECT_GT(id.value, 0u);
    EXPECT_EQ(mgr_.count(), 1u);
    EXPECT_EQ(mgr_.count_on_shard(session::ShardId{2}), 1u);
    EXPECT_EQ(mgr_.count_on_shard(session::ShardId{0}), 0u);
}

TEST_F(SessionManagerTest, Lookup) {
    session::SessionId id;
    mgr_.create_session(net::Endpoint("10.0.0.1", 8000),
                        session::ShardId{0}, id);

    auto* s = mgr_.lookup(id);
    ASSERT_NE(s, nullptr);
    EXPECT_EQ(s->id, id);
    EXPECT_EQ(s->endpoint, net::Endpoint("10.0.0.1", 8000));
    EXPECT_EQ(s->shard, session::ShardId{0});
    EXPECT_EQ(s->state, session::ConnectionState::Connecting);
    EXPECT_GT(s->created_at.time_since_epoch().count(), 0);
}

TEST_F(SessionManagerTest, LookupNotFound) {
    auto* s = mgr_.lookup(session::SessionId{99999});
    EXPECT_EQ(s, nullptr);
}

TEST_F(SessionManagerTest, RemoveSession) {
    session::SessionId id;
    mgr_.create_session(net::Endpoint("127.0.0.1", 1),
                        session::ShardId{1}, id);
    EXPECT_EQ(mgr_.count(), 1u);
    EXPECT_EQ(mgr_.count_on_shard(session::ShardId{1}), 1u);

    bool removed = mgr_.remove_session(id);
    EXPECT_TRUE(removed);
    EXPECT_EQ(mgr_.count(), 0u);
    EXPECT_EQ(mgr_.count_on_shard(session::ShardId{1}), 0u);
    EXPECT_EQ(mgr_.lookup(id), nullptr);
}

TEST_F(SessionManagerTest, RemoveNotFound) {
    bool removed = mgr_.remove_session(session::SessionId{42});
    EXPECT_FALSE(removed);
}

TEST_F(SessionManagerTest, MultipleSessions) {
    for (int i = 0; i < 100; ++i) {
        session::SessionId id;
        auto shard = session::ShardId{static_cast<std::uint32_t>(i % 4)};
        mgr_.create_session(net::Endpoint("127.0.0.1",
                                          static_cast<std::uint16_t>(9000 + i)),
                            shard, id);
    }
    EXPECT_EQ(mgr_.count(), 100u);
    // Should be roughly balanced across shards
    for (std::uint32_t i = 0; i < 4; ++i) {
        EXPECT_GT(mgr_.count_on_shard(session::ShardId{i}), 15u);
    }
}

TEST_F(SessionManagerTest, ForEachOnShard) {
    for (int i = 0; i < 20; ++i) {
        session::SessionId id;
        mgr_.create_session(net::Endpoint("127.0.0.1",
                                          static_cast<std::uint16_t>(i)),
                            session::ShardId{0}, id);
    }

    int count = 0;
    mgr_.for_each_on_shard(session::ShardId{0},
                           [&](session::Session&) { count++; });
    EXPECT_EQ(count, 20);

    // Shard 1 should be empty
    count = 0;
    mgr_.for_each_on_shard(session::ShardId{1},
                           [&](session::Session&) { count++; });
    EXPECT_EQ(count, 0);
}

TEST_F(SessionManagerTest, IdsAreUnique) {
    std::vector<session::SessionId> ids;
    for (int i = 0; i < 50; ++i) {
        session::SessionId id;
        mgr_.create_session(net::Endpoint("127.0.0.1", 9000),
                            session::ShardId{0}, id);
        ids.push_back(id);
    }
    // Verify no duplicates
    std::sort(ids.begin(), ids.end(),
              [](auto a, auto b) { return a.value < b.value; });
    for (size_t i = 1; i < ids.size(); ++i) {
        EXPECT_NE(ids[i].value, ids[i - 1].value);
    }
}

TEST_F(SessionManagerTest, SessionFieldsAfterCreate) {
    session::SessionId id;
    net::Endpoint ep("192.168.1.1", 5000);
    mgr_.create_session(ep, session::ShardId{3}, id);

    auto* s = mgr_.lookup(id);
    ASSERT_NE(s, nullptr);
    EXPECT_EQ(s->state, session::ConnectionState::Connecting);
    // last_receive should be epoch (never received)
    EXPECT_EQ(s->last_receive_at.time_since_epoch().count(), 0);
    EXPECT_EQ(s->last_send_at.time_since_epoch().count(), 0);
    EXPECT_FALSE(s->to_string().empty());
}
