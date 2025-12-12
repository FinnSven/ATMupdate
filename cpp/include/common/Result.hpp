/**
 * @file Result.hpp
 * @brief Railway-oriented error handling without exceptions
 *
 * Based on patterns from:
 *   - "Hands-On Design Patterns with C++" (Ch. 5 - RAII)
 *   - "Software Architecture with C++" (Error handling patterns)
 *   - "Expert C++" (Modern C++ type safety)
 *
 * This implements a Result<T, E> type similar to Rust's Result
 * and C++23's std::expected. Allows for explicit error handling
 * without throwing exceptions - critical for low-latency systems.
 */

#ifndef ATM_COMMON_RESULT_HPP
#define ATM_COMMON_RESULT_HPP

#include <variant>
#include <string>
#include <stdexcept>
#include <functional>
#include <type_traits>

namespace atm {

/**
 * @class Error
 * @brief Represents an error with code and message
 *
 * Immutable error object for explicit error handling.
 * Replaces COBOL return codes with rich error information.
 */
class Error {
public:
    constexpr Error(int code, std::string message) noexcept
        : code_(code), message_(std::move(message)) {}

    [[nodiscard]] constexpr int code() const noexcept { return code_; }
    [[nodiscard]] const std::string& message() const noexcept { return message_; }

    // Factory methods for common ATM errors (from ATM-MSG.cpy response codes)
    static Error invalidCard() { return Error(1001, "CARD NOT RECOGNIZED"); }
    static Error cardExpired() { return Error(1002, "CARD HAS EXPIRED"); }
    static Error cardBlocked() { return Error(1003, "CARD IS BLOCKED - CONTACT BANK"); }
    static Error invalidPin() { return Error(2001, "INCORRECT PIN ENTERED"); }
    static Error pinLocked() { return Error(2002, "PIN LOCKED - CONTACT BANK"); }
    static Error pinFormatError() { return Error(2003, "INVALID PIN FORMAT"); }
    static Error insufficientFunds() { return Error(3001, "INSUFFICIENT FUNDS"); }
    static Error exceedsLimit() { return Error(3002, "AMOUNT EXCEEDS DAILY LIMIT"); }
    static Error accountFrozen() { return Error(3003, "ACCOUNT FROZEN - CONTACT BANK"); }
    static Error accountClosed() { return Error(3004, "ACCOUNT IS CLOSED"); }
    static Error invalidAmount() { return Error(3005, "INVALID AMOUNT ENTERED"); }
    static Error accountNotFound() { return Error(3006, "ACCOUNT NOT FOUND"); }
    static Error atmEmpty() { return Error(4001, "ATM CANNOT DISPENSE THIS AMOUNT"); }
    static Error systemError() { return Error(9001, "SYSTEM ERROR - TRY AGAIN LATER"); }
    static Error databaseError() { return Error(9002, "DATABASE ERROR"); }
    static Error timeout() { return Error(9003, "OPERATION TIMED OUT"); }

private:
    int code_;
    std::string message_;
};

/**
 * @class Result
 * @brief Type-safe union of success value or error
 *
 * @tparam T The success value type
 * @tparam E The error type (defaults to Error)
 *
 * Usage:
 *   Result<Account> getAccount(AccountNumber num) {
 *       if (not_found) return Error::accountNotFound();
 *       return account;  // Implicit conversion to Result
 *   }
 *
 *   auto result = getAccount("123");
 *   if (result.isOk()) {
 *       process(result.value());
 *   } else {
 *       log(result.error().message());
 *   }
 */
template<typename T, typename E = Error>
class Result {
public:
    using value_type = T;
    using error_type = E;

    // Construct from value (success case)
    Result(T value) noexcept(std::is_nothrow_move_constructible_v<T>)
        : data_(std::move(value)) {}

    // Construct from error (failure case)
    Result(E error) noexcept(std::is_nothrow_move_constructible_v<E>)
        : data_(std::move(error)) {}

    // Query state
    [[nodiscard]] bool isOk() const noexcept {
        return std::holds_alternative<T>(data_);
    }

    [[nodiscard]] bool isError() const noexcept {
        return std::holds_alternative<E>(data_);
    }

    // Explicit bool conversion
    explicit operator bool() const noexcept { return isOk(); }

