# ZephyrSync 完整 Skills 配置文档

本文档汇总本包内所有 ZephyrSync 专用 Skill。推荐实际使用时按目录拆分到 `.claude/skills/<skill-name>/SKILL.md`。

## 安装位置

```text
ZephyrSync/
├─ .claude/skills/
├─ CLAUDE.md
├─ docs/
└─ scripts/
```

## 固定加载

```text
@./.claude/skills/zephyr-project-guard/SKILL.md
@./.claude/skills/linux-wsl2-cmake-vcpkg/SKILL.md
@./.claude/skills/cpp20-code-style/SKILL.md
```

---

# zephyr-project-guard/SKILL.md

```markdown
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

```

---

# linux-wsl2-cmake-vcpkg/SKILL.md

```markdown
---
name: linux-wsl2-cmake-vcpkg
description: Use when creating or modifying ZephyrSync build configuration, dependency setup, shell commands, Linux/WSL2 workflow, CMakePresets, vcpkg, CI, or developer environment documentation.
---

# Linux / WSL2 CMake vcpkg Skill

## Environment Baseline

ZephyrSync uses a Linux / WSL2-first workflow.

Default environment:

```text
OS: Linux / WSL2
Kernel example: 6.6.87.2-microsoft-standard-WSL2
Architecture: x86_64
C++ standard: C++20
Compiler: GCC 13+ or Clang 18+
Build system: CMake 3.28+ + Ninja
Dependency manager: vcpkg Manifest Mode
vcpkg triplet: x64-linux
Unity editor may run on Windows and connect to the WSL2 UDP server.
```

## Default Commands

Use these commands unless the repository defines updated presets:

```bash
cmake --preset linux-debug
cmake --build --preset linux-debug
ctest --preset linux-debug --output-on-failure

cmake --preset linux-release
cmake --build --preset linux-release
ctest --preset linux-release --output-on-failure
```

## Recommended Packages

For Ubuntu / WSL2:

```bash
sudo apt update
sudo apt install -y \
  build-essential \
  clang \
  lld \
  cmake \
  ninja-build \
  git \
  pkg-config \
  gdb \
  lldb \
  valgrind \
  linux-tools-common \
  tcpdump \
  netcat-openbsd \
  python3 \
  python3-venv \
  python3-pip
```

## CMake Preset Expectations

Prefer `Ninja Multi-Config` only when it is already used and tested. For Linux simplicity, single-config Ninja presets are acceptable and often clearer:

```json
{
  "name": "linux-debug",
  "generator": "Ninja",
  "binaryDir": "${sourceDir}/out/build/linux-debug",
  "cacheVariables": {
    "CMAKE_BUILD_TYPE": "Debug",
    "CMAKE_TOOLCHAIN_FILE": "$env{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake",
    "VCPKG_TARGET_TRIPLET": "x64-linux",
    "ZEPHYR_BUILD_TESTS": "ON",
    "ZEPHYR_BUILD_BENCHMARKS": "OFF",
    "ZEPHYR_ENABLE_GNS": "OFF",
    "ZEPHYR_ENABLE_ASAN": "ON",
    "ZEPHYR_ENABLE_UBSAN": "ON"
  }
}
```

## Compiler Flags

For project targets:

- GCC/Clang warnings: `-Wall -Wextra -Wpedantic -Wconversion -Wshadow` where practical.
- Debug sanitizers: AddressSanitizer and UndefinedBehaviorSanitizer when supported.
- Release profile: `RelWithDebInfo` or `Release` with debug symbols for profiling.
- Do not globally apply strict warnings to third-party dependencies.

## vcpkg Rules

- Use manifest mode through `vcpkg.json`.
- Use `x64-linux` by default.
- Keep required dependencies minimal for MVP.
- GTest can be required for tests.
- Benchmark and GameNetworkingSockets should be features, not mandatory dependencies.
- Add `builtin-baseline` once dependency versions need reproducibility.

## WSL2 Networking Notes

For local loopback tests entirely inside WSL2:

```bash
./out/build/linux-debug/apps/zephyr_server/zephyr_server --bind 127.0.0.1 --port 27020
./out/build/linux-debug/apps/zephyr_test_client/zephyr_test_client --host 127.0.0.1 --port 27020
```

For Unity running on Windows and connecting to the WSL2 server, verify whether localhost forwarding works in the current WSL version. If not, use the WSL IP:

```bash
hostname -I | awk '{print $1}'
```

Then connect Unity to that IP and port `27020`.

## Avoid

Do not output these as default ZephyrSync instructions:

- `Developer PowerShell for VS 2022`;
- `Visual Studio 2022 / MSVC v143`;
- `x64-windows` triplet;
- `.exe` executable names;
- `D:\Dev\...` paths;
- Winsock setup.

```

