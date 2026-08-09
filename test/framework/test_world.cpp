#include <gtest/gtest.h>
#include "framework/simulation/world.h"

using namespace zephyr::simulation;

TEST(World, SpawnPlayer) {
    World world;
    auto id = world.spawn_player();
    EXPECT_NE(id, kInvalidEntityId);
    auto* entity = world.get_entity(id);
    ASSERT_NE(entity, nullptr);
    EXPECT_TRUE(entity->active);
    EXPECT_EQ(entity->health, 100);
}

TEST(World, RemoveEntity) {
    World world;
    auto id = world.spawn_player();
    world.remove_entity(id);
    EXPECT_EQ(world.get_entity(id), nullptr);
    EXPECT_EQ(world.entity_count(), 0);
}

TEST(World, ApplyInput) {
    World world;
    auto id = world.spawn_player();

    InputCommand cmd{};
    cmd.input_sequence = 1;
    cmd.move_x = 127;   // full right
    cmd.move_y = 0;
    world.apply_input(id, cmd);

    world.simulate_tick();

    auto* entity = world.get_entity(id);
    ASSERT_NE(entity, nullptr);
    EXPECT_GT(entity->velocity.x, 0.0f);  // should accelerate right
}

TEST(World, InputDedup) {
    World world;
    auto id = world.spawn_player();

    InputCommand cmd{};
    cmd.input_sequence = 5;
    cmd.move_x = 127;
    world.apply_input(id, cmd);

    // Duplicate (same sequence) should be ignored
    cmd.move_x = -127;  // opposite direction
    world.apply_input(id, cmd);

    world.simulate_tick();

    auto* entity = world.get_entity(id);
    ASSERT_NE(entity, nullptr);
    EXPECT_GT(entity->velocity.x, 0.0f);  // still moving right (first input)
}

TEST(World, DecelerationOnNoInput) {
    World world;
    auto id = world.spawn_player();

    InputCommand cmd{};
    cmd.input_sequence = 1;
    cmd.move_x = 127;
    world.apply_input(id, cmd);

    // Simulate a few ticks to build velocity
    for (int i = 0; i < 10; ++i) world.simulate_tick();

    auto* entity = world.get_entity(id);
    EXPECT_GT(entity->velocity.x, 0.0f);

    // Now simulate many ticks without input — should decelerate
    for (int i = 0; i < 60; ++i) world.simulate_tick();

    entity = world.get_entity(id);
    // Velocity should approach zero
    EXPECT_NEAR(entity->velocity.x, 0.0f, 0.01f);
}

TEST(World, MaxSpeedClamp) {
    World world;
    auto id = world.spawn_player();

    for (int i = 0; i < 120; ++i) {
        InputCommand cmd{};
        cmd.input_sequence = static_cast<std::uint16_t>(i + 1);
        cmd.move_x = 127;  // full right
        world.apply_input(id, cmd);
        world.simulate_tick();
    }

    auto* entity = world.get_entity(id);
    ASSERT_NE(entity, nullptr);
    EXPECT_LE(std::abs(entity->velocity.x), kMaxSpeed + 0.01f);
}

TEST(World, MultipleEntities) {
    World world;
    auto id1 = world.spawn_player();
    auto id2 = world.spawn_player();

    InputCommand cmd1{};
    cmd1.input_sequence = 1;
    cmd1.move_x = 127;
    world.apply_input(id1, cmd1);

    InputCommand cmd2{};
    cmd2.input_sequence = 1;
    cmd2.move_y = 127;
    world.apply_input(id2, cmd2);

    world.simulate_tick();

    auto* e1 = world.get_entity(id1);
    auto* e2 = world.get_entity(id2);
    ASSERT_NE(e1, nullptr);
    ASSERT_NE(e2, nullptr);
    EXPECT_GT(e1->velocity.x, 0.0f);
    EXPECT_GT(e2->velocity.y, 0.0f);
    EXPECT_NE(e1->position.x, e2->position.x);
}
