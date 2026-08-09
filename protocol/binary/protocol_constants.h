#pragma once

#include <cstdint>

namespace zephyr::protocol {

constexpr std::uint16_t kProtocolMagic = 0x5A53;
constexpr std::uint8_t kProtocolVersion = 1;
constexpr std::size_t kPacketHeaderSize = 22;
constexpr std::size_t kMaxPayloadBytes = 1178;  // 1200 - 22

enum class MessageType : std::uint8_t {
    ConnectRequest   = 1,
    ConnectChallenge = 2,
    ConnectConfirm   = 3,
    ConnectAccept    = 4,
    Disconnect       = 5,
    KeepAlive        = 6,
    Ping             = 7,
    Pong             = 8,
    InputBundle      = 9,
    Snapshot         = 10,
    SnapshotAck      = 11,
    FireCommand      = 12,
    ServerEvent      = 13,
};

}  // namespace zephyr::protocol
