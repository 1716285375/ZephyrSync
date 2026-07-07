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
