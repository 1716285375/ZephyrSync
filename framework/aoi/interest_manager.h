#pragma once

#include "framework/aoi/uniform_grid.h"

#include <vector>
#include <unordered_set>

namespace zephyr::aoi {

struct InterestResult {
    std::vector<EntityId> entered;
    std::vector<EntityId> stayed;
    std::vector<EntityId> left;
};

class InterestManager {
public:
    InterestManager(const UniformGrid& grid, const GridConfig& cfg)
        : grid_(&grid), config_(cfg) {}

    void update(EntityId player_id, float px, float py) {
        auto& state = player_states_[player_id];
        state.position_x = px;
        state.position_y = py;
    }

    InterestResult compute(EntityId player_id) {
        InterestResult result;
        auto it = player_states_.find(player_id);
        if (it == player_states_.end()) return result;

        auto& state = it->second;
        float px = state.position_x;
        float py = state.position_y;

        // Query nearby entities within exit radius
        std::vector<EntityId> nearby;
        grid_->query_nearby(px, py, config_.exit_radius, nearby);

        std::unordered_set<EntityId> nearby_set(nearby.begin(), nearby.end());

        // Entered: in nearby but not previously visible
        std::unordered_set<EntityId> just_entered;
        for (EntityId eid : nearby) {
            if (eid == player_id) continue;
            if (!state.visible_set.contains(eid)) {
                const auto* entry = grid_->get_entry(eid);
                if (entry) {
                    float dx = entry->position_x - px;
                    float dy = entry->position_y - py;
                    if (dx * dx + dy * dy <= config_.enter_radius * config_.enter_radius) {
                        result.entered.push_back(eid);
                        state.visible_set.insert(eid);
                        just_entered.insert(eid);
                    }
                }
            }
        }

        // Stayed + Left: previously visible (skip just-entered)
        std::vector<EntityId> to_remove;
        for (EntityId eid : state.visible_set) {
            if (eid == player_id || just_entered.contains(eid)) continue;
            if (nearby_set.contains(eid)) {
                result.stayed.push_back(eid);
            } else {
                // Still within exit radius? Check directly
                const auto* entry = grid_->get_entry(eid);
                if (entry) {
                    float dx = entry->position_x - px;
                    float dy = entry->position_y - py;
                    if (dx * dx + dy * dy <= config_.exit_radius * config_.exit_radius) {
                        result.stayed.push_back(eid);
                    } else {
                        result.left.push_back(eid);
                        to_remove.push_back(eid);
                    }
                } else {
                    result.left.push_back(eid);
                    to_remove.push_back(eid);
                }
            }
        }

        for (EntityId eid : to_remove) {
            state.visible_set.erase(eid);
        }

        return result;
    }

    void remove_player(EntityId player_id) {
        player_states_.erase(player_id);
    }

private:
    struct PlayerState {
        float position_x = 0.0f;
        float position_y = 0.0f;
        std::unordered_set<EntityId> visible_set;
    };

    const UniformGrid* grid_;
    GridConfig config_;
    std::unordered_map<EntityId, PlayerState> player_states_;
};

}  // namespace zephyr::aoi
