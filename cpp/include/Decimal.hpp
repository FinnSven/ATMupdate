/**
 * @file Decimal.hpp
 * @brief Fixed-point decimal type for monetary values
 *
 * This class replaces COBOL's COMP-3 (packed decimal) format.
 * COBOL: PIC S9(13)V99 COMP-3 -> Decimal with 2 decimal places
 *
 * Critical: Never use floating-point (double/float) for money!
 * Floating-point cannot exactly represent values like 0.10
 *
 * @note Translation from COBOL:
 *   COBOL: 05 AMOUNT PIC S9(13)V99 COMP-3.
 *   C++:   Decimal amount;
 */

#ifndef ATM_DECIMAL_HPP
#define ATM_DECIMAL_HPP

#include <cstdint>
#include <string>
#include <stdexcept>
#include <iomanip>
#include <sstream>

namespace atm {

/**
 * @class Decimal
 * @brief Fixed-point decimal for exact monetary calculations
 *
 * Stores value as integer cents internally (value * 100)
 * This mirrors COBOL's approach of implied decimal points
 */
class Decimal {
public:
    // Default constructor - zero value
    Decimal() : cents_(0) {}

    // Construct from cents (internal representation)
    explicit Decimal(int64_t cents) : cents_(cents) {}

    // Construct from dollars and cents
    Decimal(int64_t dollars, int cents) : cents_(dollars * 100 + cents) {}

    // Construct from string "123.45" or "123"
    explicit Decimal(const std::string& str) {
        size_t dotPos = str.find('.');
        if (dotPos == std::string::npos) {
            // No decimal point - treat as whole dollars
            cents_ = std::stoll(str) * 100;
        } else {
            std::string wholePart = str.substr(0, dotPos);
            std::string fracPart = str.substr(dotPos + 1);

            // Pad or truncate to 2 decimal places
            while (fracPart.length() < 2) fracPart += '0';
            if (fracPart.length() > 2) fracPart = fracPart.substr(0, 2);

            int64_t whole = wholePart.empty() ? 0 : std::stoll(wholePart);
            int64_t frac = std::stoll(fracPart);

            cents_ = whole * 100 + (whole >= 0 ? frac : -frac);
        }
    }

    // Arithmetic operators
    Decimal operator+(const Decimal& other) const {
        return Decimal(cents_ + other.cents_);
    }

    Decimal operator-(const Decimal& other) const {
        return Decimal(cents_ - other.cents_);
    }

    Decimal operator*(int64_t multiplier) const {
        return Decimal(cents_ * multiplier);
    }

    Decimal operator/(int64_t divisor) const {
        if (divisor == 0) {
            throw std::invalid_argument("Division by zero");
        }
        return Decimal(cents_ / divisor);
    }

    // Compound assignment
    Decimal& operator+=(const Decimal& other) {
        cents_ += other.cents_;
        return *this;
    }

    Decimal& operator-=(const Decimal& other) {
        cents_ -= other.cents_;
        return *this;
    }

    // Comparison operators
    bool operator==(const Decimal& other) const { return cents_ == other.cents_; }
    bool operator!=(const Decimal& other) const { return cents_ != other.cents_; }
    bool operator<(const Decimal& other) const { return cents_ < other.cents_; }
    bool operator<=(const Decimal& other) const { return cents_ <= other.cents_; }
    bool operator>(const Decimal& other) const { return cents_ > other.cents_; }
    bool operator>=(const Decimal& other) const { return cents_ >= other.cents_; }

    // Comparison with zero
    bool isZero() const { return cents_ == 0; }
    bool isPositive() const { return cents_ > 0; }
    bool isNegative() const { return cents_ < 0; }

    // Accessors
    int64_t toCents() const { return cents_; }
    int64_t toDollars() const { return cents_ / 100; }
    int getCentsOnly() const { return static_cast<int>(std::abs(cents_ % 100)); }

    // Convert to double (use only for display, never for calculations!)
    double toDouble() const { return static_cast<double>(cents_) / 100.0; }

    /**
     * @brief Format as string with currency symbol
     *
     * COBOL equivalent:
     *   MOVE AMOUNT TO WS-DISP-AMOUNT
     *   where WS-DISP-AMOUNT PIC Z,ZZZ,ZZZ,ZZ9.99-
     */
    std::string toString() const {
        std::ostringstream oss;
        if (cents_ < 0) {
            oss << "-";
        }
        int64_t absCents = std::abs(cents_);
        oss << (absCents / 100) << "."
            << std::setfill('0') << std::setw(2) << (absCents % 100);
        return oss.str();
    }

    std::string toFormattedString() const {
        // Format with thousand separators
        std::ostringstream oss;
        if (cents_ < 0) oss << "-";

        int64_t absDollars = std::abs(cents_ / 100);
        int absCentsOnly = static_cast<int>(std::abs(cents_ % 100));

        // Add thousand separators
        std::string dollarStr = std::to_string(absDollars);
        std::string formatted;
        int count = 0;
        for (auto it = dollarStr.rbegin(); it != dollarStr.rend(); ++it) {
            if (count > 0 && count % 3 == 0) {
                formatted = ',' + formatted;
            }
            formatted = *it + formatted;
            count++;
        }

        oss << formatted << "." << std::setfill('0') << std::setw(2) << absCentsOnly;
        return oss.str();
    }

    // Static factory methods
    static Decimal fromCents(int64_t cents) { return Decimal(cents); }
    static Decimal fromDollars(int64_t dollars) { return Decimal(dollars * 100); }
    static Decimal zero() { return Decimal(0); }

private:
    int64_t cents_;  // Internal representation: value * 100
};

} // namespace atm

#endif // ATM_DECIMAL_HPP