---

# cpp20-code-style/SKILL.md

```markdown
---
name: cpp20-code-style
description: Use when writing or reviewing ZephyrSync C++20 source code, headers, tests, CMake target structure, APIs, naming, ownership, error handling, or low-level protocol code.
---

# C++20 Code Style Skill

## Project Style

Use this style for ZephyrSync C++ code.

| Item | Style | Example |
|---|---|---|
| Types/classes/enums | PascalCase | `SnapshotHistory` |
| Functions/local variables | snake_case | `encode_snapshot` |
| Member variables | trailing underscore | `socket_fd_` |
| Constants | `kPascalCase` | `kMaxDatagramBytes` |
| Macros | `ZEPHYR_UPPER_CASE` | `ZEPHYR_ASSERT` |
| Files | snake_case | `udp_socket.cpp` |
| Namespaces | lowercase | `zephyr::transport` |

## Preferred C++ Features

Prefer:

- `std::span` for byte views;
- `std::byte` for raw protocol bytes;
- fixed-width integers from `<cstdint>`;
- `std::chrono::steady_clock` for runtime measurement;
- `std::array` for fixed-size buffers;
- `std::vector` for dynamic contiguous storage;
- `std::optional` for optional values;
- `std::unique_ptr` for ownership;
- `enum class` for scoped enums;
- `constexpr` for protocol constants;
- RAII for file descriptors and resources.

## Avoid

Do not:

- send raw C++ struct memory through UDP;
- rely on `#pragma pack` for protocol layout;
- assume host endianness equals protocol endianness;
- use exceptions in packet decoding hot paths;
- use `using namespace std;` in headers;
- create hidden global mutable state;
- allocate frequently in Tick hot paths;
- expose POSIX headers from high-level protocol APIs unless needed;
- compare floating-point states using exact equality;
- accept client-submitted authoritative position/health/hit data.

## Error Handling

Network and protocol parsing should return explicit results:

```cpp
enum class DecodeError {
    None,
    BufferTooSmall,
    InvalidMagic,
    UnsupportedVersion,
    InvalidLength,
    UnknownMessage,
    ValueOutOfRange,
};
```

Prefer small result types:

```cpp
template <class T, class E>
class Result;
```

or simple `bool` plus output parameter for low-level codec code when that is clearer.

## Header Guidelines

Each header should:

- include what it uses;
- avoid unnecessary transitive includes;
- prefer forward declarations for project classes;
- keep inline implementations small;
- avoid platform-specific includes unless the file belongs to `platform/` or `transport/`.

## Source Guidelines

Each new module should usually include:

- public header;
- implementation file;
- unit test file when feasible;
- CMake target update;
- short comment only when behavior is non-obvious.

## Test Expectations

For each protocol or low-level function, include tests for:

- normal path;
- boundary values;
- invalid input;
- buffer too small;
- sequence wrap if sequence-related.

```

---

# posix-udp-transport/SKILL.md

```markdown
---
name: posix-udp-transport
description: Use when implementing ZephyrSync UDP sockets, non-blocking network I/O, connection state, packet sequencing, ACK bitfields, RTT/RTO, impairment simulation, or Linux socket debugging.
---

# POSIX UDP Transport Skill

## Scope

Use this skill for `core/transport`, `core/platform/linux`, packet I/O, UDP debugging, ACK/RTT, and network impairment simulation.

## Default Transport Choice

MVP uses Linux POSIX UDP sockets:

- `socket(AF_INET, SOCK_DGRAM, 0)`;
- `bind`;
- `sendto`;
- `recvfrom`;
- `fcntl(fd, F_SETFL, O_NONBLOCK)`;
- `poll` for MVP event polling;
- `close` for cleanup;
- `errno` handling for `EAGAIN`, `EWOULDBLOCK`, `EINTR`.

Use IPv4 first. IPv6 is a later extension.

