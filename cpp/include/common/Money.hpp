/**
 * @file Money.hpp
 * @brief Type-safe monetary value with compile-time operations
 *
 * Based on patterns from:
 *   - "Building Low Latency Applications with C++" (constexpr, cache-friendly)
 *   - "Expert C++" (Type safety, template metaprogramming)
 *   - "Hands-On Design Patterns with C++" (Strong typing)
 *
 * Improvements over original Decimal.hpp:
 *   1. constexpr throughout for compile-time computation
 *   2. Strong typing with Currency template parameter
 *   3. noexcept specifications for exception safety
 *   4. Spaceship operator for consistent comparisons
 *   5. User-defined literals for expressive code
 *
 * COBOL Translation:
 *   PIC S9(13)V99 COMP-3 -> Money<2> (2 decimal places)
 */

#ifndef ATM_COMMON_MONEY_HPP
#define ATM_COMMON_MONEY_HPP

#include <cstdint>
#include <string>
#include <array>
#include <compare>
#include <stdexcept>
#include <type_traits>
#include <charconv>

namespace atm {

/**
 * @brief Strong type tag for different currencies
 */
enum class Currency : uint8_t {
    USD,  // US Dollar
    GBP,  // British Pound
    EUR   // Euro
};

/**
 * @brief Get currency symbol for display
 */
constexpr const char* currencySymbol(Currency c) noexcept {
    switch (c) {
        case Currency::USD: return "$";
        case Currency::GBP: return "\xc2\xa3";  // UTF-8 pound sign
        case Currency::EUR: return "\xe2\x82\xac";  // UTF-8 euro sign
        default: return "?";
    }
}

/**
 * @class Money
 * @brief Fixed-point monetary type with compile-time operations
 *
 * @tparam DecimalPlaces Number of decimal places (default 2 for cents)
 * @tparam Curr Currency type for strong typing
 *
 * Internal representation: integer in smallest unit (e.g., cents for USD)
 * This mirrors COBOL's COMP-3 packed decimal with implied decimal point.
 *
 * Design principles:
 *   - Value semantics (cheap to copy)
 *   - No dynamic allocation
 *   - Cache-line friendly (8 bytes)
 *   - constexpr for compile-time optimization
 */
template<unsigned DecimalPlaces = 2, Currency Curr = Currency::GBP>
class Money {
public:
    // Type traits
    using underlying_type = int64_t;
    static constexpr unsigned decimal_places = DecimalPlaces;
    static constexpr Currency currency = Curr;

private:
    // Helper function must be declared before use in constexpr
    static constexpr underlying_type computeScaleValue() noexcept {
        underlying_type result = 1;
        for (unsigned i = 0; i < DecimalPlaces; ++i) {
            result *= 10;
        }
        return result;
    }

public:
    static constexpr underlying_type scale = computeScaleValue();

    // Constructors
    constexpr Money() noexcept : cents_(0) {}

    // Explicit construction from smallest unit (cents/pence)
    constexpr explicit Money(underlying_type smallestUnit) noexcept
        : cents_(smallestUnit) {}

    // Construction from major and minor units (dollars and cents)
    constexpr Money(underlying_type major, int minor) noexcept
        : cents_(major * scale + (major >= 0 ? minor : -minor)) {}

    // Arithmetic operators - all constexpr and noexcept
    [[nodiscard]] constexpr Money operator+(const Money& other) const noexcept {
        return Money(cents_ + other.cents_);
    }

    [[nodiscard]] constexpr Money operator-(const Money& other) const noexcept {
        return Money(cents_ - other.cents_);
    }

    [[nodiscard]] constexpr Money operator*(underlying_type multiplier) const noexcept {
        return Money(cents_ * multiplier);
    }

    [[nodiscard]] constexpr Money operator/(underlying_type divisor) const noexcept {
        return Money(divisor != 0 ? cents_ / divisor : 0);
    }

    // Compound assignment
    constexpr Money& operator+=(const Money& other) noexcept {
        cents_ += other.cents_;
        return *this;
    }

    constexpr Money& operator-=(const Money& other) noexcept {
        cents_ -= other.cents_;
        return *this;
    }

    constexpr Money& operator*=(underlying_type multiplier) noexcept {
        cents_ *= multiplier;
        return *this;
    }

    // Spaceship operator for all comparisons (C++20)
    [[nodiscard]] constexpr auto operator<=>(const Money& other) const noexcept = default;

    // Predicate methods
    [[nodiscard]] constexpr bool isZero() const noexcept { return cents_ == 0; }
    [[nodiscard]] constexpr bool isPositive() const noexcept { return cents_ > 0; }
    [[nodiscard]] constexpr bool isNegative() const noexcept { return cents_ < 0; }

    // Accessors
    [[nodiscard]] constexpr underlying_type raw() const noexcept { return cents_; }
    [[nodiscard]] constexpr underlying_type majorUnits() const noexcept { return cents_ / scale; }
    [[nodiscard]] constexpr int minorUnits() const noexcept {
        return static_cast<int>(abs(cents_ % scale));
    }

    // Negation
    [[nodiscard]] constexpr Money operator-() const noexcept {
        return Money(-cents_);
    }

