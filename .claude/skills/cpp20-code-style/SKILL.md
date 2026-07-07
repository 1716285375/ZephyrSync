---
name: cpp20-code-style
description: Use when writing or reviewing ZephyrSync C++20 source code, headers, tests, CMake target structure, APIs, naming, ownership, error handling, or low-level protocol code.
---

# C++20 Code Style Skill

## Project Style

Use this style for ZephyrSync C++ code.

| Item | Style | Example |
|---|---|---|
| Types/classes/enums | PascalCase | `SnapshotHistory` |
| Functions/local variables | snake_case | `encode_snapshot` |
| Member variables | trailing underscore | `socket_fd_` |
| Constants | `kPascalCase` | `kMaxDatagramBytes` |
| Macros | `ZEPHYR_UPPER_CASE` | `ZEPHYR_ASSERT` |
| Files | snake_case | `udp_socket.cpp` |
| Namespaces | lowercase | `zephyr::transport` |

## Preferred C++ Features

Prefer:

- `std::span` for byte views;
- `std::byte` for raw protocol bytes;
- fixed-width integers from `<cstdint>`;
- `std::chrono::steady_clock` for runtime measurement;
- `std::array` for fixed-size buffers;
- `std::vector` for dynamic contiguous storage;
- `std::optional` for optional values;
- `std::unique_ptr` for ownership;
- `enum class` for scoped enums;
- `constexpr` for protocol constants;
- RAII for file descriptors and resources.

## Avoid

Do not:

- send raw C++ struct memory through UDP;
- rely on `#pragma pack` for protocol layout;
- assume host endianness equals protocol endianness;
- use exceptions in packet decoding hot paths;
- use `using namespace std;` in headers;
- create hidden global mutable state;
- allocate frequently in Tick hot paths;
- expose POSIX headers from high-level protocol APIs unless needed;
- compare floating-point states using exact equality;
- accept client-submitted authoritative position/health/hit data.

## Error Handling

Network and protocol parsing should return explicit results:

```cpp
enum class DecodeError {
    None,
    BufferTooSmall,
    InvalidMagic,
    UnsupportedVersion,
    InvalidLength,
    UnknownMessage,
    ValueOutOfRange,
};
```

Prefer small result types:

```cpp
template <class T, class E>
class Result;
```

or simple `bool` plus output parameter for low-level codec code when that is clearer.

## Header Guidelines

Each header should:

- include what it uses;
- avoid unnecessary transitive includes;
- prefer forward declarations for project classes;
- keep inline implementations small;
- avoid platform-specific includes unless the file belongs to `platform/` or `transport/`.

## Source Guidelines

Each new module should usually include:

- public header;
- implementation file;
- unit test file when feasible;
- CMake target update;
- short comment only when behavior is non-obvious.

## Test Expectations

For each protocol or low-level function, include tests for:

- normal path;
- boundary values;
- invalid input;
- buffer too small;
- sequence wrap if sequence-related.
