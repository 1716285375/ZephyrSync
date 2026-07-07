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