    // Access value (throws if error - use only when isOk() is true)
    [[nodiscard]] T& value() & {
        if (isError()) {
            throw std::runtime_error("Attempted to access value of error Result");
        }
        return std::get<T>(data_);
    }

    [[nodiscard]] const T& value() const& {
        if (isError()) {
            throw std::runtime_error("Attempted to access value of error Result");
        }
        return std::get<T>(data_);
    }

    [[nodiscard]] T&& value() && {
        if (isError()) {
            throw std::runtime_error("Attempted to access value of error Result");
        }
        return std::get<T>(std::move(data_));
    }

    // Access error (throws if success - use only when isError() is true)
    [[nodiscard]] E& error() & {
        if (isOk()) {
            throw std::runtime_error("Attempted to access error of success Result");
        }
        return std::get<E>(data_);
    }

    [[nodiscard]] const E& error() const& {
        if (isOk()) {
            throw std::runtime_error("Attempted to access error of success Result");
        }
        return std::get<E>(data_);
    }

    // Get value or default
    [[nodiscard]] T valueOr(T defaultValue) const& {
        return isOk() ? std::get<T>(data_) : std::move(defaultValue);
    }

    /**
     * @brief Map over success value (functor pattern)
     *
     * If this Result is Ok, applies fn to the value and returns new Result.
     * If this Result is Error, returns the error unchanged.
     */
    template<typename Fn>
    auto map(Fn&& fn) const -> Result<decltype(fn(std::declval<T>())), E> {
        using U = decltype(fn(std::declval<T>()));
        if (isOk()) {
            return fn(std::get<T>(data_));
        }
        return std::get<E>(data_);
    }

    /**
     * @brief Flat map (monadic bind)
     *
     * If this Result is Ok, applies fn to the value.
     * fn must return a Result<U, E>.
     */
    template<typename Fn>
    auto andThen(Fn&& fn) const -> decltype(fn(std::declval<T>())) {
        if (isOk()) {
            return fn(std::get<T>(data_));
        }
        return std::get<E>(data_);
    }

    /**
     * @brief Map over error value
     */
    template<typename Fn>
    auto mapError(Fn&& fn) const -> Result<T, decltype(fn(std::declval<E>()))> {
        using F = decltype(fn(std::declval<E>()));
        if (isError()) {
            return fn(std::get<E>(data_));
        }
        return std::get<T>(data_);
    }

    /**
     * @brief Handle both success and error cases
     */
    template<typename OkFn, typename ErrFn>
    auto match(OkFn&& okFn, ErrFn&& errFn) const
        -> decltype(okFn(std::declval<T>())) {
        if (isOk()) {
            return okFn(std::get<T>(data_));
        }
        return errFn(std::get<E>(data_));
    }

private:
    std::variant<T, E> data_;
};

/**
 * @brief Specialization for void success type
 *
 * Used when operation succeeds but has no return value.
 */
template<typename E>
class Result<void, E> {
public:
    using value_type = void;
    using error_type = E;

    // Success case (no value)
    Result() noexcept : data_(std::monostate{}) {}

    // Error case
    Result(E error) noexcept(std::is_nothrow_move_constructible_v<E>)
        : data_(std::move(error)) {}

    [[nodiscard]] bool isOk() const noexcept {
        return std::holds_alternative<std::monostate>(data_);
    }

    [[nodiscard]] bool isError() const noexcept {
        return std::holds_alternative<E>(data_);
    }

    explicit operator bool() const noexcept { return isOk(); }

    [[nodiscard]] const E& error() const& {
        if (isOk()) {
            throw std::runtime_error("Attempted to access error of success Result");
        }
        return std::get<E>(data_);
    }

    template<typename Fn>
    auto andThen(Fn&& fn) const -> decltype(fn()) {
        if (isOk()) {
            return fn();
        }
        return std::get<E>(data_);
    }

private:
    std::variant<std::monostate, E> data_;
};

// Helper factory functions
template<typename T>
Result<std::decay_t<T>> Ok(T&& value) {
    return Result<std::decay_t<T>>(std::forward<T>(value));
}

inline Result<void> Ok() {
    return Result<void>();
}

template<typename T = void, typename E = Error>
Result<T, E> Err(E error) {
    return Result<T, E>(std::move(error));
}

} // namespace atm

#endif // ATM_COMMON_RESULT_HPP
