#pragma once

#include "zephyr/replication/snapshot.hpp"
#include "zephyr/replication/quantization.hpp"
#include "zephyr/protocol/byte_writer.hpp"
#include "zephyr/protocol/byte_reader.hpp"

#include <unordered_set>

namespace zephyr::replication {

// ============================================================
// Full snapshot encode/decode
// ============================================================
inline bool encode_snapshot_full(const Snapshot& snap, protocol::ByteWriter& writer) {
    if (!writer.write_u16(snap.snapshot_id)) return false;
    if (!writer.write_u16(snap.baseline_id)) return false;
    if (!writer.write_u32(snap.server_tick)) return false;
    if (!writer.write_u16(snap.last_processed_input)) return false;

    auto count = static_cast<std::uint16_t>(snap.entities.size());
    if (!writer.write_u16(count)) return false;

    for (const auto& e : snap.entities) {
        if (!writer.write_u32(e.entity_id)) return false;
        if (!writer.write_u16(e.prefab_id)) return false;
        if (!writer.write_u16(quantize_position(e.position_x))) return false;
        if (!writer.write_u16(quantize_position(e.position_y))) return false;
        if (!writer.write_u16(quantize_velocity(e.velocity_x))) return false;
        if (!writer.write_u16(quantize_velocity(e.velocity_y))) return false;
        if (!writer.write_u16(quantize_rotation(e.rotation_deg))) return false;
        if (!writer.write_u16(e.health)) return false;
        if (!writer.write_u16(e.state_flags)) return false;
    }
    return true;
}

inline bool decode_snapshot_full(protocol::ByteReader& reader, Snapshot& snap) {
    if (!reader.read_u16(snap.snapshot_id)) return false;
    if (!reader.read_u16(snap.baseline_id)) return false;
    if (!reader.read_u32(snap.server_tick)) return false;
    if (!reader.read_u16(snap.last_processed_input)) return false;

    std::uint16_t count = 0;
    if (!reader.read_u16(count)) return false;

    snap.entities.resize(count);
    for (auto& e : snap.entities) {
        std::int16_t qx = 0, qy = 0, qvx = 0, qvy = 0;
        std::uint16_t qrot = 0;
        if (!reader.read_u32(e.entity_id)) return false;
        if (!reader.read_u16(e.prefab_id)) return false;
        if (!reader.read_u16(*reinterpret_cast<std::uint16_t*>(&qx))) return false;
        if (!reader.read_u16(*reinterpret_cast<std::uint16_t*>(&qy))) return false;
        if (!reader.read_u16(*reinterpret_cast<std::uint16_t*>(&qvx))) return false;
        if (!reader.read_u16(*reinterpret_cast<std::uint16_t*>(&qvy))) return false;
        if (!reader.read_u16(qrot)) return false;
        if (!reader.read_u16(e.health)) return false;
        if (!reader.read_u16(e.state_flags)) return false;
        e.position_x = dequantize_position(qx);
        e.position_y = dequantize_position(qy);
        e.velocity_x = dequantize_velocity(qvx);
        e.velocity_y = dequantize_velocity(qvy);
        e.rotation_deg = dequantize_rotation(qrot);
    }
    return true;
}

// ============================================================
// Delta snapshot encode
// ============================================================
inline bool encode_snapshot_delta(const Snapshot& current, const Snapshot& baseline,
                                  protocol::ByteWriter& writer) {
    if (!writer.write_u16(current.snapshot_id)) return false;
    if (!writer.write_u16(baseline.snapshot_id)) return false;  // baseline_id
    if (!writer.write_u32(current.server_tick)) return false;
    if (!writer.write_u16(current.last_processed_input)) return false;

    // Build index of baseline entities
    std::unordered_set<EntityId> baseline_ids;
    for (const auto& e : baseline.entities) baseline_ids.insert(e.entity_id);

    // Count entries: 1 per current entity + removes from baseline
    std::uint16_t entry_count = static_cast<std::uint16_t>(current.entities.size());
    for (const auto& be : baseline.entities) {
        bool found = false;
        for (const auto& ce : current.entities) {
            if (ce.entity_id == be.entity_id) { found = true; break; }
        }
        if (!found) ++entry_count;
    }
    for (const auto& e : baseline.entities) {
        bool found = false;
        for (const auto& ce : current.entities) {
            if (ce.entity_id == e.entity_id) { found = true; break; }
        }
        if (!found) entry_count++;  // remove
    }
    if (!writer.write_u16(entry_count)) return false;

