---
name: authoritative-simulation
description: Use when implementing ZephyrSync server loop, fixed Tick, World, Entity, InputBuffer, movement, projectile/combat basics, prediction compatibility, or authoritative gameplay rules.
---

# Authoritative Simulation Skill

## Scope

Use this skill for `core/simulation`, server Tick, input consumption, world state, movement, projectile, and combat system basics.

## Core Rule

The server is authoritative. Clients send **input and intent only**.

Clients must not directly submit authoritative:

- position;
- velocity;
- health;
- damage;
- hit target;
- entity ID assignment;
- cooldown result;
- inventory/ammo truth.

## Tick Defaults

```text
Simulation Tick: 60Hz
Snapshot Rate: 20Hz
History Rate: 60Hz
Snapshot interval: every 3 simulation ticks
```

Use `std::chrono::steady_clock` for measuring elapsed real time. Simulation uses fixed `delta_time`, not frame time.

## Main Loop Pattern

```text
while running:
    transport.poll(listener)
    accumulate elapsed steady_clock time
    while accumulator >= fixed_delta and catch_up_ticks < 4:
        consume_inputs()
        simulate_fixed_tick()
        save_history()
        if server_tick % snapshot_interval == 0:
            build_and_send_snapshots()
        server_tick++
        accumulator -= fixed_delta
    if too many catch-up ticks:
        record tick overrun
        clamp accumulator
    sleep_until_next_work()
```

## Input State

Each player maintains:

```cpp
struct PlayerInputState {
    std::uint16_t last_received_sequence;
    std::uint16_t last_processed_sequence;
    InputCommand last_valid_input;
    InputRingBuffer pending_inputs;
};
```

Input handling rules:

1. Validate ranges.
2. Deduplicate by sequence.
3. Drop too-old input.
4. Reject unreasonable future Tick.
5. Rate-limit commands per client.
6. Process in sequence order where possible.
7. If current Tick input is missing, use `last_valid_input` briefly.
8. After consecutive misses exceed threshold, use zero input.

## Movement MVP

Use a deterministic-enough custom movement model shared conceptually with the Unity predictor:

```text
2D plane movement
normalize input direction if length > 1
accelerate velocity toward desired_velocity
apply deceleration when no input
position += velocity * fixed_delta
simple static collision correction
player collider: circle radius 0.45m
```

Suggested parameters:

```text
max_speed: 8 m/s
acceleration: 30 m/s²
deceleration: 40 m/s²
```

## Entity IDs

```cpp
using EntityId = std::uint32_t;
```

Rules:

- `0` is invalid.
- Server allocates IDs.
- Client cannot choose EntityId.
- Do not immediately reuse IDs in one server lifetime.
- Disconnect should clean up or hide the entity according to the current lifecycle policy.

## Floating-Point Policy

C++ and C# will not be bit-identical across all environments.

Therefore:

- use simple movement formulas;
- use tolerance-based tests;
- periodically reconcile with authoritative snapshots;
- track prediction error, do not require bitwise equality.

## Combat MVP

For fire actions:

- client sends intent: `FireCommand` or button in `InputCommand`;
- server checks cooldown, ammo, weapon state;
- server creates projectile or performs ray test;
- server applies damage;
- client displays predicted/visual effects only if needed.

## Required Tests

- Input deduplication.
- Input ordering.
- Too-old input drop.
- Missing input fallback.
- Fixed Tick movement with known inputs.
- Client-submitted position ignored.
- Entity ID server allocation.
- Tick overrun metric increments when catch-up limit is hit.
