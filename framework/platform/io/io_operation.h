#pragma once

#include <cstdint>

namespace zephyr::platform::io {

/// Describes what an in-flight asynchronous I/O is doing.
/// UDP-only for now — Accept / Connect may be added later.
enum class IoOperation : std::uint8_t {
    Receive,
    Send,
};

}  // namespace zephyr::platform::io
