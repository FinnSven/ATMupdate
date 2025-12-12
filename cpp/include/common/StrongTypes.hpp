/**
 * @file StrongTypes.hpp
 * @brief Phantom types for compile-time type safety
 *
 * Based on patterns from:
 *   - "Hands-On Design Patterns with C++" (Strong typing idiom)
 *   - "Expert C++" (Template metaprogramming)
 *
 * Problem: Raw strings like AccountNumber, CardNumber, PinHash
 * are all std::string but shouldn't be interchangeable.
 *
 * Solution: Wrap strings in distinct types that cannot be
 * accidentally mixed up at compile time.
 *
 * COBOL analog: Each PIC X(n) field had distinct semantics
 * even though all were just character arrays.
 */

#ifndef ATM_COMMON_STRONG_TYPES_HPP
#define ATM_COMMON_STRONG_TYPES_HPP

#include <string>
#include <string_view>
#include <compare>
#include <functional>
#include <cstdint>
#include <ostream>

namespace atm {

/**
 * @class NamedType
 * @brief CRTP base for strong typedef wrapper
 *
 * @tparam T The underlying type being wrapped
 * @tparam Tag A unique tag type to distinguish different NamedTypes
 *
 * This prevents accidentally passing an AccountNumber where a CardNumber
 * is expected, even though both wrap std::string.
 */
template<typename T, typename Tag>
class NamedType {
public:
    // Default constructor
    constexpr NamedType() noexcept(std::is_nothrow_default_constructible_v<T>)
        : value_{} {}

    // Explicit constructor from underlying type
    constexpr explicit NamedType(T value) noexcept(std::is_nothrow_move_constructible_v<T>)
        : value_(std::move(value)) {}

    // Access the underlying value
    [[nodiscard]] constexpr T& get() & noexcept { return value_; }
    [[nodiscard]] constexpr const T& get() const& noexcept { return value_; }
    [[nodiscard]] constexpr T&& get() && noexcept { return std::move(value_); }

    // Implicit conversion to underlying type (for compatibility)
    [[nodiscard]] constexpr operator const T&() const& noexcept { return value_; }

    // Comparison operators
    [[nodiscard]] constexpr bool operator==(const NamedType& other) const
        noexcept(noexcept(std::declval<T>() == std::declval<T>())) {
        return value_ == other.value_;
    }

    [[nodiscard]] constexpr auto operator<=>(const NamedType& other) const = default;

    // Check if empty (for string types)
    [[nodiscard]] constexpr bool empty() const noexcept
        requires requires(T t) { t.empty(); } {
        return value_.empty();
    }

    // Get size (for string types)
    [[nodiscard]] constexpr auto size() const noexcept
        requires requires(T t) { t.size(); } {
        return value_.size();
    }

    // Clear (for string types)
    constexpr void clear() noexcept
        requires requires(T t) { t.clear(); } {
        value_.clear();
    }

protected:
    T value_;
};

// Tag types for differentiation (empty structs, zero cost)
struct AccountNumberTag {};
struct CardNumberTag {};
struct TransactionIdTag {};
struct PinHashTag {};
struct PinTag {};

/**
 * @class AccountNumber
 * @brief Strong type for account numbers
 *
 * COBOL: 05 ACCT-NUMBER PIC X(16)
 */
class AccountNumber : public NamedType<std::string, AccountNumberTag> {
public:
    using NamedType::NamedType;

    // Validation: Account numbers are typically 16 digits
    [[nodiscard]] bool isValid() const noexcept {
        if (value_.size() != 16) return false;
        for (char c : value_) {
            if (c < '0' || c > '9') return false;
        }
        return true;
    }
};

/**
 * @class CardNumber
 * @brief Strong type for card numbers
 *
 * COBOL: 05 CARD-NUMBER PIC X(16)
 */
class CardNumber : public NamedType<std::string, CardNumberTag> {
public:
    using NamedType::NamedType;