    // Absolute value
    [[nodiscard]] constexpr Money abs() const noexcept {
        return Money(cents_ >= 0 ? cents_ : -cents_);
    }

    /**
     * @brief Convert to string representation
     *
     * Note: This is NOT constexpr as it allocates.
     * Use for display only, not calculations.
     */
    [[nodiscard]] std::string toString() const {
        std::string result;
        if (cents_ < 0) result += '-';

        auto absMajor = std::abs(majorUnits());
        auto absMinor = minorUnits();

        result += std::to_string(absMajor);
        result += '.';

        // Pad minor units with leading zeros
        auto minorStr = std::to_string(absMinor);
        for (size_t i = minorStr.size(); i < DecimalPlaces; ++i) {
            result += '0';
        }
        result += minorStr;

        return result;
    }

    /**
     * @brief Format with thousand separators and currency symbol
     */
    [[nodiscard]] std::string toFormattedString() const {
        std::string result;
        result += currencySymbol(Curr);

        if (cents_ < 0) result += '-';

        auto absMajor = std::abs(majorUnits());
        auto absMinor = minorUnits();

        // Format with thousand separators
        std::string majorStr = std::to_string(absMajor);
        std::string formatted;
        int count = 0;
        for (auto it = majorStr.rbegin(); it != majorStr.rend(); ++it) {
            if (count > 0 && count % 3 == 0) {
                formatted = ',' + formatted;
            }
            formatted = *it + formatted;
            ++count;
        }

        result += formatted;
        result += '.';

        // Pad minor units
        auto minorStr = std::to_string(absMinor);
        for (size_t i = minorStr.size(); i < DecimalPlaces; ++i) {
            result += '0';
        }
        result += minorStr;

        return result;
    }

    // Factory methods
    [[nodiscard]] static constexpr Money zero() noexcept { return Money(0); }

    [[nodiscard]] static constexpr Money fromMajor(underlying_type major) noexcept {
        return Money(major * scale);
    }

    [[nodiscard]] static constexpr Money fromMinor(underlying_type minor) noexcept {
        return Money(minor);
    }

    /**
     * @brief Parse from string "123.45" or "123"
     *
     * Returns zero on parse failure (no exceptions)
     */
    [[nodiscard]] static Money fromString(std::string_view str) noexcept {
        if (str.empty()) return zero();

        bool negative = false;
        size_t start = 0;

        if (str[0] == '-') {
            negative = true;
            start = 1;
        } else if (str[0] == '+') {
            start = 1;
        }

        auto dotPos = str.find('.');
        underlying_type major = 0;
        underlying_type minor = 0;

        if (dotPos == std::string_view::npos) {
            // No decimal point - parse as whole number
            auto majorPart = str.substr(start);
            std::from_chars(majorPart.data(), majorPart.data() + majorPart.size(), major);
            minor = 0;
        } else {
            // Has decimal point
            auto majorPart = str.substr(start, dotPos - start);
            auto minorPart = str.substr(dotPos + 1);

            std::from_chars(majorPart.data(), majorPart.data() + majorPart.size(), major);

            // Handle different decimal place lengths
            if (minorPart.size() <= DecimalPlaces) {
                std::from_chars(minorPart.data(), minorPart.data() + minorPart.size(), minor);
                // Scale up if fewer digits than decimal places
                for (size_t i = minorPart.size(); i < DecimalPlaces; ++i) {
                    minor *= 10;
                }
            } else {
                // Truncate if more digits than decimal places
                auto truncated = minorPart.substr(0, DecimalPlaces);
                std::from_chars(truncated.data(), truncated.data() + truncated.size(), minor);
            }
        }

        auto total = major * scale + minor;
        return Money(negative ? -total : total);
    }

private:
    underlying_type cents_;  // Store in smallest unit

    // Helper for absolute value (constexpr-friendly)
    static constexpr underlying_type abs(underlying_type v) noexcept {
        return v >= 0 ? v : -v;
    }
};

// Type aliases for common currency/precision combinations
using USD = Money<2, Currency::USD>;  // US Dollars with cents
using GBP = Money<2, Currency::GBP>;  // British Pounds with pence
using EUR = Money<2, Currency::EUR>;  // Euros with cents

// For backward compatibility with original Decimal type
using Decimal = Money<2, Currency::GBP>;

/**
 * @brief User-defined literal for USD amounts
 *
 * Usage: auto price = 123.45_usd;
 */
namespace literals {

constexpr USD operator""_usd(long double value) noexcept {
    return USD(static_cast<int64_t>(value * 100));
}

constexpr USD operator""_usd(unsigned long long value) noexcept {
    return USD::fromMajor(static_cast<int64_t>(value));
}

constexpr GBP operator""_gbp(long double value) noexcept {
    return GBP(static_cast<int64_t>(value * 100));
}

constexpr GBP operator""_gbp(unsigned long long value) noexcept {
    return GBP::fromMajor(static_cast<int64_t>(value));
}

constexpr EUR operator""_eur(long double value) noexcept {
    return EUR(static_cast<int64_t>(value * 100));
}

constexpr EUR operator""_eur(unsigned long long value) noexcept {
    return EUR::fromMajor(static_cast<int64_t>(value));
}

} // namespace literals

} // namespace atm

#endif // ATM_COMMON_MONEY_HPP
