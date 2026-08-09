#include <gtest/gtest.h>
#include "framework/aoi/uniform_grid.h"
#include "framework/aoi/interest_manager.h"
#include "framework/aoi/bandwidth_budget.h"

#include <vector>

using namespace zephyr::aoi;

TEST(UniformGrid, AddAndQuery) {
    UniformGrid grid;
    grid.update_entity(1, 5.0f, 5.0f);
    grid.update_entity(2, 15.0f, 5.0f);   // same cell if cell_size=10
    grid.update_entity(3, 50.0f, 50.0f);  // different cell

    std::vector<EntityId> nearby;
    grid.query_nearby(5.0f, 5.0f, 15.0f, nearby);

    EXPECT_GE(nearby.size(), 1);  // should find entity 1 and 2
    bool found1 = false, found2 = false;
    for (auto eid : nearby) {
        if (eid == 1) found1 = true;
        if (eid == 2) found2 = true;
    }
    EXPECT_TRUE(found1);
    EXPECT_TRUE(found2);
}

TEST(UniformGrid, QueryOutOfRange) {
    UniformGrid grid;
    grid.update_entity(1, 0.0f, 0.0f);
    grid.update_entity(2, 100.0f, 100.0f);

    std::vector<EntityId> nearby;
    grid.query_nearby(0.0f, 0.0f, 5.0f, nearby);

    EXPECT_GE(nearby.size(), 1);
    // Should not find entity 2 (100m away)
    for (auto eid : nearby) {
        EXPECT_NE(eid, 2);
    }
}

TEST(UniformGrid, MoveBetweenCells) {
    UniformGrid grid;
    grid.update_entity(1, 5.0f, 5.0f);

    auto* entry = grid.get_entry(1);
    ASSERT_NE(entry, nullptr);
    auto old_cell = entry->cell;

    // Move to far cell
    grid.update_entity(1, 50.0f, 50.0f);
    entry = grid.get_entry(1);
    ASSERT_NE(entry, nullptr);
    EXPECT_NE(entry->cell, old_cell);

    // Should be findable at new position
    std::vector<EntityId> nearby;
    grid.query_nearby(50.0f, 50.0f, 5.0f, nearby);
    EXPECT_GE(nearby.size(), 1);
}

TEST(UniformGrid, Remove) {
    UniformGrid grid;
    grid.update_entity(1, 5.0f, 5.0f);
    grid.remove_entity(1);

    EXPECT_EQ(grid.get_entry(1), nullptr);

    std::vector<EntityId> nearby;
    grid.query_nearby(5.0f, 5.0f, 5.0f, nearby);
    EXPECT_EQ(nearby.size(), 0);
}

TEST(InterestManager, EnterAndStay) {
    GridConfig cfg;
    UniformGrid grid(cfg);
    InterestManager mgr(grid, cfg);

    grid.update_entity(1, 0.0f, 0.0f);
    grid.update_entity(2, 5.0f, 0.0f);  // within enter_radius (20m)

    mgr.update(1, 0.0f, 0.0f);

    auto result = mgr.compute(1);
    EXPECT_EQ(result.stayed.size(), 0);  // nothing was visible before
    EXPECT_GE(result.entered.size(), 1);  // entity 2 enters

    // Second call: entity 2 should stay
    mgr.update(1, 0.0f, 0.0f);
    result = mgr.compute(1);
    EXPECT_GE(result.stayed.size(), 1);
    EXPECT_EQ(result.entered.size(), 0);
}

TEST(InterestManager, LeaveBeyondExitRadius) {
    GridConfig cfg;
    UniformGrid grid(cfg);
    InterestManager mgr(grid, cfg);

    grid.update_entity(1, 0.0f, 0.0f);
    grid.update_entity(2, 10.0f, 0.0f);

    mgr.update(1, 0.0f, 0.0f);
    mgr.compute(1);  // entity 2 enters

    // Move entity 2 far away (beyond exit_radius=24)
    grid.update_entity(2, 100.0f, 100.0f);
    mgr.update(1, 0.0f, 0.0f);

    auto result = mgr.compute(1);
    EXPECT_GE(result.left.size(), 1);  // entity 2 leaves
}

TEST(BandwidthBudget, SpendWithinBudget) {
    BandwidthBudget budget(1024);  // 1 KB/s
    EXPECT_TRUE(budget.try_spend(512));
    EXPECT_TRUE(budget.try_spend(512));
    EXPECT_FALSE(budget.try_spend(1));  // exhausted
}

TEST(BandwidthBudget, Reset) {
    BandwidthBudget budget(1024);
    EXPECT_TRUE(budget.try_spend(1024));
    EXPECT_FALSE(budget.try_spend(1));
    budget.reset();
    EXPECT_TRUE(budget.try_spend(1024));
}
