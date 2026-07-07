---
name: snapshot-replication-aoi
description: Use when implementing ZephyrSync Full Snapshot, Delta Snapshot, SnapshotHistory, Baseline recovery, quantized state comparison, AOI Uniform Grid, interest sets, priority scheduling, or bandwidth budget.
---

# Snapshot Replication and AOI Skill

## Scope

Use this skill for `core/replication`, `core/aoi`, snapshot scheduling, bandwidth budgeting, Delta encoding, and AOI queries.

## Implementation Order

Do not start with Delta. Use this order:

```text
Full Snapshot
→ Snapshot ACK
→ per-client ReplicationContext
→ SnapshotHistory
→ Delta Snapshot
→ quantized state comparison
→ periodic keyframe
→ AOI Enter/Stay/Leave
→ priority and bandwidth budget
```

## Replication Context

Each client has independent replication state:

```cpp
struct ReplicationContext {
    std::uint16_t next_snapshot_id;
    std::uint16_t last_acked_snapshot;
    SnapshotHistory history;
    EntitySet visible_entities;
    BandwidthBudget budget;
};
```

Do not use one global baseline for all clients.

## Baseline Rules

- Prefer the latest client-ACKed Snapshot still in history.
- If baseline exists, send Delta.
- If baseline is missing/expired, send full keyframe.
- First connection gets full state for visible entities.
- Entity entering AOI gets full SpawnEntry.
- Entity leaving AOI gets RemoveEntry with `LeftInterest`.

Use quantized state for comparisons so Delta matches wire representation.

## Snapshot History

Recommended defaults:

```text
capacity: 64 snapshots per client
max age: 3 seconds
periodic keyframe: every 2 seconds
```

Never allow unbounded history growth.

## Bandwidth Budget

Default target:

```text
per-client downstream target: 64 KB/s
single datagram max: 1200 bytes
```

If a Snapshot exceeds the datagram or budget:

- keep critical local-player confirmations;
- send high-priority entities first;
- defer low-priority entities;
- increase starvation age for deferred entities.

Do not silently exceed MTU.

## Priority Formula

Example:

```text
priority =
    base_priority
  + distance_weight
  + threat_weight
  + changed_recently_weight
  + starvation_age_weight
```

Suggested priority order:

```text
local player critical state
> nearby hostile player
> imminent projectile
> nearby normal player
> NPC
> far non-critical entity
> cosmetic entity
```

## AOI Uniform Grid

MVP AOI uses Uniform Grid, a practical version of grid-based AOI.

Defaults:

```text
cell size: 10m x 10m
enter radius: 20m
exit radius: 24m
AOI update rate: 20Hz initially
```

Update flow:

1. Update entity cell if it crossed a cell boundary.
2. Query nearby cells for each observing player.
3. Filter candidates by category/team if needed.
4. Perform precise distance check.
5. Compute Enter / Stay / Leave sets.
6. Pass interest set changes to replication.

## Boundary Hysteresis

```text
Enter: distance <= 20m
Stay: already visible and distance <= 24m
Leave: distance > 24m
```

This prevents spawn/remove flicker near AOI edges.

## Complexity Explanation

Use accurate wording:

```text
Naive broadcast/query: O(P × E)
Uniform Grid: O(P × (C + K))
```

Where:

- `P`: observing players;
- `E`: total entities;
- `C`: nearby cells checked;
- `K`: nearby candidate entities.

Do not claim strict `O(1)`.

## Required Tests

- Full Snapshot encodes all visible state.
- Delta reconstructs correct full state from baseline.
- Missing baseline triggers full keyframe.
- Spawn/Update/Remove order is valid.
- Entity entering AOI receives full state.
- Entity leaving AOI receives remove event.
- Boundary hysteresis avoids repeated enter/leave flicker.
- Bandwidth budget defers low-priority entities.
- Starvation protection eventually sends deferred entities.
