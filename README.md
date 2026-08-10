# ZephyrSync

**C++20 authoritative multiplayer server framework for real-time action and shooter games, with a Unity client SDK.**

ZephyrSync provides the common networking and synchronization infrastructure required by real-time multiplayer games, including:

- cross-platform asynchronous networking
- reliable UDP transport
- authoritative fixed-tick simulation
- session and connection management
- state replication and delta snapshots
- AOI interest management
- client prediction and reconciliation
- remote interpolation
- lag compensation
- network simulation and benchmarking

The server runs independently from Unity. Unity acts as a client through the ZephyrSync C# SDK.

> ZephyrSync is not a game engine and does not implement game-specific systems such as weapons, skills, quests, inventory, or monster AI.
> It provides the runtime and networking foundation on which those systems can be built.

---

## Why ZephyrSync?

Building a real-time multiplayer game requires much more than sending packets.

A production-oriented server must solve problems such as:

```text
Connection
    ↓
Session
    ↓
Reliable / Unreliable Messaging
    ↓
Server Tick
    ↓
Input Processing
    ↓
Authoritative Simulation
    ↓
State Replication
    ↓
Delta Snapshot
    ↓
AOI
    ↓
Prediction / Reconciliation
    ↓
Lag Compensation
```

ZephyrSync provides these reusable systems so game developers can focus on game rules and gameplay logic instead of rebuilding multiplayer infrastructure from scratch.

---

## Project Positioning

ZephyrSync is designed as:

> **A standalone C++ authoritative multiplayer server framework with a Unity client SDK.**

The intended architecture is:

```text
                    Unity Game
                        │
                  ZephyrSync SDK
                        │
                       UDP
                        │
════════════════ Client / Server ════════════════
                        │
                 ZephyrSync Server
                        │
                Game Module API
                        │
                 User Game Logic
```

The server does not require:

- Unity Runtime
- GameObject
- MonoBehaviour
- Unity Scene
- Unity Physics

This keeps the authoritative server independent from the client engine.

---

## Framework vs Game Logic

ZephyrSync provides **generic multiplayer infrastructure**.

### ZephyrSync owns

```text
Networking
├── UDP transport
├── Session management
├── Sequence / ACK
├── Reliable messaging
├── RTT estimation
└── Connection timeout

Simulation Runtime
├── Fixed Tick
├── Input buffering
├── Simulation clock
├── Entity identity
└── Game module lifecycle

Replication
├── Snapshot
├── Delta Snapshot
├── Baseline recovery
├── Quantization
├── AOI
└── Bandwidth budgeting

Latency Handling
├── Prediction protocol
├── Reconciliation support
├── Interpolation support
├── State history
└── Lag compensation
```

### Game code owns

```text
Player movement rules
Weapon systems
Skill systems
Monster AI
Quest systems
Inventory
Damage rules
Game modes
NPC behavior
Level rules
Economy
```

For example:

```text
MyShooterServer
│
├── Player
├── WeaponSystem
├── MovementSystem
├── CombatSystem
└── ShooterGameModule
        │
        ▼
    ZephyrSync
```

The game depends on ZephyrSync.

ZephyrSync does not depend on the game.

---

# Architecture

ZephyrSync uses a layered architecture with strict separation between platform I/O, networking, synchronization, and game logic.

```text
ZephyrSync
│
├── common/
│   ├── Result<T, E>
│   ├── SequenceNumber
│   └── TimeTypes
│
├── protocol/
│   ├── PacketHeader
│   ├── PacketType
│   ├── MessageFrame
│   ├── ByteReader
│   └── ByteWriter
│
├── framework/
│   │
│   ├── platform/
│   │   ├── socket/
│   │   │   ├── SocketRuntime
│   │   │   ├── SocketHandle
│   │   │   ├── SocketError
│   │   │   ├── NativeSocket
│   │   │   └── Endpoint
│   │   │
│   │   └── io/
│   │       ├── AsyncIoService
│   │       ├── IoOperation
│   │       ├── IoContext
│   │       ├── IoCompletion
│   │       ├── PacketBuffer
│   │       ├── BufferPool
│   │       │
│   │       ├── windows/
│   │       │   ├── IocpService
│   │       │   └── OverlappedContext
│   │       │
│   │       └── linux/
│   │           └── EpollService
│   │
│   ├── net/
│   │   ├── UdpSocket
│   │   ├── PacketTransport
│   │   ├── AckTracker
│   │   ├── RttEstimator
│   │   ├── ReliableChannel
│   │   └── NetworkImpairment
│   │
│   ├── session/
│   │   ├── Session
│   │   ├── SessionManager
│   │   ├── NetworkShard
│   │   └── ConnectionState
│   │
│   ├── game/
│   │   ├── GameModule
│   │   ├── GameContext
│   │   ├── InputCommand
│   │   └── NetworkEntity
│   │
│   ├── simulation/
│   │   ├── TickLoop
│   │   ├── SimulationClock
│   │   ├── World
│   │   └── InputBuffer
│   │
│   ├── replication/
│   │   ├── Snapshot
│   │   ├── SnapshotHistory
│   │   ├── DeltaEncoder
│   │   ├── Quantization
│   │   └── BandwidthBudget
│   │
│   ├── aoi/
│   │   ├── UniformGrid
│   │   ├── InterestManager
│   │   └── PriorityScheduler
│   │
│   ├── lag_compensation/
│   │   ├── StateHistory
│   │   ├── Rewind
│   │   └── TickMapping
│   │
│   └── metrics/
│       ├── CsvExporter
│       ├── TickStats
│       └── NetworkStats
│
├── server/
│   └── Zephyr server runtime
│
├── client/
│   └── Native test client
│
├── robot/
│   └── Headless load-testing client
│
├── sdk/
│   └── csharp/
│       └── Unity client SDK
│
└── examples/
    ├── space_shooter/
    └── boss_room/
```

