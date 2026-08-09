# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Identity

ZephyrSync is a **C++20 authoritative game-server state synchronization & lag compensation framework** for small-scale action/shooter games. It proves: server-authoritative tick simulation, client-side prediction/reconciliation, remote interpolation, Delta Snapshot/AOI bandwidth reduction, and lag-compensated hit detection — all backed by headless bot benchmarks.

Target environment: **Linux / WSL2**, POSIX UDP, CMake + Ninja (`x64-linux`). GTest is fetched via CMake `FetchContent` — no system packages or vcpkg required. (A `vcpkg.json` exists for future dependency management but no preset wires it in yet.) Unity clients connect via a C# UDP SDK (no C++ DLL).

## Build & Test Commands

All build commands must be run **inside WSL2** (not from Windows/Git Bash — the UNC path `\\wsl.localhost\...` breaks CMake's CMD-based link steps). Enter WSL2 first or prefix commands with `wsl -d Ubuntu-24.04 -- bash -c "..."`.

```bash
# Enter WSL2 and build
wsl -d Ubuntu-24.04
cd /home/jie/zz/cpp/project/ZephyrSync

# Configure and build (GCC Debug)
cmake --preset linux-gcc-debug
cmake --build --preset linux-gcc-debug

# Run tests
ctest --preset linux-gcc-debug --output-on-failure

# Clang preset (may need libstdc++-13-dev first time)
sudo apt install -y libstdc++-13-dev
cmake --preset linux-clang-debug
cmake --build --preset linux-clang-debug
ctest --preset linux-clang-debug --output-on-failure

# Sanitizer builds
cmake --preset linux-asan
cmake --build --preset linux-asan
ctest --preset linux-asan --output-on-failure

cmake --preset linux-ubsan
cmake --build --preset linux-ubsan
ctest --preset linux-ubsan --output-on-failure

# Release build
cmake --preset linux-gcc-release
cmake --build --preset linux-gcc-release

# Run server
./out/build/linux-gcc-debug/server/zephyr_server
```

Presets available: `linux-gcc-debug`, `linux-gcc-release`, `linux-clang-debug`, `linux-asan`, `linux-ubsan`.

### Running Individual Tests

Test binaries are at `out/build/<preset>/test/<domain>/zephyr_tests_<module>`. Use `--gtest_filter` to run specific test cases, or `ctest -R` to filter by binary name:

```bash
# Run a single test binary directly
./out/build/linux-gcc-debug/test/framework/zephyr_tests_net

# Run matching test cases only
./out/build/linux-gcc-debug/test/framework/zephyr_tests_net --gtest_filter="AckTracker.*"

# Filter by test binary name via ctest
ctest --preset linux-gcc-debug --output-on-failure -R "zephyr_tests_net"
```

## Architecture

Libraries are header-only — changes to headers trigger broad rebuilds. The project follows a traditional game-server layered structure.

### Layered Dependency

```
server / client / robot    (applications)
  → framework/             (combat → aoi → replication → simulation → net → platform)
  → protocol/binary/       (protocol — framework-independent)
  → common/base/           (base types — no dependencies)
```

### Module Map

```
common/base/            Fundamental types, time, sequence numbers, Result<T,E>
framework/platform/     OS abstraction layer (POSIX/Win/macOS)
framework/net/          Non-blocking UDP, ACK tracker, RTT, connection state,
                        network impairment (latency/jitter/loss)
framework/simulation/   Fixed 60 Hz tick loop, World, entity management,
                        input buffering, authoritative movement
framework/replication/  Per-client Snapshot history, Delta encoding with baseline,
                        changed-mask, quantization, bandwidth budget, keyframes
framework/aoi/          Uniform Grid (10m cells), Enter/Stay/Leave sets, hysteresis
                        (enter 20m, exit 24m), priority scoring for bandwidth
framework/combat/       Ring buffer of historical collision states (250ms window),
                        client-tick→server-tick mapping, authoritative hit detection
framework/metrics/      CSV export, tick duration tracking, per-client network stats
protocol/binary/        PacketHeader (22 bytes), MessageFrame, ByteReader/Writer,
                        Little Endian explicit serialization — no raw struct sendto()
sdk/csharp/             Unity C# UDP SDK (transport, protocol codec, entity state)
server/                 Game server executable (zephyr_server)
client/                 Test client executable (zephyr_client)
robot/                  Headless bot executable (zephyr_robot)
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
| AOI cell | 10m × 10m |
| AOI enter/exit radius | 20m / 24m |
| Lag compensation window | 250ms |
| Default port | 27020 |

### Development Order (9 milestones)

```
M0: Build baseline (CMakePresets, vcpkg, GTest, empty zephyr_server)
M1: UDP + protocol minimum loop (socket, PacketHeader, ByteReader/Writer, ping/pong)
M2: Authoritative movement + full snapshot (fixed tick, World, InputBundle, 20Hz snapshots)
M3: Unity Space Shooter integration (C# transport, protocol, entity views)
M4: Prediction, reconciliation & interpolation
M5: Delta snapshot + reliable ordered messages
M6: AOI + bandwidth budget
M7: Shooting + lag compensation
M8: Headless bots, network impairment, CSV metrics, benchmark reports
M9: Boss Room Slice (extract a second demo to prove framework generality)
```

## Code Conventions

- **Types/classes/enums**: `PascalCase` — `SnapshotHistory`, `DecodeError`
- **Functions/variables**: `snake_case` — `encode_snapshot`, `socket_fd_`
- **Members**: trailing underscore — `socket_fd_`, `running_`
- **Constants**: `kPascalCase` — `kMaxDatagramBytes`, `kProtocolMagic`
- **Macros**: `ZEPHYR_UPPER_CASE` — `ZEPHYR_ASSERT`
- **Files**: `snake_case` — `udp_socket.cpp`
- **Namespaces**: `zephyr::transport`, `zephyr::simulation`
- Prefer `std::span<const std::byte>`, `std::byte`, fixed-width integers, `std::chrono::steady_clock`
- Protocol: explicit Little Endian read/write functions only — never cast struct pointers to byte buffers
- Hot-path errors return `Result<T, E>` or `bool` + output param; no exceptions in packet decoding
- No `#pragma pack`, no raw struct `sendto()`, no assumption about host endianness

## Hard Boundaries

**Never introduce by default**: Windows/Winsock/MSVC APIs, Protobuf for high-frequency Snapshot, Redis/MySQL/database persistence, full MMO distributed architecture, Unity Rigidbody/PhysX as authoritative, premature multi-threading (MVP is single-threaded poll loop), client-submitted position/health/damage/hit results.

**Performance claims require benchmark data** — never invent percentages.

## Context Switching System

The `scripts/context-switcher.sh` script dynamically loads relevant `docs/context/*.md` files into the managed block below based on the current git branch and query keywords. Run it before starting a new module:

```bash
./scripts/context-switcher.sh "implementing POSIX UDP ACK and RTT"
./scripts/context-switcher.sh --dry-run "Delta Snapshot AOI"  # preview only
./scripts/context-switcher.sh --clean                          # remove managed block
```

<!-- ZEPHYRSYNC_CONTEXT_BEGIN -->

# ZephyrSync 自动上下文

> 由 `./context-switcher.sh` 自动生成。你可以手动编辑本文件其他区域，但不要手改本块。

@./docs/context/project-overview.md
@./docs/context/linux-wsl2-dev.md

<!-- ZEPHYRSYNC_CONTEXT_END -->