## RAII File Descriptor Wrapper

Use a small RAII wrapper for socket descriptors:

```cpp
class UniqueFd {
public:
    UniqueFd() noexcept = default;
    explicit UniqueFd(int fd) noexcept;
    ~UniqueFd();

    UniqueFd(const UniqueFd&) = delete;
    UniqueFd& operator=(const UniqueFd&) = delete;

    UniqueFd(UniqueFd&& other) noexcept;
    UniqueFd& operator=(UniqueFd&& other) noexcept;

    [[nodiscard]] int get() const noexcept;
    [[nodiscard]] bool valid() const noexcept;
    int release() noexcept;
    void reset(int fd = -1) noexcept;

private:
    int fd_ = -1;
};
```

## Datagram Size

```cpp
constexpr std::size_t kMaxDatagramBytes = 1200;
```

Rules:

- Do not exceed 1200 bytes for normal datagrams.
- Do not rely on IP fragmentation.
- Reject oversized inbound packets.
- Truncate or defer low-priority Snapshot entities when budget is exceeded.

## Endpoint Representation

Endpoint should be value-type friendly:

```cpp
struct Endpoint {
    std::uint32_t ipv4_address_be; // network byte order
    std::uint16_t port_be;         // network byte order
};
```

or wrap `sockaddr_in` internally while exposing safe constructors and formatting helpers.

## Non-blocking Receive Loop

Polling pattern:

```text
poll fd with timeout 0 or small timeout
while recvfrom succeeds:
    validate datagram size
    emit TransportEvent
if recvfrom fails with EAGAIN/EWOULDBLOCK:
    stop reading for now
if EINTR:
    retry
otherwise:
    record socket error
```

Never spin forever on persistent errors.

## Sequence and ACK

Packet sequence uses `uint16_t` and wraps.

```cpp
constexpr bool sequence_more_recent(std::uint16_t a, std::uint16_t b) noexcept {
    return static_cast<std::int16_t>(a - b) > 0;
}
```

ACK semantics:

```text
ack_sequence: most recent received packet sequence
ack_bits bit 0: ack_sequence - 1
ack_bits bit 1: ack_sequence - 2
...
ack_bits bit 31: ack_sequence - 32
```

Tests must cover:

- continuous sequence;
- packet loss;
- duplicate packet;
- out-of-order packet;
- `65535 -> 0` wrap.

## RTT / RTO

Record send time per packet sequence. When ACKed:

```text
sample_rtt = now - send_time
smoothed_rtt = lerp(smoothed_rtt, sample_rtt, 0.1)
rtt_variance = lerp(rtt_variance, abs(sample_rtt - smoothed_rtt), 0.1)
rto = clamp(smoothed_rtt + 4 * rtt_variance, 100ms, 2000ms)
```

This is an engineering starting point, not a guaranteed final formula.

## Connection State

MVP state machine:

```text
Disconnected
  -> Challenging
  -> Connected
  -> Closing
  -> Disconnected
```

Timeout defaults:

```text
handshake retry: 250ms
handshake max wait: 3s
keepalive interval: 1s
connection timeout: 10s
server port: 27020
```

## Network Impairment Layer

Implement in the project, not with Linux `tc netem`, so tests are reproducible:

```text
latency_ms
jitter_ms
packet_loss
duplicate_rate
reorder_rate
random_seed
```

All random tests must allow fixed seeds.

## Debug Commands

```bash
ss -lunp | grep 27020
tcpdump -i lo udp port 27020 -n -vv
nc -u 127.0.0.1 27020
strace -f -e trace=network ./out/build/linux-debug/apps/zephyr_server/zephyr_server
```

## Avoid in MVP

- epoll abstraction before poll works;
- multithreaded receive queues before single-thread correctness;
- full reliable UDP before Input/Snapshot loop;
- compression, encryption, congestion control, or fragmentation before core sync is measurable.

```

---

# binary-protocol-codec/SKILL.md

```markdown
---
name: binary-protocol-codec
description: Use when implementing ZephyrSync PacketHeader, MessageFrame, ByteReader/ByteWriter, BitReader/BitWriter, InputBundle, Snapshot, quantization, protocol tests, or C++/C# binary compatibility.
---

# Binary Protocol Codec Skill

## Scope

