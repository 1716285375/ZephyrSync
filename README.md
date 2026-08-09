# ZephyrSync

C++20 authoritative game-server state synchronization & lag compensation framework for small-scale action/shooter games.

## Features

- **Server-authoritative** fixed 60 Hz tick simulation
- **Client-side prediction & reconciliation** (C# Unity SDK)
- **Remote interpolation** for smooth multiplayer
- **Delta snapshot** with baseline recovery for bandwidth efficiency
- **AOI** (Area of Interest) uniform grid with hysteresis
- **Lag-compensated** hit detection via historical state rewind
- **Headless bot** benchmarking with CSV metrics export

## Architecture

```
common/         Base types — Result<T,E>, SequenceNumber, TimeTypes
protocol/       Binary protocol codec — PacketHeader, MessageFrame, ByteReader/Writer
framework/      Game server framework
  platform/     OS abstraction (POSIX/Win/macOS)
  net/          Non-blocking UDP, ACK tracker, RTT, network impairment
  simulation/   Fixed tick loop, World, Entity, input buffering
  replication/  Snapshot history, delta encoding, quantization, bandwidth budget
  aoi/          Uniform Grid, interest management, priority scheduling
  combat/       Lag compensation, hit detection, tick mapping
  metrics/      CSV export, tick stats, per-client network metrics
server/         Game server executable
client/         Test client
robot/          Headless bot for load testing
sdk/csharp/     Unity C# client SDK
```

Dependency chain: `common → protocol → framework (platform → net → simulation → replication → aoi → combat → metrics) → server/client/robot`

## Quick Start

### Linux / WSL2

```bash
# Prerequisites
sudo apt install -y build-essential cmake ninja-build gcc g++

# Build
cmake --preset linux-gcc-debug
cmake --build --preset linux-gcc-debug

# Run tests
ctest --preset linux-gcc-debug --output-on-failure

# Start server
./out/build/linux-gcc-debug/server/zephyr_server
```

### Windows

```powershell
# Prerequisites: Visual Studio 2022, CMake 3.28+

# Build (MSVC)
cmake --preset windows-msvc-debug   # future preset
cmake --build --preset windows-msvc-debug
```

### macOS

```bash
# Prerequisites: Xcode CLT, cmake
brew install cmake ninja

# Build
cmake --preset macos-clang-debug    # future preset
cmake --build --preset macos-clang-debug
```

## Key Parameters

| Parameter | Value |
|---|---|
| Simulation tick | 60 Hz |
| Snapshot rate | 20 Hz |
| Max datagram | 1200 bytes |
| Bandwidth budget | 64 KB/s/client |
| AOI cell | 10m x 10m |
| Lag compensation window | 250ms |
| Default port | 27020 |

## Development Milestones

- [x] M0: Build baseline (CMakePresets, GTest, project scaffold)
- [x] M1: UDP + protocol minimum loop (socket, PacketHeader, ping/pong)
- [x] M2: Authoritative movement + full snapshot (tick, World, InputBundle)
- [ ] M3: Unity Space Shooter integration
- [ ] M4: Prediction, reconciliation & interpolation
- [ ] M5: Delta snapshot + reliable ordered messages
- [x] M6: AOI + bandwidth budget
- [x] M7: Shooting + lag compensation
- [x] M8: Headless bots, network impairment, CSV metrics
- [ ] M9: Boss Room Slice (second demo)

## License

MIT
