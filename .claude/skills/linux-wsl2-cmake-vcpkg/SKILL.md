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
