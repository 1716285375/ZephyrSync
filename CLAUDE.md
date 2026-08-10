# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Identity

ZephyrSync is a **C++20 authoritative game-server state synchronization & lag compensation framework** for small-scale action/shooter games. It proves: server-authoritative tick simulation, client-side prediction/reconciliation, remote interpolation, Delta Snapshot/AOI bandwidth reduction, and lag-compensated hit detection — all backed by headless bot benchmarks.

Active branch: **`win-dev`** — Windows-first platform layer. POSIX/Linux code should not be introduced on this branch.

## Build & Test Commands

Build with CMake + MSVC on Windows. No CMake presets exist for Windows yet — configure directly:

```powershell
# Configure (from project root)
cmake -B out/build/msvc-debug -G "Visual Studio 17 2022" -DZEPHYR_BUILD_TESTS=ON

# Build
cmake --build out/build/msvc-debug

# Run all tests
ctest --test-dir out/build/msvc-debug --output-on-failure

# Run a single test binary
out\build\msvc-debug\test\framework\Release\zephyr_tests_platform.exe

# Run matching tests only
out\build\msvc-debug\test\framework\Release\zephyr_tests_platform.exe --gtest_filter="UdpSocket.*"

# Filter by test name via ctest
ctest --test-dir out/build/msvc-debug --output-on-failure -R "Platform"
```

Available test targets:

| Binary | Contents |
|---|---|
| `zephyr_tests_common` | SequenceNumber, dummy |
| `zephyr_tests_protocol` | ByteReader/Writer |
| `zephyr_tests_net` | AckTracker |
| `zephyr_tests_platform` | UdpSocket integration (bind→send→recv) |
| `zephyr_tests_simulation` | World, entity spawning |
| `zephyr_tests_replication` | Snapshot encode/decode |
| `zephyr_tests_aoi` | Uniform Grid |
| `zephyr_tests_lag_compensation` | History buffer, hit detection, tick mapping |

## Architecture

### Layered Dependency

```
server / client / robot    (applications)
  → framework/             (lag_compensation → aoi → replication → simulation → net → platform)
  → protocol/binary/       (protocol — framework-independent)
  → common/base/           (base types — no dependencies)
```

### Platform Layer (`framework/platform/`)

| Directory | Purpose |
|---|---|
| `socket/` | Windows socket primitives: SocketRuntime, NativeSocket, SocketError, Endpoint |
| `io/` | Async I/O service (IOCP/overlapped WSARecvFrom — skeleton) |
| `io/windows/` | IocpService, OverlappedContext (placeholder) |

**`socket/` types:**

| Type | File | Purpose |
|---|---|---|
| `SocketError` | `socket/socket_error.h` | `code` + `operation` + `message`. Static factories `from_last_error()` wraps `WSAGetLastError()`, `from_wsa_code()` wraps explicit codes. |
| `SocketRuntime` | `socket/socket_runtime.h` | Move-only RAII for `WSAStartup`/`WSACleanup`. Created via `static create() → Result<SocketRuntime, SocketError>`. |
| `NativeSocket` | `socket/native_socket.h` | Move-only RAII for `SOCKET`/`INVALID_SOCKET`/`closesocket`. Header-only. |
| `Endpoint` | `socket/endpoint.h` | IP+Port. Stores `sockaddr_in` privately — callers never touch Winsock address types. Public API: `ip_str()`, `port()`, `operator==`. |

### Net Layer (`framework/net/`)

| Type | File | Purpose |
|---|---|---|
| `UdpSocket` | `udp_socket.h` + `udp_socket_win.cpp` | Non-blocking UDP via `NativeSocket` + Winsock2. All fallible methods return `Result<T, SocketError>`: `create()`/`bind()` → `Result<Success, SocketError>`, `send_to()`/`recv_from()` → `Result<size_t, SocketError>`. |
| `AckTracker` | `ack_tracker.h` | Sliding window of received packet sequences with ACK bitfield. |
| `NetworkImpairment` | `network_impairment.h` | Simulated latency, jitter, packet loss for testing. |

### Result Pattern

```cpp
// common/base/result.h — std::variant-based Result<T, E>
// common::Success is an empty struct for void-returning operations.

// Usage:
auto r = socket.create();          // Result<Success, SocketError>
if (r.is_err()) { /* handle r.error() */ }

auto r = socket.send_to(ep, data); // Result<size_t, SocketError>
if (r.is_ok()) { size_t n = r.value(); }
```

### Module Map