---

# Cross-Platform Async I/O

ZephyrSync uses native operating-system networking models instead of forcing every platform into the same low-level abstraction.

```text
                     AsyncIoService
                           │
              ┌────────────┴────────────┐
              │                         │
           Windows                    Linux
              │                         │
        IocpService               EpollService
              │                         │
            IOCP                      epoll
              │                         │
          Proactor                   Reactor
              │                         │
     native completion        readiness + syscall
              │                         │
              └────────────┬────────────┘
                           │
                      IoCompletion
                           │
                           ▼
                     NetworkShard
```

Upper networking layers only consume completion events.

They do not directly depend on:

```text
IOCP
epoll
OVERLAPPED
SOCKET
WSARecvFrom
epoll_event
```

---

## Windows Backend

Windows uses native asynchronous Winsock networking:

```text
WSASocket
    ↓
WSA_FLAG_OVERLAPPED
    ↓
WSARecvFrom / WSASendTo
    ↓
IOCP
    ↓
GetQueuedCompletionStatusEx
    ↓
IoCompletion
```

IOCP provides the native Proactor backend.

---

## Linux Backend

Linux uses epoll:

```text
async_receive
    ↓
EPOLLIN registration
    ↓
epoll_wait
    ↓
socket readable
    ↓
recvfrom
    ↓
IoCompletion
```

`EpollService` converts Reactor-style readiness notifications into ZephyrSync's unified completion model.

---

# Network Execution Model

I/O workers never directly mutate session or game state.

Incoming packets are routed to a deterministic `NetworkShard`.

```text
                 AsyncIoService
                       │
                 I/O Workers
                       │
                       ▼
                  PacketDecoder
                       │
                  session_id
                       │
          hash(session_id) % N
                       │
       ┌───────────────┼───────────────┐
       ▼               ▼               ▼
    Shard 0         Shard 1         Shard N
       │               │               │
    Sessions        Sessions        Sessions
```

Each session has exactly one owning shard.

This provides Actor-like ownership without requiring one thread per actor.

A shard manages:

```text
Session
├── SessionId
├── Endpoint
├── ConnectionState
├── SequenceNumber
├── AckTracker
├── ReliableChannel
├── RTT
├── send queue
├── last receive time
└── last send time
```

---

# Authoritative Simulation

ZephyrSync uses a fixed-tick server simulation.

```text
Client Input
     ↓
InputBuffer
     ↓
Fixed Tick
     ↓
GameModule
     ↓
Authoritative Game State
     ↓
Replication
```

The framework controls simulation scheduling.

Game developers implement game rules through the game module API.

Conceptually:

```text
GameModule

on_start
on_player_join
on_player_leave
on_input
on_tick
on_shutdown
```

The exact gameplay behavior remains outside the framework.

---

# State Replication

The authoritative server periodically produces state snapshots.

```text
Authoritative State
       ↓
      AOI
       ↓
Interest Set
       ↓
Snapshot
       ↓
Delta Encoding
       ↓
Quantization
       ↓
Bandwidth Budget
       ↓
Client
```

The replication system is designed for high-frequency real-time state such as:

- position
- rotation
- velocity
- animation state
- character state
- gameplay state

Game-specific fields are registered by the game module rather than hard-coded into the framework.

---

# Protocol Strategy

ZephyrSync uses a hybrid protocol design.

