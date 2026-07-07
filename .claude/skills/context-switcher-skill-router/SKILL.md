---
name: context-switcher-skill-router
description: Use when modifying ZephyrSync CLAUDE.md, context-switcher.sh, AI context loading, branch-based context routing, query-based skill routing, or preventing stale/duplicated AI instructions.
---

# Context Switcher Skill Router

## Scope

Use this skill when editing `CLAUDE.md`, `context-switcher.sh`, `.claude/skills`, or any AI-context automation for ZephyrSync.

## Design Goal

The context switcher should load only relevant context and skills for the current task while avoiding duplicate imports and stale branch-specific context.

Use a managed block instead of infinite append.

## Managed Block Pattern

In `CLAUDE.md`, maintain content between markers:

```text
<!-- ZEPHYR-AUTO-CONTEXT:START -->
...
<!-- ZEPHYR-AUTO-CONTEXT:END -->
```

The script may rewrite only this block. It must preserve user-written content outside the block.

## Always Load

For ZephyrSync, the automatic block should usually include:

```text
@./.claude/skills/zephyr-project-guard/SKILL.md
@./.claude/skills/linux-wsl2-cmake-vcpkg/SKILL.md
@./.claude/skills/cpp20-code-style/SKILL.md
@./context/project-overview.md
@./context/linux-wsl2-dev.md
```

## Query-Based Routing

Examples:

UDP / transport / socket / ACK / RTT:

```text
@./.claude/skills/posix-udp-transport/SKILL.md
@./.claude/skills/binary-protocol-codec/SKILL.md
```

Protocol / PacketHeader / ByteWriter / Snapshot format:

```text
@./.claude/skills/binary-protocol-codec/SKILL.md
```

Simulation / Tick / input / movement:

```text
@./.claude/skills/authoritative-simulation/SKILL.md
```

Snapshot / Delta / Baseline / AOI / bandwidth:

```text
@./.claude/skills/snapshot-replication-aoi/SKILL.md
```

Unity / C# / prediction / reconciliation / interpolation:

```text
@./.claude/skills/unity-csharp-sdk/SKILL.md
```

Combat / FireCommand / lag compensation / hit rewind:

```text
@./.claude/skills/lag-compensation-combat/SKILL.md
```

Tests / benchmark / metrics / Headless Bot:

```text
@./.claude/skills/testing-benchmark-metrics/SKILL.md
```

Debug / crash / perf / UDP not receiving:

```text
@./.claude/skills/debugging-performance/SKILL.md
```

## Branch-Based Routing

Suggested branch patterns:

```text
feature/transport-*      -> posix-udp-transport + binary-protocol-codec
feature/protocol-*       -> binary-protocol-codec
feature/simulation-*     -> authoritative-simulation
feature/replication-*    -> snapshot-replication-aoi
feature/aoi-*            -> snapshot-replication-aoi
feature/unity-sdk-*      -> unity-csharp-sdk
feature/lag-comp-*       -> lag-compensation-combat
feature/bot-*            -> testing-benchmark-metrics
feature/benchmark-*      -> testing-benchmark-metrics
hotfix/*                 -> debugging-performance
```

## Safety

- Do not erase manual notes in `CLAUDE.md`.
- Do not add duplicate references.
- Do not load every skill for every task.
- Do not add external third-party skills automatically without user approval.
- Keep generated context deterministic so it can be reviewed in git diff.