```
common/base/            Fundamental types, time, sequence numbers, Result<T,E>, Success
framework/platform/
  socket/               Windows socket primitives: SocketRuntime, NativeSocket, SocketError, Endpoint
  io/                   Async I/O service (IOCP skeleton)
    windows/            IocpService placeholder
framework/net/          UDP (non-blocking Winsock2), ACK tracker, network impairment
framework/session/      Session, SessionManager, NetworkShard (skeleton)
framework/game/         GameModule, GameContext (skeleton)
framework/simulation/   Fixed 60 Hz tick loop, World, entity management, input buffering
framework/replication/  Per-client Snapshot history, Delta encoding with baseline
framework/aoi/          Uniform Grid (10m cells), Enter/Stay/Leave sets, hysteresis
framework/lag_compensation/  Ring buffer of historical states (250ms window), hit detection
framework/metrics/      CSV export, tick duration tracking, per-client network stats
protocol/binary/        PacketHeader (22 bytes), MessageFrame, ByteReader/Writer,
                        explicit Little Endian serialization — no raw struct sendto()
sdk/csharp/             Unity C# UDP SDK
server/                 Game server executable (zephyr_server)
client/                 Test client executable (zephyr_client)
robot/                  Headless bot executable (zephyr_robot)
examples/
  space_shooter/        Unity Space Shooter example (skeleton)
  boss_room/            Boss Room slice example (skeleton)
```

### Data Flow

```
Unity Client (input only) → UDP InputBundle
  → C++ Server fixed 60Hz tick (authoritative simulation)
  → AOI + replication produces Snapshot (20Hz)
  → UDP Snapshot → Unity Client
  → Client: local prediction → reconcile against server state → remote interpolation
```

### Key Numbers

| Parameter | Value |
|---|---|
| Simulation tick | 60 Hz |
| Snapshot rate | 20 Hz |
| History buffer | 60 Hz, 32 ticks retained |
| Max datagram | 1200 bytes |
| Bandwidth budget | 64 KB/s/client |
| AOI cell | 10m x 10m |
| AOI enter/exit radius | 20m / 24m |
| Lag compensation window | 250ms |
| Default port | 27020 |

## Code Conventions

- **Types/classes/enums**: `PascalCase` — `SnapshotHistory`, `DecodeError`
- **Functions/variables**: `snake_case` — `encode_snapshot`, `socket_fd_`
- **Members**: trailing underscore — `socket_fd_`, `running_`
- **Constants**: `kPascalCase` — `kMaxDatagramBytes`, `kProtocolMagic`
- **Macros**: `ZEPHYR_UPPER_CASE` — `ZEPHYR_ASSERT`
- **Files**: `snake_case` — `udp_socket.cpp`
- **Namespaces**: `zephyr::platform`, `zephyr::net`, `zephyr::simulation`
- **Standard types**: `std::span<const std::byte>`, `std::byte`, fixed-width integers (`int32_t`, `uint16_t`), `std::chrono::steady_clock`
- **Protocol**: explicit Little Endian read/write functions only — never cast struct pointers to byte buffers
- **Errors**: `Result<T, E>` for fallible operations; no exceptions in hot paths
- **Windows APIs**: `WinSock2.h` + `WS2tcpip.h`. Link `ws2_32`. Use `SOCKET`/`INVALID_SOCKET`/`SOCKET_ERROR`.

## Hard Boundaries

**Never introduce on `win-dev`**: POSIX headers (`sys/socket.h`, `netinet/in.h`, `unistd.h`, `fcntl.h`), Linux-only APIs (`epoll`, `poll`), `#ifdef _WIN32` guards in application code (use separate `*_win.cpp` files instead).

**Never introduce by default**: Protobuf for high-frequency Snapshot, Redis/MySQL/database persistence, full MMO distributed architecture, Unity Rigidbody/PhysX as authoritative, premature multi-threading (MVP is single-threaded poll loop), client-submitted position/health/damage/hit results.

**Performance claims require benchmark data** — never invent percentages.

## Context Switching System

Run `scripts/context-switcher.sh` before starting a new module to load relevant `docs/context/*.md` into the managed block below:

```bash
./scripts/context-switcher.sh "implementing Windows UDP ACK and RTT"
./scripts/context-switcher.sh --dry-run "Delta Snapshot AOI"  # preview only
./scripts/context-switcher.sh --clean                          # remove managed block
```

<!-- ZEPHYRSYNC_CONTEXT_BEGIN -->

# ZephyrSync 自动上下文

> 由 `./context-switcher.sh` 自动生成。你可以手动编辑本文件其他区域，但不要手改本块。

@./docs/context/project-overview.md

<!-- ZEPHYRSYNC_CONTEXT_END -->
