# Transport：POSIX UDP 上下文

## 目标

MVP 使用 **非阻塞 POSIX UDP + 单线程轮询**，先保证同步闭环正确，再考虑 epoll、多线程或 GameNetworkingSockets。

## 文件建议

```text
core/platform/linux/socket_runtime.hpp
core/platform/linux/socket_runtime.cpp
core/transport/endpoint.hpp
core/transport/udp_socket.hpp
core/transport/udp_socket.cpp
core/transport/udp_lite_transport.hpp
core/transport/udp_lite_transport.cpp
core/transport/connection.hpp
core/transport/ack_tracker.hpp
core/transport/reliable_channel.hpp
core/transport/network_impairment.hpp
```

Linux 下不需要 Winsock 生命周期类，但可以保留轻量平台初始化接口，方便跨平台：

```cpp
class SocketRuntime {
public:
    SocketRuntime() = default;
    ~SocketRuntime() = default;
};
```

## UDP Socket 要求

MVP 使用：

- IPv4；
- `socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP)`；
- `bind`；
- `sendto`；
- `recvfrom`；
- `fcntl(fd, F_SETFL, O_NONBLOCK)`；
- `poll` 或循环读取直到 `EAGAIN/EWOULDBLOCK`；
- `close` 关闭 fd；
- 默认端口 `27020`。

## 错误处理原则

网络热路径不抛异常，返回明确错误：

```cpp
enum class SocketError {
    None,
    WouldBlock,
    Interrupted,
    InvalidAddress,
    BindFailed,
    SendFailed,
    ReceiveFailed,
    Closed
};
```

处理规则：

- `EAGAIN` / `EWOULDBLOCK`：本轮没有数据，不算错误；
- `EINTR`：允许重试；
- 其他错误：记录受限频率日志并返回错误码；
- 任何外部输入包必须先验证长度再解析。

## MTU 策略

```cpp
constexpr std::size_t kMaxDatagramBytes = 1200;
```

原则：

- 高频 Snapshot 不依赖 IP 分片；
- 超预算实体按优先级延迟发送；
- 单个 UDP 包解析上限固定；
- 不接受超过配置上限的数据包。

## ACK 语义

```text
packet_sequence: 当前包序号，uint16
ack_sequence: 最近收到的包序号
ack_bits bit 0: ack_sequence - 1
ack_bits bit 1: ack_sequence - 2
...
ack_bits bit 31: ack_sequence - 32
```

序列号比较：

```cpp
constexpr bool sequence_more_recent(std::uint16_t a, std::uint16_t b) noexcept {
    return static_cast<std::int16_t>(a - b) > 0;
}
```

必须测试：

- 连续序列；
- 丢包；
- 乱序；
- 重复包；
- `65535 → 0` 回绕。

## 网络劣化层

不要依赖 Linux `tc netem` 作为唯一测试方式。Transport 上层实现：

```text
NetworkImpairment
├ latency_ms
├ jitter_ms
├ packet_loss
├ packet_reorder
├ duplicate_rate
└ random_seed
```

所有随机测试必须支持固定 seed。

## 演进路径

```text
MVP:
非阻塞 UDP + poll + 单模拟线程

阶段二:
网络接收线程 + 无锁队列
编码 / AOI 可任务化

阶段三:
epoll 或 asio 后端
Gateway 与 Battle Server 拆分
GameNetworkingSockets 可选对照
```