Use this skill for all protocol code under `core/protocol`, C# protocol mirrors, test vectors, and packet dump tooling.

## Protocol Principles

- Protocol byte order: Little Endian.
- Never send raw C++ struct memory.
- Never rely on `#pragma pack`.
- Read lengths before reading payloads.
- Validate every length, count, enum, and range.
- Reject invalid packets without crashing.
- Keep high-frequency Snapshot custom-binary, not Protobuf.
- Use stable test vectors shared by C++ and C#.

## PacketHeader v1

```text
magic               uint16   0x5A53
protocol_version    uint8    1
packet_flags        uint8
session_id          uint32
packet_sequence     uint16
ack_sequence        uint16
ack_bits            uint32
sender_tick         uint32
payload_bytes       uint16
```

Total encoded size: 22 bytes.

Constants:

```cpp
constexpr std::uint16_t kProtocolMagic = 0x5A53;
constexpr std::uint8_t kProtocolVersion = 1;
constexpr std::size_t kPacketHeaderBytes = 22;
constexpr std::size_t kMaxDatagramBytes = 1200;
```

## MessageFrame v1

```text
message_type        uint8
channel             uint8
message_flags       uint8
reserved            uint8
message_sequence    uint16
body_bytes          uint16
body                byte[body_bytes]
```

A packet may contain multiple frames, but the aggregate encoded packet must stay within the configured datagram limit.

## Message Types

```cpp
enum class MessageType : std::uint8_t {
    ConnectRequest = 1,
    ConnectChallenge = 2,
    ConnectConfirm = 3,
    ConnectAccept = 4,
    Disconnect = 5,
    KeepAlive = 6,
    Ping = 7,
    Pong = 8,
    InputBundle = 9,
    Snapshot = 10,
    SnapshotAck = 11,
    FireCommand = 12,
    ServerEvent = 13,
};
```

## Channels

```cpp
enum class Channel : std::uint8_t {
    UnreliableSequenced = 0,
    ReliableOrdered = 1,
    ReliableUnordered = 2,
};
```

MVP priority:

1. UnreliableSequenced for InputBundle, Snapshot, Ping/Pong.
2. ReliableOrdered later for stable control events.
3. ReliableUnordered only after there is a real use case.

## ByteWriter / ByteReader

Expected core API:

```cpp
class ByteWriter {
public:
    explicit ByteWriter(std::span<std::byte> buffer);
    bool write_u8(std::uint8_t value);
    bool write_u16(std::uint16_t value);
    bool write_u32(std::uint32_t value);
    bool write_u64(std::uint64_t value);
    bool write_i8(std::int8_t value);
    bool write_i16(std::int16_t value);
    bool write_bytes(std::span<const std::byte> bytes);
    bool write_var_u32(std::uint32_t value);
    [[nodiscard]] std::size_t size() const noexcept;
    [[nodiscard]] bool ok() const noexcept;
};
```

Reader should mirror this style and expose remaining bytes.

## BitWriter / BitReader

Do not introduce bit-level packing until byte protocol loop works.

When added:

- write low bits first;
- byte bit 0 is least significant bit;
- expose `align_to_byte()`;
- test non-byte-aligned fields extensively.

## InputBundle

```text
latest_client_tick          uint32
latest_snapshot_ack         uint16
command_count               uint8
commands[command_count]
```

InputCommand:

```text
input_sequence              uint16
client_tick                 uint32
move_x                      int8
move_y                      int8
aim_angle                   uint16
buttons                     uint16
```

Validation:

- `command_count` must be bounded.
- move range must be `[-127, 127]`.
- old or duplicated input must be dropped.
- future or too-old client ticks must be clamped/rejected based on simulation rules.

## Snapshot

```text
snapshot_id                 uint16
baseline_id                 uint16
server_tick                 uint32
last_processed_input        uint16
spawn_count                 varuint
update_count                varuint
remove_count                varuint
spawn_entries[]
update_entries[]
remove_entries[]
```

`baseline_id = 0xFFFF` means full keyframe baseline.

## Quantization

Position:

```text
range: [-1024m, 1023.96875m]
precision: 1/32m
storage: int16
encoded = round(clamp(value, min, max) * 32)
decoded = encoded / 32.0
```

Velocity:

```text
range: [-64m/s, 63.984375m/s]
precision: 1/64m/s
storage: int16
```