    // Write spawns and updates
    for (const auto& e : current.entities) {
        bool in_baseline = baseline_ids.contains(e.entity_id);
        const SnapshotEntity* base_e = nullptr;
        if (in_baseline) {
            for (const auto& be : baseline.entities) {
                if (be.entity_id == e.entity_id) { base_e = &be; break; }
            }
        }

        if (!writer.write_u32(e.entity_id)) return false;

        if (!in_baseline || !base_e) {
            // Spawn: full entity
            if (!writer.write_u8(kDeltaSpawn)) return false;
            if (!writer.write_u16(e.prefab_id)) return false;
            if (!writer.write_u16(quantize_position(e.position_x))) return false;
            if (!writer.write_u16(quantize_position(e.position_y))) return false;
            if (!writer.write_u16(quantize_velocity(e.velocity_x))) return false;
            if (!writer.write_u16(quantize_velocity(e.velocity_y))) return false;
            if (!writer.write_u16(quantize_rotation(e.rotation_deg))) return false;
            if (!writer.write_u16(e.health)) return false;
            if (!writer.write_u16(e.state_flags)) return false;
        } else {
            // Update: delta with changed mask
            std::uint8_t mask = compute_changed_mask(
                e.position_x, e.position_y, e.velocity_x, e.velocity_y,
                e.rotation_deg, e.health, e.state_flags,
                base_e->position_x, base_e->position_y, base_e->velocity_x, base_e->velocity_y,
                base_e->rotation_deg, base_e->health, base_e->state_flags);

            if (!writer.write_u8(0)) return false;  // flags = update
            if (!writer.write_u8(mask)) return false;

            if (mask & static_cast<std::uint8_t>(EntityChangedMask::kPositionX))
                if (!writer.write_u16(quantize_position(e.position_x))) return false;
            if (mask & static_cast<std::uint8_t>(EntityChangedMask::kPositionY))
                if (!writer.write_u16(quantize_position(e.position_y))) return false;
            if (mask & static_cast<std::uint8_t>(EntityChangedMask::kVelocityX))
                if (!writer.write_u16(quantize_velocity(e.velocity_x))) return false;
            if (mask & static_cast<std::uint8_t>(EntityChangedMask::kVelocityY))
                if (!writer.write_u16(quantize_velocity(e.velocity_y))) return false;
            if (mask & static_cast<std::uint8_t>(EntityChangedMask::kRotation))
                if (!writer.write_u16(quantize_rotation(e.rotation_deg))) return false;
            if (mask & static_cast<std::uint8_t>(EntityChangedMask::kHealth))
                if (!writer.write_u16(e.health)) return false;
            if (mask & static_cast<std::uint8_t>(EntityChangedMask::kStateFlags))
                if (!writer.write_u16(e.state_flags)) return false;
        }
    }

    // Write removes
    for (const auto& be : baseline.entities) {
        bool still_present = false;
        for (const auto& ce : current.entities) {
            if (ce.entity_id == be.entity_id) { still_present = true; break; }
        }
        if (!still_present) {
            if (!writer.write_u32(be.entity_id)) return false;
            if (!writer.write_u8(kDeltaRemove)) return false;
        }
    }