    // Luhn algorithm validation for credit card numbers
    [[nodiscard]] bool isValid() const noexcept {
        if (value_.size() < 13 || value_.size() > 19) return false;

        int sum = 0;
        bool alternate = false;

        for (auto it = value_.rbegin(); it != value_.rend(); ++it) {
            if (*it < '0' || *it > '9') return false;

            int digit = *it - '0';
            if (alternate) {
                digit *= 2;
                if (digit > 9) digit -= 9;
            }
            sum += digit;
            alternate = !alternate;
        }

        return (sum % 10) == 0;
    }

    // Get masked version for display (show last 4 digits)
    [[nodiscard]] std::string masked() const {
        if (value_.size() < 4) return std::string(value_.size(), '*');
        return std::string(value_.size() - 4, '*') + value_.substr(value_.size() - 4);
    }
};

/**
 * @class TransactionId
 * @brief Strong type for transaction IDs
 *
 * COBOL: 05 TRAN-ID PIC X(20)
 */
class TransactionId : public NamedType<std::string, TransactionIdTag> {
public:
    using NamedType::NamedType;

    // Generate a new transaction ID
    [[nodiscard]] static TransactionId generate();

    [[nodiscard]] bool isValid() const noexcept {
        return !value_.empty() && value_.size() <= 20;
    }
};

/**
 * @class PinHash
 * @brief Strong type for PIN hashes (never store raw PINs!)
 *
 * COBOL: 05 ACCT-PIN-HASH PIC X(64)
 */
class PinHash : public NamedType<std::string, PinHashTag> {
public:
    using NamedType::NamedType;

    [[nodiscard]] bool isValid() const noexcept {
        // SHA-256 produces 64 hex characters
        return value_.size() == 64;
    }
};

/**
 * @class Pin
 * @brief Strong type for PIN entry (transient, never persisted)
 *
 * This is for PIN entry during validation only.
 * Should be cleared immediately after use.
 */
class Pin : public NamedType<std::string, PinTag> {
public:
    using NamedType::NamedType;

    // PIN format validation
    [[nodiscard]] bool isValidFormat() const noexcept {
        if (value_.size() < 4 || value_.size() > 6) return false;
        for (char c : value_) {
            if (c < '0' || c > '9') return false;
        }
        return true;
    }

    // Security: Clear the PIN from memory
    void secureClear() noexcept {
        // Overwrite before clearing to prevent memory inspection
        std::fill(value_.begin(), value_.end(), '\0');
        value_.clear();
    }

    // Destructor ensures PIN is cleared
    ~Pin() {
        secureClear();
    }

    // Disable copying (PINs should not be duplicated)
    Pin(const Pin&) = delete;
    Pin& operator=(const Pin&) = delete;

    // Allow moving
    Pin(Pin&& other) noexcept : NamedType(std::move(other.value_)) {
        other.secureClear();
    }

    Pin& operator=(Pin&& other) noexcept {
        if (this != &other) {
            secureClear();
            value_ = std::move(other.value_);
            other.secureClear();
        }
        return *this;
    }
};

// Stream operators for debugging (masked for security)
inline std::ostream& operator<<(std::ostream& os, const AccountNumber& acc) {
    return os << acc.get();
}

inline std::ostream& operator<<(std::ostream& os, const CardNumber& card) {
    return os << card.masked();  // Always mask card numbers in logs
}

inline std::ostream& operator<<(std::ostream& os, const TransactionId& txn) {
    return os << txn.get();
}

// Never output PinHash or Pin to streams for security

} // namespace atm

// Specializations for std::hash to enable use in unordered containers
namespace std {

template<>
struct hash<atm::AccountNumber> {
    size_t operator()(const atm::AccountNumber& acc) const noexcept {
        return hash<string>{}(acc.get());
    }
};

template<>
struct hash<atm::CardNumber> {
    size_t operator()(const atm::CardNumber& card) const noexcept {
        return hash<string>{}(card.get());
    }
};

template<>
struct hash<atm::TransactionId> {
    size_t operator()(const atm::TransactionId& txn) const noexcept {
        return hash<string>{}(txn.get());
    }
};

} // namespace std

#endif // ATM_COMMON_STRONG_TYPES_HPP