Rotation:

```text
uint16 maps [0, 65535] to [0°, 360°)
```

## Required Tests

- PacketHeader round trip.
- Reject invalid magic.
- Reject unsupported protocol version.
- Reject payload size larger than datagram.
- Reject truncated MessageFrame.
- ByteReader buffer underflow.
- varuint boundary values.
- quantization clamp and max error.
- C++ encoded vector decoded by C#.
- C# encoded vector decoded by C++.

```

---

# authoritative-simulation/SKILL.md

```markdown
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

```

---

# snapshot-replication-aoi/SKILL.md

```markdown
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

```

---

# unity-csharp-sdk/SKILL.md

```markdown
---
name: unity-csharp-sdk
description: Use when implementing ZephyrSync Unity C# SDK, UDP client transport, C# protocol codec, local prediction, reconciliation, remote interpolation, Unity integration, or debug overlay.
---

# Unity C# SDK Skill

## Scope

Use this skill for `sdk/csharp`, Unity integration, protocol test vectors, local prediction, reconciliation, interpolation, and Debug Overlay.

## Integration Rule

Unity connects to the C++ server over UDP through a pure C# SDK.

Do not use:

- native C++ DLL for the Unity client;
- P/Invoke for core networking;
- Unity Rigidbody/PhysX as authoritative gameplay simulation;
- NGO/Lobby/Relay/Auth as ZephyrSync dependencies in MVP.

Unity is responsible for:

- input collection;
- local prediction;
- rendering visual state;
- remote interpolation;
- debug overlay;
- protocol compatibility tests.

The server is responsible for authoritative state.

## SDK Layout

```text
com.jiezcode.zephyrsync/
├ package.json
└ Runtime/
   ├ Transport/
   │  ├ UdpClientTransport.cs
   │  ├ NetworkThread.cs
   │  └ ReceivedDatagram.cs
   ├ Protocol/
   │  ├ ProtocolConstants.cs
   │  ├ ByteReader.cs
   │  ├ ByteWriter.cs
   │  ├ PacketDecoder.cs
   │  ├ PacketEncoder.cs
   │  └ Messages.cs
   ├ Prediction/
   │  ├ InputCommand.cs
   │  ├ InputHistory.cs
   │  ├ PredictedState.cs
   │  └ Reconciliation.cs
   ├ Interpolation/
   │  ├ SnapshotBuffer.cs
   │  └ RemoteInterpolator.cs
   └ UnityIntegration/
      ├ ZephyrClientBehaviour.cs
      ├ EntityViewRegistry.cs
      ├ NetworkEntityView.cs
      └ NetworkDebugOverlay.cs
```

## Threading Rules

- Network thread may receive UDP packets and enqueue byte arrays.
- Unity main thread decodes and applies gameplay/visual changes.
- Transform, GameObject, UI, and Unity API calls must happen on the main thread.
- First version may allocate moderately; optimize with `ArrayPool<byte>` after protocol is stable.

## Client Prediction Flow

Each local fixed Tick:

1. Sample input.
2. Create `InputCommand` with sequence and client Tick.
3. Save command in input history.
4. Apply local movement prediction immediately.
5. Send recent unconfirmed commands in `InputBundle`.

## Reconciliation Flow

When Snapshot arrives:

1. Decode server state.
2. Read `last_processed_input`.
3. Reset local logical state to authoritative state.
4. Remove acknowledged inputs from history.
5. Replay remaining inputs.
6. Compute prediction error.
7. Smooth visual transform if error is small/medium.
8. Snap logical state when error is large.

Suggested thresholds:

```text
error < 0.05m: ignore
0.05m <= error < 0.5m: smooth visual correction
error >= 0.5m: correct logical state immediately, visual catches up
```

## Remote Interpolation

Maintain Snapshot Buffer per remote entity:

```text
[tick 100, state A]
[tick 103, state B]
[tick 106, state C]
```

Render delayed time:

```text
render_tick = estimated_server_tick - interpolation_delay_ticks
```

Defaults:

```text
interpolation delay: 100ms
max extrapolation: 150ms
buffer capacity: 32 states
```

## Space Shooter Integration

Keep:

- scene and assets;
- visual effects;
- audio;
- UI;
- local presentation scripts that do not own network truth.

Replace:

