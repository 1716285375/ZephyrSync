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
