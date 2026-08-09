#pragma once

#include "framework/aoi/grid_types.h"

#include <vector>
#include <unordered_map>
#include <unordered_set>

namespace zephyr::aoi {

class UniformGrid {
public:
    explicit UniformGrid(const GridConfig& cfg = {}) : config_(cfg) {}

    void update_entity(EntityId id, float x, float y) {
        auto new_cell = cell_from_position(x, y, config_.cell_size);
        auto it = entity_cells_.find(id);

        if (it != entity_cells_.end()) {
            if (it->second.cell == new_cell) {
                it->second.position_x = x;
                it->second.position_y = y;
                return;
            }
            remove_from_cell(id, it->second.cell);
        }

        SpatialEntry entry{};
        entry.entity_id = id;
        entry.cell = new_cell;
        entry.position_x = x;
        entry.position_y = y;

        entity_cells_[id] = entry;
        cells_[new_cell].push_back(id);
    }

    void remove_entity(EntityId id) {
        auto it = entity_cells_.find(id);
        if (it == entity_cells_.end()) return;
        remove_from_cell(id, it->second.cell);
        entity_cells_.erase(it);
    }

    // Query entities within a radius using 3x3 cell lookup
    void query_nearby(float x, float y, float radius,
                      std::vector<EntityId>& out) const {
        out.clear();
        auto center = cell_from_position(x, y, config_.cell_size);
        float r2 = radius * radius;

        for (std::int32_t dx = -1; dx <= 1; ++dx) {
            for (std::int32_t dy = -1; dy <= 1; ++dy) {
                CellCoord cell{center.x + dx, center.y + dy};
                auto it = cells_.find(cell);
                if (it == cells_.end()) continue;

                for (EntityId eid : it->second) {
                    auto eit = entity_cells_.find(eid);
                    if (eit == entity_cells_.end()) continue;

                    float dxf = eit->second.position_x - x;
                    float dyf = eit->second.position_y - y;
                    if (dxf * dxf + dyf * dyf <= r2) {
                        out.push_back(eid);
                    }
                }
            }
        }
    }

    [[nodiscard]] const SpatialEntry* get_entry(EntityId id) const noexcept {
        auto it = entity_cells_.find(id);
        return it != entity_cells_.end() ? &it->second : nullptr;
    }

    [[nodiscard]] std::size_t entity_count() const noexcept { return entity_cells_.size(); }

private:
    void remove_from_cell(EntityId id, CellCoord cell) {
        auto it = cells_.find(cell);
        if (it == cells_.end()) return;
        auto& vec = it->second;
        vec.erase(std::remove(vec.begin(), vec.end(), id), vec.end());
        if (vec.empty()) cells_.erase(it);
    }

    GridConfig config_;
    std::unordered_map<EntityId, SpatialEntry> entity_cells_;
    std::unordered_map<CellCoord, std::vector<EntityId>> cells_;
};

}  // namespace zephyr::aoi
