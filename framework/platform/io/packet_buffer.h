#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace zephyr::platform::io {

/// Owned byte buffer for UDP datagrams.
///
/// Carries the raw bytes for one send or receive operation.
/// Does NOT know about WSABUF / OVERLAPPED / IOCP — those belong
/// in the Windows backend.
class PacketBuffer {
public:
    explicit PacketBuffer(std::size_t capacity)
        : data_(capacity), size_(0) {}

    PacketBuffer() = default;
    PacketBuffer(PacketBuffer&&) = default;
    PacketBuffer& operator=(PacketBuffer&&) = default;

    [[nodiscard]] std::byte* data() noexcept { return data_.data(); }
    [[nodiscard]] const std::byte* data() const noexcept {
        return data_.data();
    }

    [[nodiscard]] std::size_t size() const noexcept { return size_; }
    [[nodiscard]] std::size_t capacity() const noexcept {
        return data_.size();
    }

    void set_size(std::size_t n) noexcept { size_ = n; }

    /// Reset logical size — underlying capacity is preserved.
    void clear() noexcept { size_ = 0; }

    /// View of the valid data region.
    [[nodiscard]] std::span<std::byte> span() noexcept {
        return std::span<std::byte>(data_.data(), size_);
    }
    [[nodiscard]] std::span<const std::byte> span() const noexcept {
        return std::span<const std::byte>(data_.data(), size_);
    }

    /// Copy bytes into the buffer and set size.
    void copy_from(std::span<const std::byte> src) {
        if (src.size() <= data_.size()) {
            std::memcpy(data_.data(), src.data(), src.size());
            size_ = src.size();
        }
    }

private:
    std::vector<std::byte> data_;
    std::size_t size_ = 0;
};

}  // namespace zephyr::platform::io