- direct Transform-as-truth movement;
- client-side damage truth;
- client-side hit truth.

Add:

```text
ZephyrBootstrap
LocalPlayerInput
LocalPredictionController
RemoteEntityPresenter
ProjectilePresenter
NetworkDebugOverlay
```

## Debug Overlay Fields

Show these in demos:

```text
Connection State
RTT / Jitter / Loss
Client Tick / Server Tick
Snapshot Buffer Size
Last Snapshot ID
Last Confirmed Input
Prediction Error
Corrections Per Second
Bytes In / Bytes Out
Visible Entity Count
```

## Required Tests

- C# ByteWriter/Reader round trip.
- C# decodes C++ protocol vectors.
- C++ decodes C# protocol vectors.
- Input history ACK removal.
- Reconciliation replay order.
- Remote interpolation between two snapshots.
- Large prediction error correction.

```

---

# lag-compensation-combat/SKILL.md

```markdown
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

```

---

# testing-benchmark-metrics/SKILL.md

```markdown
---
name: testing-benchmark-metrics
description: Use when adding or reviewing ZephyrSync tests, GTest/CTest integration, protocol vectors, integration tests, Headless Bot, weak-network tests, benchmark design, CSV metrics, or performance reporting.
---

# Testing, Benchmark, and Metrics Skill

## Scope

Use this skill whenever writing tests, integration checks, benchmark tools, metrics exporters, or performance reports for ZephyrSync.

## Test Stack

Default:

```text
Unit tests: GTest
Test runner: CTest
Build: CMake Presets
Metrics output: CSV + run_metadata.json
Scripts: Bash + Python 3
```

## Test Rule

A module is not done until it has:

- at least one normal-path test;
- at least one error/boundary test;
- CMake integration;
- no invented performance numbers;
- deterministic seeds for randomized tests.

## Required Unit Test Areas

Base:

- sequence wrap;
- ring buffer overwrite;
- steady Tick conversion.

Protocol:

- ByteWriter/Reader round trip;
- PacketHeader encode/decode;
- invalid magic;
- unsupported version;
- truncated payload;
- varuint boundary;
- quantization boundaries.

Transport:

- ACK bitfield;
- duplicate packets;
- out-of-order packets;
- packet loss;
- `65535 -> 0` sequence wrap;
- RTT sampling.

Simulation:

- input deduplication;
- too-old input rejection;
- missing input fallback;
- fixed Tick movement.

Replication:

- Full Snapshot;
- Delta Snapshot;
- missing baseline recovery;
- Spawn/Update/Remove lifecycle;
- bandwidth deferral.

AOI:

- same-cell query;
- neighbor-cell query;
- cross-cell update;
- Enter/Stay/Leave;
- boundary hysteresis.

Lag compensation:

- exact Tick hit;
- interpolation hit;
- future Tick rejection;
- max rewind clamp;
- duplicate shot rejection.

## Protocol Vectors

Store fixed vectors:

```text
tests/protocol_vectors/input_bundle_v1.bin
tests/protocol_vectors/snapshot_full_v1.bin
tests/protocol_vectors/snapshot_delta_v1.bin
tests/protocol_vectors/connect_accept_v1.bin
```

Requirements:

- C++ encoding can be decoded by C#.
- C# encoding can be decoded by C++.
- Field interpretation must match exactly.

## Integration Tests

Prioritize:

```text
Case A: basic connection and disconnect cleanup
Case B: authoritative movement, client cannot teleport
Case C: weak network prediction at RTT 100ms / jitter 20ms / loss 3%
Case D: missing baseline recovery
Case E: AOI enter/leave edge behavior
Case F: lag compensation against scripted moving target
```

## Metrics Directory

```text
out/metrics/<run_id>/
├ server_summary.csv
├ tick_samples.csv
├ client_network.csv
├ replication.csv
├ aoi.csv
├ lag_compensation.csv
└ run_metadata.json
```

## run_metadata.json

Must include:

```text
git commit
build type
compiler
OS/kernel
CPU model
memory
client count
entity count
network impairment settings
duration
random seed
```

## Benchmark Priority

First priority:

- Full Snapshot vs Delta Snapshot bandwidth.
- AOI enabled/disabled bandwidth and candidate counts.
- Prediction error under 100ms RTT.

Second priority:

