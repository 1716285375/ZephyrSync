#pragma once

#include <variant>
#include <cassert>
#include <type_traits>

namespace zephyr::common {

/// Empty type for Result-returning operations that have no value on success.
struct Success {};

template <typename T, typename E>
class Result {
public:
    static_assert(!std::is_same_v<T, E>, "T and E must be distinct types");

    Result(T value) noexcept(std::is_nothrow_move_constructible_v<T>)
        : storage_(std::move(value)) {}

    Result(E error) noexcept(std::is_nothrow_move_constructible_v<E>)
        : storage_(std::move(error)) {}

    [[nodiscard]] bool is_ok() const noexcept {
        return std::holds_alternative<T>(storage_);
    }

    [[nodiscard]] bool is_err() const noexcept {
        return !is_ok();
    }

    [[nodiscard]] T& value() noexcept {
        assert(is_ok());
        return std::get<0>(storage_);
    }

    [[nodiscard]] const T& value() const noexcept {
        assert(is_ok());
        return std::get<0>(storage_);
    }

    [[nodiscard]] E& error() noexcept {
        assert(is_err());
        return std::get<1>(storage_);
    }

    [[nodiscard]] const E& error() const noexcept {
        assert(is_err());
        return std::get<1>(storage_);
    }

    [[nodiscard]] T value_or(T default_val) const noexcept {
        return is_ok() ? value() : std::move(default_val);
    }

private:
    std::variant<T, E> storage_;
};

}  // namespace zephyr::common
