---
name: zephyr-project-guard
description: Use for any ZephyrSync task to keep work aligned with the Linux/WSL2 C++20 authoritative game-server synchronization project and prevent scope creep or wrong platform choices.
---

# ZephyrSync Project Guard

## Purpose

Use this skill whenever working inside the ZephyrSync repository or answering implementation questions about ZephyrSync.

ZephyrSync is not a generic network library, not a full MMO backend, and not a Unity gameplay prototype. It is a **Linux/WSL2-first C++20 authoritative game-server synchronization framework** for small-scale action/shooter combat, focused on:

- authoritative server state;
- UDP input and snapshot replication;
- fixed Tick simulation;
- client prediction and reconciliation;
- remote interpolation;
- AOI interest management;
- Delta Snapshot and bandwidth budgeting;
- lag compensation and hit rewind;
- Headless Bot benchmark and metrics.

## Hard Boundaries

Always keep these boundaries unless the user explicitly changes the project direction:

- Primary environment: Linux / WSL2.
- Server language: C++20.
- Server transport: POSIX UDP sockets.
- Build system: CMake + Ninja.
- Dependency mode: vcpkg Manifest Mode with `x64-linux`.
- Unity connection: C# UDP SDK, not C++ DLL.
- Hot-path serialization: custom binary protocol, not Protobuf.
- Simulation model: server authoritative, fixed Tick.
- MVP threading: single simulation thread + non-blocking UDP polling.
- Performance claims: only after benchmark data exists.

## Do Not Add by Default

Do not introduce these unless the user specifically asks and there is a clear reason:

- Winsock, Visual Studio, MSVC, `.exe`, PowerShell as the default path;
- Redis, MySQL, database persistence, login, payment, chat, guild, mall;
- full MMO distributed architecture;
- complete reliable UDP, congestion control, NAT traversal, relay service;
- Unity Rigidbody / PhysX as authoritative gameplay logic;
- Protobuf for high-frequency Snapshot;
- premature IOCP, epoll thread pool, actor framework, or lock-free architecture;
- direct client-submitted position, health, damage, or hit result.

## Preferred Development Order

Guide implementation along this path:

```text
Linux build baseline
→ POSIX UDP loopback
→ PacketHeader + ByteReader/ByteWriter
→ connection handshake + ping/pong
→ fixed Tick authoritative movement
→ Full Snapshot
→ Unity C# decode and visualization
→ local prediction + reconciliation
→ remote interpolation
→ Delta Snapshot + quantization
→ AOI + bandwidth budget
→ Headless Bot metrics
→ lag compensation
→ Boss Room Slice
```

## Review Checklist

Before accepting any code or design, verify:

- It compiles on Linux / WSL2.
- It does not depend on Windows-only APIs.
- It preserves server authority.
- It keeps network packet parsing bounded and safe.
- It has at least one normal-path test and one edge/error test when feasible.
- It does not invent performance numbers.
- It keeps P0 MVP runnable before adding P1/P2 features.

## Response Style for This Project

When giving code or design:

- Be concrete and implementation-oriented.
- Prefer small files and clear module boundaries.
- Include exact commands for Linux / WSL2.
- Include CMake integration when adding source files.
- Include tests or test cases for protocol, sequence, and network edge cases.
- Explain engineering tradeoffs briefly, especially when refusing overengineering.