- 50/100/200 Bot clients Tick P95/P99.
- AOI query cost by entity count.
- Snapshot buffer underflow under loss.

Third priority:

- lag compensation hit consistency;
- reliable channel retransmission;
- 2-hour memory stability.

## Reporting Rules

- Do not fabricate percentages or QPS.
- State hardware and test parameters.
- Show average and P95/P99 when relevant.
- Change only one core variable per chart.
- Keep raw CSV and generated report both available.

```

---

# debugging-performance/SKILL.md

```markdown
---
name: debugging-performance
description: Use when diagnosing ZephyrSync build failures, runtime crashes, sanitizer reports, UDP connectivity problems, packet decode failures, Tick overruns, memory growth, or Linux/WSL2 performance issues.
---

# Debugging and Performance Skill

## Scope

Use this skill for diagnosing ZephyrSync failures in Linux / WSL2, including build errors, test failures, UDP issues, packet decode errors, crashes, memory growth, and performance bottlenecks.

## First Commands

Start with reproducible baseline commands:

```bash
cmake --preset linux-debug
cmake --build --preset linux-debug
ctest --preset linux-debug --output-on-failure
```

Then run the smallest failing executable directly.

## Build Debugging

Check:

```bash
cmake --version
ninja --version
${CXX:-c++} --version
echo "$VCPKG_ROOT"
cmake --preset linux-debug -LAH | grep -E 'CMAKE_|ZEPHYR_|VCPKG_'
```

Common issues:

- missing `VCPKG_ROOT`;
- wrong triplet;
- stale CMake cache;
- compiler mismatch;
- third-party dependency not installed;
- warning treated as error after adding new compiler flags.

Clean rebuild:

```bash
rm -rf out/build/linux-debug
cmake --preset linux-debug
cmake --build --preset linux-debug
```

## Runtime Debugging Tools

Use:

```bash
gdb --args ./out/build/linux-debug/apps/zephyr_server/zephyr_server --port 27020
lldb -- ./out/build/linux-debug/apps/zephyr_server/zephyr_server --port 27020
valgrind --leak-check=full ./out/build/linux-debug/apps/zephyr_server/zephyr_server --duration 30
strace -f -e trace=network ./out/build/linux-debug/apps/zephyr_server/zephyr_server --port 27020
```

## UDP Debugging

Check bind:

```bash
ss -lunp | grep 27020
```

Capture loopback UDP:

```bash
sudo tcpdump -i lo udp port 27020 -n -vv -X
```

Send a quick datagram:

```bash
echo "ping" | nc -u -w1 127.0.0.1 27020
```

If Unity is on Windows and server is in WSL2:

```bash
hostname -I | awk '{print $1}'
```

Try that IP from Unity if localhost forwarding fails.

## Packet Decode Failures

Inspect in this order:

1. datagram length <= 1200;
2. header has at least 22 bytes;
3. magic is `0x5A53`;
4. protocol version is supported;
5. `payload_bytes` equals actual payload length;
6. each MessageFrame length fits remaining payload;
7. enum values are known or safely skipped;
8. counts are below configured limits.

## Tick Overrun Debugging

Record:

- Tick duration;
- transport poll duration;
- input consumption duration;
- simulation duration;
- AOI duration;
- replication encode duration;
- send duration;
- catch-up tick count.

Only optimize after locating the highest P95/P99 contributor.

## Memory Growth Debugging

Check likely unbounded structures:

- SnapshotHistory;
- input queues;
- reliable pending messages;
- connection map;
- per-client metrics samples;
- packet trace buffers;
- historical lag compensation buffers.

Use ring buffers and capacity limits.

## Sanitizers

For debug builds, prefer:

```text
AddressSanitizer
UndefinedBehaviorSanitizer
```

Typical CMake flags:

```cmake
-fsanitize=address,undefined -fno-omit-frame-pointer
```

Do not enable sanitizers for third-party libraries unless explicitly needed.

## Performance Tools

Use:

```bash
perf stat ./out/build/linux-release/apps/zephyr_bot/zephyr_bot --clients 100 --duration 60
perf record -g ./out/build/linux-release/apps/zephyr_server/zephyr_server --duration 60
perf report
```

Use release or RelWithDebInfo builds for performance measurements, not sanitizer builds.

```

---

# context-switcher-skill-router/SKILL.md

```markdown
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

```
