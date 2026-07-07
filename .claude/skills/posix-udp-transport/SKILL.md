---
name: posix-udp-transport
description: Use when implementing ZephyrSync UDP sockets, non-blocking network I/O, connection state, packet sequencing, ACK bitfields, RTT/RTO, impairment simulation, or Linux socket debugging.
---

# POSIX UDP Transport Skill

## Scope

Use this skill for `core/transport`, `core/platform/linux`, packet I/O, UDP debugging, ACK/RTT, and network impairment simulation.

## Default Transport Choice

MVP uses Linux POSIX UDP sockets:

- `socket(AF_INET, SOCK_DGRAM, 0)`;
- `bind`;
- `sendto`;
- `recvfrom`;
- `fcntl(fd, F_SETFL, O_NONBLOCK)`;
- `poll` for MVP event polling;
- `close` for cleanup;
- `errno` handling for `EAGAIN`, `EWOULDBLOCK`, `EINTR`.

Use IPv4 first. IPv6 is a later extension.

## RAII File Descriptor Wrapper

Use a small RAII wrapper for socket descriptors:

```cpp
class UniqueFd {
public:
    UniqueFd() noexcept = default;
    explicit UniqueFd(int fd) noexcept;
    ~UniqueFd();

    UniqueFd(const UniqueFd&) = delete;
    UniqueFd& operator=(const UniqueFd&) = delete;

    UniqueFd(UniqueFd&& other) noexcept;
    UniqueFd& operator=(UniqueFd&& other) noexcept;

    [[nodiscard]] int get() const noexcept;
    [[nodiscard]] bool valid() const noexcept;
    int release() noexcept;
    void reset(int fd = -1) noexcept;

private:
    int fd_ = -1;
};
```

## Datagram Size

```cpp
constexpr std::size_t kMaxDatagramBytes = 1200;
```

Rules:

- Do not exceed 1200 bytes for normal datagrams.
- Do not rely on IP fragmentation.
- Reject oversized inbound packets.
- Truncate or defer low-priority Snapshot entities when budget is exceeded.

## Endpoint Representation

Endpoint should be value-type friendly:

```cpp
struct Endpoint {
    std::uint32_t ipv4_address_be; // network byte order
    std::uint16_t port_be;         // network byte order
};
```

or wrap `sockaddr_in` internally while exposing safe constructors and formatting helpers.

## Non-blocking Receive Loop

Polling pattern:

```text
poll fd with timeout 0 or small timeout
while recvfrom succeeds:
    validate datagram size
    emit TransportEvent
if recvfrom fails with EAGAIN/EWOULDBLOCK:
    stop reading for now
if EINTR:
    retry
otherwise:
    record socket error
```

Never spin forever on persistent errors.

## Sequence and ACK

Packet sequence uses `uint16_t` and wraps.

```cpp
constexpr bool sequence_more_recent(std::uint16_t a, std::uint16_t b) noexcept {
    return static_cast<std::int16_t>(a - b) > 0;
}
```

ACK semantics:

```text
ack_sequence: most recent received packet sequence
ack_bits bit 0: ack_sequence - 1
ack_bits bit 1: ack_sequence - 2
...
ack_bits bit 31: ack_sequence - 32
```

Tests must cover:

- continuous sequence;
- packet loss;
- duplicate packet;
- out-of-order packet;
- `65535 -> 0` wrap.

## RTT / RTO

Record send time per packet sequence. When ACKed:

```text
sample_rtt = now - send_time
smoothed_rtt = lerp(smoothed_rtt, sample_rtt, 0.1)
rtt_variance = lerp(rtt_variance, abs(sample_rtt - smoothed_rtt), 0.1)
rto = clamp(smoothed_rtt + 4 * rtt_variance, 100ms, 2000ms)
```

This is an engineering starting point, not a guaranteed final formula.

## Connection State

MVP state machine:

```text
Disconnected
  -> Challenging
  -> Connected
  -> Closing
  -> Disconnected
```

Timeout defaults:

```text
handshake retry: 250ms
handshake max wait: 3s
keepalive interval: 1s
connection timeout: 10s
server port: 27020
```

## Network Impairment Layer

Implement in the project, not with Linux `tc netem`, so tests are reproducible:

```text
latency_ms
jitter_ms
packet_loss
duplicate_rate
reorder_rate
random_seed
```

All random tests must allow fixed seeds.

## Debug Commands

```bash
ss -lunp | grep 27020
tcpdump -i lo udp port 27020 -n -vv
nc -u 127.0.0.1 27020
strace -f -e trace=network ./out/build/linux-debug/apps/zephyr_server/zephyr_server
```

## Avoid in MVP

- epoll abstraction before poll works;
- multithreaded receive queues before single-thread correctness;
- full reliable UDP before Input/Snapshot loop;
- compression, encryption, congestion control, or fragmentation before core sync is measurable.
