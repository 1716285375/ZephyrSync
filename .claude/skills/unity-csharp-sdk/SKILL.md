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
