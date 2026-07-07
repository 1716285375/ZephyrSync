#pragma once

#include "zephyr/protocol/messages.hpp"

#include <cstdint>
#include <cstddef>
#include <cstring>
#include <span>

namespace zephyr::protocol {

class ByteWriter {
public:
    explicit ByteWriter(std::span<std::byte> buffer) noexcept
        : buffer_(buffer), cursor_(0) {}

    [[nodiscard]] std::size_t written() const noexcept { return cursor_; }
    [[nodiscard]] std::size_t remaining() const noexcept { return buffer_.size() - cursor_; }
    [[nodiscard]] std::span<const std::byte> data() const noexcept {
        return buffer_.subspan(0, cursor_);
    }
    [[nodiscard]] std::span<std::byte> tail() noexcept {
        return buffer_.subspan(cursor_);
    }

    bool write_u8(std::uint8_t v) noexcept {
        if (remaining() < 1) return false;
        buffer_[cursor_++] = static_cast<std::byte>(v);
        return true;
    }

    bool write_u16(std::uint16_t v) noexcept {
        if (remaining() < 2) return false;
        buffer_[cursor_]     = static_cast<std::byte>(v & 0xFF);
        buffer_[cursor_ + 1] = static_cast<std::byte>((v >> 8) & 0xFF);
        cursor_ += 2;
        return true;
    }

    bool write_u32(std::uint32_t v) noexcept {
        if (remaining() < 4) return false;
        buffer_[cursor_]     = static_cast<std::byte>(v & 0xFF);
        buffer_[cursor_ + 1] = static_cast<std::byte>((v >> 8) & 0xFF);
        buffer_[cursor_ + 2] = static_cast<std::byte>((v >> 16) & 0xFF);
        buffer_[cursor_ + 3] = static_cast<std::byte>((v >> 24) & 0xFF);
        cursor_ += 4;
        return true;
    }

    bool write_bytes(std::span<const std::byte> data) noexcept {
        if (remaining() < data.size()) return false;
        std::memcpy(buffer_.data() + cursor_, data.data(), data.size());
        cursor_ += data.size();
        return true;
    }

    bool write_header(const struct PacketHeader& hdr) noexcept {
        std::size_t start = cursor_;
        if (!write_u16(hdr.magic)) return false;
        if (!write_u8(hdr.protocol_version)) return false;
        if (!write_u8(hdr.packet_flags)) return false;
        if (!write_u32(hdr.session_id)) return false;
        if (!write_u16(hdr.packet_sequence)) return false;
        if (!write_u16(hdr.ack_sequence)) return false;
        if (!write_u32(hdr.ack_bits)) return false;
        if (!write_u32(hdr.sender_tick)) return false;
        if (!write_u16(hdr.payload_bytes)) return false;
        return cursor_ - start == PacketHeader::encoded_size;
    }

    bool write_frame(const struct MessageFrame& frame) noexcept {
        std::size_t start = cursor_;
        if (!write_u8(frame.message_type)) return false;
        if (!write_u8(frame.channel)) return false;
        if (!write_u8(frame.message_flags)) return false;
        if (!write_u8(frame.reserved)) return false;
        if (!write_u16(frame.message_sequence)) return false;
        if (!write_u16(frame.body_bytes)) return false;
        return cursor_ - start == MessageFrame::header_size;
    }

private:
    std::span<std::byte> buffer_;
    std::size_t cursor_;
};

}  // namespace zephyr::protocol
