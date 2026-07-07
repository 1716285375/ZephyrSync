---
name: lag-compensation-combat
description: Use when implementing ZephyrSync FireCommand, server-authoritative combat, weapon validation, historical state buffer, tick mapping, hit rewind, lag compensation tests, or anti-cheat constraints.
---

# Lag Compensation and Combat Skill

## Scope

Use this skill for `core/lag_compensation`, `combat_system`, `projectile_system`, `FireCommand`, historical buffers, server-authoritative hit detection, and anti-cheat checks.

## Core Rule

Clients submit shooting intent, not hit results.

A client may send:

```text
input_sequence
client_tick
weapon_id
aim_angle
shot_sequence
fire button state
```

A client must not send authoritative:

```text
target entity ID as confirmed hit
damage amount
health change
current enemy position
server Tick override
```

## History Buffer

Server stores recent collision-relevant states:

```cpp
struct HistoricalState {
    std::uint32_t server_tick;
    Vector2 position;
    float rotation_deg;
    Circle hit_circle;
};
```

Default window:

```text
max rewind: 250ms
history Tick rate: 60Hz
minimum buffer: 32 ticks
```

Use ring buffers. Never allow unbounded historical state growth.

## FireCommand

```text
input_sequence      uint16
client_tick         uint32
weapon_id           uint16
aim_angle           uint16
shot_sequence       uint16
```

## Validation Flow

When a fire command arrives:

1. Validate connection/session/player entity.
2. Validate command range and version.
3. Drop duplicate `shot_sequence`.
4. Check weapon exists and is equipped/allowed.
5. Check cooldown and fire rate.
6. Check ammo/resources if enabled.
7. Estimate target historical server Tick.
8. Clamp to allowed rewind window.
9. Reject future Tick.
10. Query historical collision states of possible targets.
11. Interpolate between two historical ticks if needed.
12. Run server-side ray/circle or projectile hit test.
13. Apply damage to current authoritative world state.
14. Record metrics and event log.

## Tick Mapping

Estimate:

```text
client_tick <-> server_tick
```

using:

- Ping/Pong clock samples;
- latest observed input arrival;
- server Tick in snapshots;
- RTT estimate;
- configured maximum rewind.

Do not trust client Tick blindly.

## Rewind Method

Preferred MVP method:

- Build a temporary historical collision set.
- Do hit testing against that set.
- Do not mutate and restore the full current world.

This reduces state pollution and rollback bugs.

## Anti-Cheat Constraints

Enforce:

- max rewind window;
- no future command Tick;
- shot sequence uniqueness;
- per-weapon cooldown;
- per-client fire command rate limit;
- ammo/resources if implemented;
- aim-angle sanity checks if needed;
- final damage always computed by server.

## Metrics

Record:

```text
rewind request count
average rewind ticks
clamped rewind count
future command rejected count
duplicate shot rejected count
hit count
miss count
false positive/negative in scripted tests
single rewind detection cost
```

## Required Tests

- Exact Tick historical hit.
- Interpolated hit between two ticks.
- Moving target ground truth.
- Command older than rewind window gets clamped/rejected.
- Future Tick rejected.
- Duplicate shot rejected.
- Cooldown prevents rapid fire.
- Client-submitted hit result ignored.
- No mutation of current world during historical check.
