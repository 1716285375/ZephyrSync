#include <gtest/gtest.h>
#include "zephyr/replication/snapshot.hpp"
#include "zephyr/replication/snapshot_codec.hpp"
#include "zephyr/protocol/byte_writer.hpp"
#include "zephyr/protocol/byte_reader.hpp"

#include <array>

using namespace zephyr;

TEST(SnapshotCodec, RoundTripSingleEntity) {
    replication::Snapshot sent{};
    sent.snapshot_id = 42;
    sent.baseline_id = 0xFFFF;
    sent.server_tick = 100;
    sent.last_processed_input = 7;

    replication::SnapshotEntity e{};
    e.entity_id = 1;
    e.prefab_id = 10;
    e.position_x = 3.125f;
    e.position_y = -2.71875f;
    e.velocity_x = 1.0f;
    e.velocity_y = 0.5f;
    e.rotation_deg = 45.0f;
    e.health = 100;
    sent.entities.push_back(e);

    std::array<std::byte, 256> buf{};
    protocol::ByteWriter writer(buf);
    ASSERT_TRUE(replication::encode_snapshot_full(sent, writer));

    protocol::ByteReader reader(writer.data());
    replication::Snapshot recv{};
    ASSERT_TRUE(replication::decode_snapshot_full(reader, recv));

    EXPECT_EQ(recv.snapshot_id, sent.snapshot_id);
    EXPECT_EQ(recv.baseline_id, sent.baseline_id);
    EXPECT_EQ(recv.server_tick, sent.server_tick);
    EXPECT_EQ(recv.last_processed_input, sent.last_processed_input);
    ASSERT_EQ(recv.entities.size(), 1);
    EXPECT_EQ(recv.entities[0].entity_id, e.entity_id);
    EXPECT_FLOAT_EQ(recv.entities[0].position_x, e.position_x);
    EXPECT_FLOAT_EQ(recv.entities[0].position_y, e.position_y);
    EXPECT_FLOAT_EQ(recv.entities[0].velocity_x, e.velocity_x);
    EXPECT_FLOAT_EQ(recv.entities[0].velocity_y, e.velocity_y);
    EXPECT_FLOAT_EQ(recv.entities[0].rotation_deg, e.rotation_deg);
    EXPECT_EQ(recv.entities[0].health, e.health);
}

TEST(SnapshotCodec, RoundTripMultipleEntities) {
    replication::Snapshot sent{};
    sent.snapshot_id = 1;
    sent.baseline_id = 0xFFFF;
    sent.server_tick = 200;

    for (std::uint32_t i = 1; i <= 5; ++i) {
        replication::SnapshotEntity e{};
        e.entity_id = i;
        e.position_x = static_cast<float>(i);
        e.position_y = static_cast<float>(i * 2);
        sent.entities.push_back(e);
    }

    std::array<std::byte, 512> buf{};
    protocol::ByteWriter writer(buf);
    ASSERT_TRUE(replication::encode_snapshot_full(sent, writer));

    protocol::ByteReader reader(writer.data());
    replication::Snapshot recv{};
    ASSERT_TRUE(replication::decode_snapshot_full(reader, recv));

    ASSERT_EQ(recv.entities.size(), 5);
    for (std::size_t i = 0; i < 5; ++i) {
        EXPECT_EQ(recv.entities[i].entity_id, sent.entities[i].entity_id);
        EXPECT_FLOAT_EQ(recv.entities[i].position_x, sent.entities[i].position_x);
    }
}

TEST(SnapshotCodec, EmptySnapshot) {
    replication::Snapshot sent{};
    sent.snapshot_id = 0;
    sent.baseline_id = 0xFFFF;
    sent.server_tick = 0;

    std::array<std::byte, 64> buf{};
    protocol::ByteWriter writer(buf);
    ASSERT_TRUE(replication::encode_snapshot_full(sent, writer));

    protocol::ByteReader reader(writer.data());
    replication::Snapshot recv{};
    ASSERT_TRUE(replication::decode_snapshot_full(reader, recv));

    EXPECT_EQ(recv.entities.size(), 0);
}

TEST(SnapshotCodec, BufferTooSmall) {
    replication::Snapshot sent{};
    sent.entities.push_back({});

    std::array<std::byte, 8> buf{};
    protocol::ByteWriter writer(buf);
    EXPECT_FALSE(replication::encode_snapshot_full(sent, writer));
}
