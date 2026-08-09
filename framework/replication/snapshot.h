#pragma once

#include <cstdint>
#include <vector>
#include <deque>

namespace zephyr::replication {

using EntityId = std::uint32_t;

struct SnapshotEntity {
    EntityId      entity_id     = 0;
    std::uint16_t prefab_id     = 0;
    float         position_x    = 0.0f;
    float         position_y    = 0.0f;
    float         velocity_x    = 0.0f;
    float         velocity_y    = 0.0f;
    float         rotation_deg  = 0.0f;
    std::uint16_t health        = 0;
    std::uint16_t state_flags   = 0;
};

struct Snapshot {
    std::uint16_t snapshot_id           = 0;
    std::uint16_t baseline_id           = 0xFFFF;
    std::uint32_t server_tick           = 0;
    std::uint16_t last_processed_input  = 0;
    std::vector<SnapshotEntity> entities;
};

struct SnapshotEntry {
    std::uint16_t snapshot_id = 0;
    Snapshot data;
};

struct SnapshotHistory {
    static constexpr std::size_t kMaxEntries = 64;

    void push(const Snapshot& snap) {
        if (entries_.size() >= kMaxEntries) entries_.pop_front();
        entries_.push_back({snap.snapshot_id, snap});
    }

    const Snapshot* find(std::uint16_t snapshot_id) const noexcept {
        for (auto it = entries_.rbegin(); it != entries_.rend(); ++it) {
            if (it->snapshot_id == snapshot_id) return &it->data;
        }
        return nullptr;
    }

    [[nodiscard]] bool empty() const noexcept { return entries_.empty(); }
    [[nodiscard]] std::size_t size() const noexcept { return entries_.size(); }
    [[nodiscard]] const Snapshot& back() const noexcept { return entries_.back().data; }

private:
    std::deque<SnapshotEntry> entries_;
};

// Per-entity delta flags
constexpr std::uint8_t kDeltaRemove = 1 << 0;
constexpr std::uint8_t kDeltaSpawn  = 1 << 1;

}  // namespace zephyr::replication
