# Protocol：网络协议上下文

## 原则

高频同步链路使用自定义二进制协议，不使用 Protobuf 作为 Snapshot 主链路。

原因：

- 精确控制字段位数；
- 控制 MTU 与单包大小；
- 支持 Delta changed mask；
- 支持位置、速度、旋转量化；
- 避免热路径额外分配。

Protobuf 只可能用于低频配置或业务消息。

## 字节序

协议统一使用 **Little Endian**。C++ 和 C# 都必须通过显式函数读写，不允许结构体直接 `sendto()`。

## PacketHeader

```text
magic               uint16   0x5A53
protocol_version    uint8
packet_flags        uint8
session_id          uint32
packet_sequence     uint16
ack_sequence        uint16
ack_bits            uint32
sender_tick         uint32
payload_bytes       uint16
```

总长度：22 bytes。

```cpp
constexpr std::uint16_t kProtocolMagic = 0x5A53;
constexpr std::uint8_t kProtocolVersion = 1;
```

## MessageFrame

```text
message_type        uint8
channel             uint8
message_flags       uint8
reserved            uint8
message_sequence    uint16
body_bytes          uint16
body                byte[body_bytes]
```

每个包可聚合多条 MessageFrame，但总大小不得超过 1200 bytes。

## MessageType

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
    ServerEvent = 13
};
```

## InputBundle

客户端每次网络发送周期携带最近 1～4 条未确认输入，降低丢包影响。

```text
latest_client_tick          uint32
latest_snapshot_ack         uint16
command_count               uint8
commands[command_count]
```

单条输入：

```text
input_sequence              uint16
client_tick                 uint32
move_x                      int8
move_y                      int8
aim_angle                   uint16
buttons                     uint16
```

约束：

- `move_x/move_y ∈ [-127, 127]`；
- `aim_angle` 映射 `[0, 65535] → [0°, 360°)`；
- 服务端按 `input_sequence` 去重；
- 每个客户端每 Tick 最多消费一条输入；
- 旧输入和未来输入都必须限制窗口。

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

`baseline_id = 0xFFFF` 表示全量关键帧。

## EntityState

```cpp
struct EntityState {
    std::uint32_t entity_id;
    std::uint16_t prefab_id;
    float position_x;
    float position_y;
    float velocity_x;
    float velocity_y;
    float rotation_deg;
    std::uint16_t health;
    std::uint16_t state_flags;
};
```

## 量化规则

位置：

```text
range: [-1024m, 1023.96875m]
precision: 1/32m
storage: int16
encoded = round(clamp(value, min, max) * 32)
decoded = encoded / 32.0
```

速度：

```text
range: [-64m/s, 63.984375m/s]
precision: 1/64m/s
storage: int16
```

旋转：

```text
uint16 0     → 0°
uint16 65535 → 接近 360°
```

## 协议测试向量

保存到：

```text
tests/protocol_vectors/
├ input_bundle_v1.bin
├ snapshot_full_v1.bin
├ snapshot_delta_v1.bin
└ connect_accept_v1.bin
```

要求：

- C++ 编码 → C# 解码通过；
- C# 编码 → C++ 解码通过；
- 字段解释完全一致；
- 任意长度错误不得越界读取。
