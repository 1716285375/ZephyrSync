#pragma once

#include "zephyr/protocol/messages.hpp"

#include <cstdint>
#include <cstddef>
#include <cstring>
#include <span>

namespace zephyr::protocol {

class ByteReader {
public:
    explicit ByteReader(std::span<const std::byte> buffer) noexcept
        : buffer_(buffer), cursor_(0) {}

    [[nodiscard]] std::size_t position() const noexcept { return cursor_; }
    [[nodiscard]] std::size_t remaining() const noexcept { return buffer_.size() - cursor_; }
    [[nodiscard]] std::span<const std::byte> tail() const noexcept {
        return buffer_.subspan(cursor_);
    }

    bool read_u8(std::uint8_t& v) noexcept {
        if (remaining() < 1) return false;
        v = static_cast<std::uint8_t>(buffer_[cursor_++]);
        return true;
    }

    bool read_u16(std::uint16_t& v) noexcept {
        if (remaining() < 2) return false;
        v = static_cast<std::uint16_t>(buffer_[cursor_])
          | (static_cast<std::uint16_t>(buffer_[cursor_ + 1]) << 8);
        cursor_ += 2;
        return true;
    }

    bool read_u32(std::uint32_t& v) noexcept {
        if (remaining() < 4) return false;
        v = static_cast<std::uint32_t>(buffer_[cursor_])
          | (static_cast<std::uint32_t>(buffer_[cursor_ + 1]) << 8)
          | (static_cast<std::uint32_t>(buffer_[cursor_ + 2]) << 16)
          | (static_cast<std::uint32_t>(buffer_[cursor_ + 3]) << 24);
        cursor_ += 4;
        return true;
    }

    bool read_bytes(std::span<std::byte> out) noexcept {
        if (remaining() < out.size()) return false;
        std::memcpy(out.data(), buffer_.data() + cursor_, out.size());
        cursor_ += out.size();
        return true;
    }

    bool read_header(struct PacketHeader& hdr) noexcept {
        std::size_t start = cursor_;
        if (!read_u16(hdr.magic)) return false;
        if (!read_u8(hdr.protocol_version)) return false;
        if (!read_u8(hdr.packet_flags)) return false;
        if (!read_u32(hdr.session_id)) return false;
        if (!read_u16(hdr.packet_sequence)) return false;
        if (!read_u16(hdr.ack_sequence)) return false;
        if (!read_u32(hdr.ack_bits)) return false;
        if (!read_u32(hdr.sender_tick)) return false;
        if (!read_u16(hdr.payload_bytes)) return false;
        return cursor_ - start == PacketHeader::encoded_size;
    }

    bool read_frame(struct MessageFrame& frame) noexcept {
        std::size_t start = cursor_;
        if (!read_u8(frame.message_type)) return false;
        if (!read_u8(frame.channel)) return false;
        if (!read_u8(frame.message_flags)) return false;
        if (!read_u8(frame.reserved)) return false;
        if (!read_u16(frame.message_sequence)) return false;
        if (!read_u16(frame.body_bytes)) return false;
        return cursor_ - start == MessageFrame::header_size;
    }

    bool skip(std::size_t bytes) noexcept {
        if (remaining() < bytes) return false;
        cursor_ += bytes;
        return true;
    }

private:
    std::span<const std::byte> buffer_;
    std::size_t cursor_;
};

}  // namespace zephyr::protocol