    return true;
}

// ============================================================
// Delta snapshot decode → reconstruct full Snapshot
// ============================================================
inline bool decode_snapshot_delta(protocol::ByteReader& reader, Snapshot& snap,
                                  const Snapshot& baseline) {
    if (!reader.read_u16(snap.snapshot_id)) return false;
    if (!reader.read_u16(snap.baseline_id)) return false;
    if (!reader.read_u32(snap.server_tick)) return false;
    if (!reader.read_u16(snap.last_processed_input)) return false;

    std::uint16_t entry_count = 0;
    if (!reader.read_u16(entry_count)) return false;

    // Start from baseline copy for removes
    snap.entities = baseline.entities;

    for (std::uint16_t i = 0; i < entry_count; ++i) {
        EntityId eid = 0;
        std::uint8_t flags = 0;
        if (!reader.read_u32(eid)) return false;
        if (!reader.read_u8(flags)) return false;

        if (flags & kDeltaRemove) {
            std::erase_if(snap.entities, [eid](const SnapshotEntity& e) {
                return e.entity_id == eid;
            });
        } else if (flags & kDeltaSpawn) {
            SnapshotEntity e{};
            e.entity_id = eid;
            std::int16_t qx=0, qy=0, qvx=0, qvy=0;
            std::uint16_t qrot=0;
            if (!reader.read_u16(e.prefab_id)) return false;
            if (!reader.read_u16(*reinterpret_cast<std::uint16_t*>(&qx))) return false;
            if (!reader.read_u16(*reinterpret_cast<std::uint16_t*>(&qy))) return false;
            if (!reader.read_u16(*reinterpret_cast<std::uint16_t*>(&qvx))) return false;
            if (!reader.read_u16(*reinterpret_cast<std::uint16_t*>(&qvy))) return false;
            if (!reader.read_u16(qrot)) return false;
            if (!reader.read_u16(e.health)) return false;
            if (!reader.read_u16(e.state_flags)) return false;
            e.position_x = dequantize_position(qx);
            e.position_y = dequantize_position(qy);
            e.velocity_x = dequantize_velocity(qvx);
            e.velocity_y = dequantize_velocity(qvy);
            e.rotation_deg = dequantize_rotation(qrot);
            snap.entities.push_back(e);
        } else {
            // Update: apply changed fields on top of baseline entity
            std::uint8_t mask = 0;
            if (!reader.read_u8(mask)) return false;

            auto it = std::find_if(snap.entities.begin(), snap.entities.end(),
                [eid](const SnapshotEntity& e) { return e.entity_id == eid; });
            if (it == snap.entities.end()) return false;

            std::int16_t q=0;
            std::uint16_t u=0;
            if (mask & static_cast<std::uint8_t>(EntityChangedMask::kPositionX)) {
                if (!reader.read_u16(*reinterpret_cast<std::uint16_t*>(&q))) return false;
                it->position_x = dequantize_position(q);
            }
            if (mask & static_cast<std::uint8_t>(EntityChangedMask::kPositionY)) {
                if (!reader.read_u16(*reinterpret_cast<std::uint16_t*>(&q))) return false;
                it->position_y = dequantize_position(q);
            }
            if (mask & static_cast<std::uint8_t>(EntityChangedMask::kVelocityX)) {
                if (!reader.read_u16(*reinterpret_cast<std::uint16_t*>(&q))) return false;
                it->velocity_x = dequantize_velocity(q);
            }
            if (mask & static_cast<std::uint8_t>(EntityChangedMask::kVelocityY)) {
                if (!reader.read_u16(*reinterpret_cast<std::uint16_t*>(&q))) return false;
                it->velocity_y = dequantize_velocity(q);
            }
            if (mask & static_cast<std::uint8_t>(EntityChangedMask::kRotation)) {
                if (!reader.read_u16(u)) return false;
                it->rotation_deg = dequantize_rotation(u);
            }
            if (mask & static_cast<std::uint8_t>(EntityChangedMask::kHealth)) {
                if (!reader.read_u16(u)) return false;
                it->health = u;
            }
            if (mask & static_cast<std::uint8_t>(EntityChangedMask::kStateFlags)) {
                if (!reader.read_u16(u)) return false;
                it->state_flags = u;
            }
        }
    }
    return true;
}

// _body variants: decode after snapshot_id + baseline_id already read
inline bool decode_snapshot_full_body(protocol::ByteReader& reader, Snapshot& snap) {
    if (!reader.read_u32(snap.server_tick)) return false;
    if (!reader.read_u16(snap.last_processed_input)) return false;

    std::uint16_t count = 0;
    if (!reader.read_u16(count)) return false;

    snap.entities.resize(count);
    for (auto& e : snap.entities) {
        std::int16_t qx=0, qy=0, qvx=0, qvy=0;
        std::uint16_t qrot=0;
        if (!reader.read_u32(e.entity_id)) return false;
        if (!reader.read_u16(e.prefab_id)) return false;
        if (!reader.read_u16(*reinterpret_cast<std::uint16_t*>(&qx))) return false;
        if (!reader.read_u16(*reinterpret_cast<std::uint16_t*>(&qy))) return false;
        if (!reader.read_u16(*reinterpret_cast<std::uint16_t*>(&qvx))) return false;
        if (!reader.read_u16(*reinterpret_cast<std::uint16_t*>(&qvy))) return false;
        if (!reader.read_u16(qrot)) return false;
        if (!reader.read_u16(e.health)) return false;
        if (!reader.read_u16(e.state_flags)) return false;
        e.position_x = dequantize_position(qx);
        e.position_y = dequantize_position(qy);
        e.velocity_x = dequantize_velocity(qvx);
        e.velocity_y = dequantize_velocity(qvy);
        e.rotation_deg = dequantize_rotation(qrot);
    }
    return true;
}

inline bool decode_snapshot_delta_body(protocol::ByteReader& reader, Snapshot& snap,
                                       const Snapshot& baseline) {
    if (!reader.read_u32(snap.server_tick)) return false;
    if (!reader.read_u16(snap.last_processed_input)) return false;

    std::uint16_t entry_count = 0;
    if (!reader.read_u16(entry_count)) return false;

    snap.entities = baseline.entities;

    for (std::uint16_t i = 0; i < entry_count; ++i) {
        EntityId eid = 0;
        std::uint8_t flags = 0;
        if (!reader.read_u32(eid)) return false;
        if (!reader.read_u8(flags)) return false;

        if (flags & kDeltaRemove) {
            std::erase_if(snap.entities, [eid](const SnapshotEntity& e) {
                return e.entity_id == eid;
            });
        } else if (flags & kDeltaSpawn) {
            SnapshotEntity e{};
            e.entity_id = eid;
            std::int16_t qx=0, qy=0, qvx=0, qvy=0;
            std::uint16_t qrot=0;
            if (!reader.read_u16(e.prefab_id)) return false;
            if (!reader.read_u16(*reinterpret_cast<std::uint16_t*>(&qx))) return false;
            if (!reader.read_u16(*reinterpret_cast<std::uint16_t*>(&qy))) return false;
            if (!reader.read_u16(*reinterpret_cast<std::uint16_t*>(&qvx))) return false;
            if (!reader.read_u16(*reinterpret_cast<std::uint16_t*>(&qvy))) return false;
            if (!reader.read_u16(qrot)) return false;
            if (!reader.read_u16(e.health)) return false;
            if (!reader.read_u16(e.state_flags)) return false;
            e.position_x = dequantize_position(qx);
            e.position_y = dequantize_position(qy);
            e.velocity_x = dequantize_velocity(qvx);
            e.velocity_y = dequantize_velocity(qvy);
            e.rotation_deg = dequantize_rotation(qrot);
            snap.entities.push_back(e);
        } else {
            std::uint8_t mask = 0;
            if (!reader.read_u8(mask)) return false;

            auto it = std::find_if(snap.entities.begin(), snap.entities.end(),
                [eid](const SnapshotEntity& e) { return e.entity_id == eid; });
            if (it == snap.entities.end()) return false;

            std::int16_t q=0;
            std::uint16_t u=0;
            if (mask & static_cast<std::uint8_t>(EntityChangedMask::kPositionX)) {
                if (!reader.read_u16(*reinterpret_cast<std::uint16_t*>(&q))) return false;
                it->position_x = dequantize_position(q);
            }
            if (mask & static_cast<std::uint8_t>(EntityChangedMask::kPositionY)) {
                if (!reader.read_u16(*reinterpret_cast<std::uint16_t*>(&q))) return false;
                it->position_y = dequantize_position(q);
            }
            if (mask & static_cast<std::uint8_t>(EntityChangedMask::kVelocityX)) {
                if (!reader.read_u16(*reinterpret_cast<std::uint16_t*>(&q))) return false;
                it->velocity_x = dequantize_velocity(q);
            }
            if (mask & static_cast<std::uint8_t>(EntityChangedMask::kVelocityY)) {
                if (!reader.read_u16(*reinterpret_cast<std::uint16_t*>(&q))) return false;
                it->velocity_y = dequantize_velocity(q);
            }
            if (mask & static_cast<std::uint8_t>(EntityChangedMask::kRotation)) {
                if (!reader.read_u16(u)) return false;
                it->rotation_deg = dequantize_rotation(u);
            }
            if (mask & static_cast<std::uint8_t>(EntityChangedMask::kHealth)) {
                if (!reader.read_u16(u)) return false;
                it->health = u;
            }
            if (mask & static_cast<std::uint8_t>(EntityChangedMask::kStateFlags)) {
                if (!reader.read_u16(u)) return false;
                it->state_flags = u;
            }
        }
    }
    return true;
}

}  // namespace zephyr::replication
