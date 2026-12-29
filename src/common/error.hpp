// Result<T, E> holds either a success value (T) or an error (E), like Swift's
// Result. E defaults to Error, which carries a message.
//
// Return a result:
//
//     Result<int> divide(int a, int b) {
//         if (b == 0) {
//             return Result<int>::failure({"Division by zero"});
//         }
//         return Result<int>::success(a / b);
//     }
//
// Check it before reading it:
//
//     const auto result = divide(10, 2);
//     if (result) {
//         std::cout << result.value() << '\n';
//     } else {
//         std::cerr << result.error().message << '\n';
//     }
//
// Use the helpers to avoid checking each step:
//
//     // The value, or a fallback on failure: -1
//     const int number = divide(1, 0).value_or(-1);
//     // Transform the value, errors pass through: success(50)
//     const auto scaled = divide(10, 2).map([](int v) { return v * 10; });
//     // Chain a function that also returns a Result: success(1)
//     const auto chained = divide(10, 2).flat_map([](int v) { return divide(v, 5); });
//     // Transform the error: Result<int, std::string>
//     const auto text = divide(1, 0).map_error([](const Error& e) { return e.message; });
//
// For functions with nothing to return, use Result<void>. It has no value() and
// none of the helpers above:
//
//     return Result<void>::success();
//     return Result<void>::failure({"Unable to save"});
//
// Notes:
// - value() on a failure, or error() on a success, throws.
// - std::move(result).value() moves the value out of a non-const result, which
//   is required for move-only types such as std::unique_ptr.
// - The second template argument selects another error type, for example
//   Result<int, std::error_code>.

#pragma once

#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>

struct Error {
    std::string message;
};

template <typename T, typename E = Error>
class [[nodiscard]] Result {
public:
    static Result success(T value) {
        return Result(std::in_place_index<0>, std::move(value));
    }

    static Result failure(E error) {
        return Result(std::in_place_index<1>, std::move(error));
    }

    bool is_success() const noexcept { return data_.index() == 0; }
    explicit operator bool() const noexcept { return is_success(); }

    // Accessing the wrong case throws std::bad_variant_access
    const T& value() const& { return std::get<0>(data_); }
    T&& value() && { return std::get<0>(std::move(data_)); }
    const E& error() const { return std::get<1>(data_); }

    T value_or(T fallback) const {
        return is_success() ? value() : std::move(fallback);
    }

    template <typename F>
    auto map(F&& f) const {
        using U = std::decay_t<std::invoke_result_t<F, const T&>>;
        if (!is_success()) {
            return Result<U, E>::failure(error());
        }
        return Result<U, E>::success(std::invoke(std::forward<F>(f), value()));
    }

    template <typename F>
    auto flat_map(F&& f) const {
        using R = std::decay_t<std::invoke_result_t<F, const T&>>;
        if (!is_success()) {
            return R::failure(error());
        }
        return std::invoke(std::forward<F>(f), value());
    }

    template <typename F>
    auto map_error(F&& f) const {
        using E2 = std::decay_t<std::invoke_result_t<F, const E&>>;
        if (is_success()) {
            return Result<T, E2>::success(value());
        }
        return Result<T, E2>::failure(std::invoke(std::forward<F>(f), error()));
    }

private:
    template <std::size_t I, typename U>
    Result(std::in_place_index_t<I> index, U&& content)
        : data_(index, std::forward<U>(content)) {}

    std::variant<T, E> data_;
};

// For functions that return nothing on success
template <typename E>
class [[nodiscard]] Result<void, E> {
public:
    static Result success() { return Result(std::nullopt); }
    static Result failure(E error) { return Result(std::move(error)); }

    bool is_success() const noexcept { return !error_.has_value(); }
    explicit operator bool() const noexcept { return is_success(); }

    const E& error() const { return error_.value(); }

private:
    explicit Result(std::optional<E> error) : error_(std::move(error)) {}

    std::optional<E> error_;
};