```text
UDP Datagram
│
├── Zephyr Transport Header
│   ├── version
│   ├── flags
│   ├── session id
│   ├── sequence
│   ├── ack
│   ├── ack bits
│   └── payload length
│
└── Payload
    │
    ├── Structured Messages
    │     └── Protobuf
    │
    └── High-Frequency State
          └── Custom Snapshot Codec
```

## Custom Transport Protocol

Used for:

- sequence numbers
- ACK / ACK bits
- reliable delivery
- heartbeat
- timeout detection
- fragmentation
- transport metadata

## Protobuf

Suitable for relatively low-frequency structured messages such as:

- authentication
- matchmaking
- room management
- player metadata
- configuration
- gameplay events

## Snapshot Codec

Used for high-frequency replicated state.

Potential optimizations include:

- delta encoding
- quantization
- bit packing
- baseline compression
- priority scheduling

---

# Unity Client SDK

ZephyrSync provides a C# SDK for Unity.

The SDK is responsible for client-side networking and synchronization rather than authoritative game rules.

Planned API concepts include:

```text
ZephyrClient
NetworkEntity
NetworkIdentity
NetworkTransform
NetworkBehaviour
InputCommand
SnapshotBuffer
Prediction
Reconciliation
Interpolation
```

Typical client flow:

```text
Unity Input System
       ↓
InputCommand
       ↓
ZephyrSync C# SDK
       ↓
UDP
       ↓
C++ Authoritative Server
       ↓
Snapshot
       ↓
Unity SDK
       ↓
Prediction / Reconciliation
       ↓
GameObject
```

Unity remains responsible for:

- rendering
- animation
- VFX
- audio
- UI
- local input
- client presentation

The C++ server remains the authoritative source of gameplay state.

---

# Server Data Flow

## Receive

```text
Client
  ↓
UDP
  ↓
IOCP / epoll
  ↓
IoCompletion
  ↓
PacketTransport
  ↓
NetworkShard
  ↓
Session
  ↓
ACK / Reliability
  ↓
InputCommand
```

## Simulation

```text
InputCommand
    ↓
InputBuffer
    ↓
Fixed Tick
    ↓
GameModule
    ↓
Authoritative State
```

## Replication

```text
Authoritative State
       ↓
AOI
       ↓
Snapshot
       ↓
Delta
       ↓
Quantization
       ↓
NetworkShard
```

## Send

```text
NetworkShard
     ↓
PacketTransport
     ↓
async_send
     ↓
IOCP / epoll
     ↓
Client
```

---

# Concurrency Model

ZephyrSync separates:

1. operating-system I/O
2. network session state
3. game simulation state

```text
                Operating System
                      │
                IOCP / epoll
                      │
                I/O Workers
                      │
                Completion
                      │
             NetworkShard Queue
                      │
       ┌──────────────┼──────────────┐
       ▼              ▼              ▼
    Shard 0        Shard 1        Shard N
       │              │              │
    Sessions       Sessions       Sessions
       │              │              │
       └──────────────┼──────────────┘
                      │
                Game Commands
                      │
                      ▼
                  Tick Loop
                      │
                  GameModule
```

The architecture can be summarized as:

> **IOCP Proactor / epoll Reactor + Completion Abstraction + Sharded Session Ownership + Tick-Driven Authoritative Simulation**

---

# Current Status

ZephyrSync is currently under active development.

Major foundations already implemented include:

- C++20 project scaffold
- CMake presets
- GoogleTest integration
- common utility types
- UDP baseline
- POSIX networking baseline
- packet header and ping/pong
- Windows `SocketRuntime`
- fixed-tick simulation baseline
- authoritative movement prototype
- AOI prototype
- bandwidth budgeting
- lag-compensation prototype
- network impairment simulation
- headless bot and CSV metrics infrastructure

The current focus is the **Windows networking backend and cross-platform asynchronous I/O layer**.

---

# Development Roadmap

## M0 — Foundation

- [x] C++20 project scaffold
- [x] CMakePresets
- [x] GoogleTest
- [x] `Result<T, E>`
- [x] Sequence utilities
- [x] Time utilities

## M1 — Cross-Platform Socket Layer

- [x] UDP baseline
- [x] POSIX socket support
- [x] PacketHeader
- [x] Ping / Pong
- [x] Windows `SocketRuntime`
- [ ] Windows `SocketHandle`
- [ ] Windows `Endpoint`
- [ ] Windows UDP backend
- [ ] Cross-platform `SocketError`

## M2 — Async I/O

- [ ] `IoOperation`
- [ ] `IoContext`
- [ ] `IoCompletion`
- [ ] `PacketBuffer`
- [ ] `BufferPool`
- [ ] `AsyncIoService`
- [ ] Windows `IocpService`
- [ ] Overlapped `WSARecvFrom`
- [ ] Overlapped `WSASendTo`
- [ ] IOCP worker pool
- [ ] Linux `EpollService`
- [ ] readiness-to-completion adapter

## M3 — Transport

- [ ] Packet transport
- [ ] Sequence handling
- [ ] ACK / ACK bits
- [ ] RTT estimator
- [ ] Heartbeat
- [ ] Connection timeout
- [ ] Reliable messages
- [ ] Fragmentation / reassembly

## M4 — Session Runtime

- [ ] Session
- [ ] SessionManager
- [ ] NetworkShard
- [ ] Sharded session ownership
- [ ] network-to-game command queue
- [ ] game-to-network send queue

## M5 — Game Runtime

- [x] Fixed tick
- [x] World prototype
- [x] Entity prototype
- [x] Input buffering
- [x] Authoritative movement prototype
- [ ] `GameModule`
- [ ] `GameContext`
- [ ] generic game lifecycle API

## M6 — Replication

- [x] Full snapshot prototype
- [ ] Snapshot history
- [ ] Delta snapshot
- [ ] Baseline recovery
- [ ] Quantization
- [ ] Snapshot prioritization
- [x] Bandwidth budget

## M7 — AOI

- [x] Uniform Grid
- [x] Interest management
- [x] AOI hysteresis
- [x] Bandwidth-aware scheduling

## M8 — Unity SDK

- [ ] C# transport client
- [ ] NetworkEntity
- [ ] NetworkTransform
- [ ] Input command pipeline
- [ ] Client prediction
- [ ] Reconciliation
- [ ] Remote interpolation
- [ ] Clock / tick synchronization

## M9 — Lag Compensation

- [x] Historical state
- [x] State rewind prototype
- [x] Tick mapping
- [x] Lag-compensated hit detection prototype

## M10 — Validation

- [x] Headless bots
- [x] Network impairment
- [x] CSV metrics
- [ ] IOCP benchmark
- [ ] epoll benchmark
- [ ] cross-platform behavioral tests
- [ ] packet-loss stress tests
- [ ] large-session load tests

## M11 — Examples

- [ ] Unity Space Shooter
- [ ] Boss Room slice
- [ ] end-to-end authoritative multiplayer demo

---

# Quick Start

## Linux / WSL2

```bash
sudo apt install -y build-essential cmake ninja-build gcc g++

cmake --preset linux-gcc-debug
cmake --build --preset linux-gcc-debug

ctest --preset linux-gcc-debug --output-on-failure

./out/build/linux-gcc-debug/server/zephyr_server
```

## Windows

Requirements:

- Windows 10/11
- Visual Studio 2022
- MSVC
- CMake 3.28+
- Ninja recommended

```powershell
cmake --preset windows-msvc-debug
cmake --build --preset windows-msvc-debug

ctest --preset windows-msvc-debug --output-on-failure
```

Windows networking uses Winsock2 and `Ws2_32`.

---

# Default Parameters

| Parameter               |        Default |
| ----------------------- | -------------: |
| Simulation Tick         |          60 Hz |
| Snapshot Rate           |          20 Hz |
| Maximum UDP Datagram    |     1200 bytes |
| Bandwidth Budget        | 64 KB/s/client |
| AOI Cell Size           |    10 m × 10 m |
| Lag Compensation Window |         250 ms |
| Default Port            |          27020 |

All runtime values are intended to be configurable.

---

# Architecture Principles

1. Platform APIs remain inside the platform layer.
2. Upper layers never depend directly on IOCP or epoll.
3. Windows uses native IOCP / Proactor semantics.
4. Linux uses native epoll / Reactor semantics.
5. Platform I/O backends expose a unified completion model.
6. Network I/O workers never directly mutate game state.
7. Each network session has a single owning shard.
8. The server is authoritative over gameplay state.
9. Game-specific logic remains outside the ZephyrSync core.
10. Reliable business messages and high-frequency state replication remain separate.
11. High-frequency replication uses snapshots rather than generic object serialization.
12. Every platform backend must pass the same behavioral test suite.

---

# Non-Goals

ZephyrSync is not intended to provide:

- rendering
- animation
- audio
- UI
- level editing
- game-specific AI
- inventory systems
- quest systems
- skill systems
- game-specific combat rules

Those remain responsibilities of the game project.

ZephyrSync focuses on:

> **real-time multiplayer server networking, authoritative simulation infrastructure, and state synchronization.**

---

# License

MIT
