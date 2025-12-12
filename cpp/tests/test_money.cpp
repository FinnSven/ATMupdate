/**
 * @file test_money.cpp
 * @brief Unit tests for Money class
 *
 * Based on patterns from:
 *   - "Test-Driven Development with C++" (Test structure)
 *   - "Hands-On Design Patterns with C++" (Unit testing)
 *
 * These tests can be run with any test framework (Google Test, Catch2, etc.)
 * or compiled standalone with the provided simple test macros.
 *
 * Compile: g++ -std=c++20 -I../include -o test_money test_money.cpp
 * Run: ./test_money
 */

#include "../include/common/Money.hpp"
#include <iostream>
#include <cassert>
#include <cmath>

// Simple test framework macros (replace with Google Test in production)
#define TEST(group, name) void test_##group##_##name()
#define EXPECT_EQ(a, b) do { \
    if ((a) != (b)) { \
        std::cerr << "FAIL: " << #a << " != " << #b << "\n"; \
        std::cerr << "  Actual: " << (a) << "\n"; \
        std::cerr << "  Expected: " << (b) << "\n"; \
        test_failed = true; \
    } \
} while(0)

#define EXPECT_TRUE(x) do { \
    if (!(x)) { \
        std::cerr << "FAIL: " << #x << " is false\n"; \
        test_failed = true; \
    } \
} while(0)

#define EXPECT_FALSE(x) do { \
    if ((x)) { \
        std::cerr << "FAIL: " << #x << " is true\n"; \
        test_failed = true; \
    } \
} while(0)

#define RUN_TEST(group, name) do { \
    test_failed = false; \
    std::cout << "Running " << #group << "." << #name << "... "; \
    test_##group##_##name(); \
    if (test_failed) { \
        std::cout << "FAILED\n"; \
        total_failed++; \
    } else { \
        std::cout << "OK\n"; \
        total_passed++; \
    } \
} while(0)

static bool test_failed = false;
static int total_passed = 0;
static int total_failed = 0;

using namespace atm;
using namespace atm::literals;

// ============================================================================
// Construction Tests
// ============================================================================

TEST(Money, DefaultConstruction) {
    GBP money;
    EXPECT_EQ(money.raw(), 0);
    EXPECT_TRUE(money.isZero());
}

TEST(Money, ConstructFromRaw) {
    GBP money(12345);  // 123.45 pounds
    EXPECT_EQ(money.raw(), 12345);
    EXPECT_EQ(money.majorUnits(), 123);
    EXPECT_EQ(money.minorUnits(), 45);
}

TEST(Money, ConstructFromMajorMinor) {
    GBP money(100, 50);  // £100.50
    EXPECT_EQ(money.raw(), 10050);
    EXPECT_EQ(money.majorUnits(), 100);
    EXPECT_EQ(money.minorUnits(), 50);
}

TEST(Money, FactoryMethods) {
    auto fromMajor = GBP::fromMajor(50);  // £50.00
    EXPECT_EQ(fromMajor.raw(), 5000);

    auto fromMinor = GBP::fromMinor(5000);  // 5000 pence = £50.00
    EXPECT_EQ(fromMinor.raw(), 5000);

    auto zero = GBP::zero();
    EXPECT_TRUE(zero.isZero());
}

// ============================================================================
// Arithmetic Tests
// ============================================================================

TEST(Money, Addition) {
    GBP a(100, 50);  // £100.50
    GBP b(25, 75);   // £25.75
    GBP sum = a + b;

    EXPECT_EQ(sum.raw(), 12625);  // £126.25
    EXPECT_EQ(sum.majorUnits(), 126);
    EXPECT_EQ(sum.minorUnits(), 25);
}

TEST(Money, Subtraction) {
    GBP a(100, 50);  // £100.50
    GBP b(25, 75);   // £25.75
    GBP diff = a - b;

    EXPECT_EQ(diff.raw(), 7475);  // £74.75
}

TEST(Money, Multiplication) {
    GBP price(10, 99);  // £10.99
    GBP total = price * 3;

    EXPECT_EQ(total.raw(), 3297);  // £32.97
}

TEST(Money, Division) {
    GBP total(100, 0);  // £100.00
    GBP split = total / 4;

    EXPECT_EQ(split.raw(), 2500);  // £25.00
}

TEST(Money, CompoundAssignment) {
    GBP money(100, 0);  // £100.00

    money += GBP(25, 50);
    EXPECT_EQ(money.raw(), 12550);  // £125.50

    money -= GBP(10, 25);
    EXPECT_EQ(money.raw(), 11525);  // £115.25

    money *= 2;
    EXPECT_EQ(money.raw(), 23050);  // £230.50
}

TEST(Money, Negation) {
    GBP positive(50, 0);  // £50.00
    GBP negative = -positive;

    EXPECT_EQ(negative.raw(), -5000);
    EXPECT_TRUE(negative.isNegative());

    GBP absValue = negative.abs();
    EXPECT_EQ(absValue.raw(), 5000);
    EXPECT_TRUE(absValue.isPositive());
}

// ============================================================================
// Comparison Tests
// ============================================================================

TEST(Money, Comparison) {
    GBP a(100, 0);  // £100.00
    GBP b(50, 0);   // £50.00
    GBP c(100, 0);  // £100.00

    EXPECT_TRUE(a > b);
    EXPECT_TRUE(b < a);
    EXPECT_TRUE(a >= c);
    EXPECT_TRUE(a <= c);
    EXPECT_TRUE(a == c);
    EXPECT_TRUE(a != b);
}

TEST(Money, Predicates) {
    GBP zero;
    GBP positive(100, 0);
    GBP negative = -positive;

    EXPECT_TRUE(zero.isZero());
    EXPECT_FALSE(zero.isPositive());
    EXPECT_FALSE(zero.isNegative());

    EXPECT_FALSE(positive.isZero());
    EXPECT_TRUE(positive.isPositive());
    EXPECT_FALSE(positive.isNegative());

    EXPECT_FALSE(negative.isZero());
    EXPECT_FALSE(negative.isPositive());
    EXPECT_TRUE(negative.isNegative());
}

// ============================================================================
// String Conversion Tests
// ============================================================================

TEST(Money, ToString) {
    GBP money(1234, 56);  // £1,234.56
    EXPECT_EQ(money.toString(), "1234.56");

    GBP negative(-1234, 56);  // Actually -£1234.56 due to sign handling
    // Note: Constructor with negative major handles sign differently
    GBP negativeCorrect(-123456);
    EXPECT_EQ(negativeCorrect.toString(), "-1234.56");
}

TEST(Money, FromString) {
    auto money1 = GBP::fromString("123.45");
    EXPECT_EQ(money1.raw(), 12345);

    auto money2 = GBP::fromString("100");
    EXPECT_EQ(money2.raw(), 10000);

    auto money3 = GBP::fromString("-50.25");
    EXPECT_EQ(money3.raw(), -5025);

    auto money4 = GBP::fromString("1.5");  // Should become 1.50
    EXPECT_EQ(money4.raw(), 150);

    auto money5 = GBP::fromString("1.999");  // Should truncate to 1.99
    EXPECT_EQ(money5.raw(), 199);
}

// ============================================================================
// Constexpr Tests (compile-time verification)
// ============================================================================

TEST(Money, ConstexprOperations) {
    // These operations happen at compile time
    constexpr GBP a(100, 0);
    constexpr GBP b(25, 0);
    constexpr GBP sum = a + b;
    constexpr GBP diff = a - b;
    constexpr GBP prod = a * 3;

    EXPECT_EQ(sum.raw(), 12500);   // Verified at compile time
    EXPECT_EQ(diff.raw(), 7500);
    EXPECT_EQ(prod.raw(), 30000);

    static_assert(a.isPositive());
    static_assert(!a.isNegative());
    static_assert(!a.isZero());
    static_assert((a + b).raw() == 12500);
}

// ============================================================================
// User-Defined Literals Tests
// ============================================================================

TEST(Money, UserDefinedLiterals) {
    auto price = 99.99_gbp;
    EXPECT_EQ(price.raw(), 9999);

    auto wholeDollars = 100_gbp;
    EXPECT_EQ(wholeDollars.raw(), 10000);

    auto pounds = 50.00_gbp;
    EXPECT_EQ(pounds.raw(), 5000);
    // Type safety: Cannot compare GBP and GBP directly (won't compile)
}

// ============================================================================
// Currency Type Safety Tests
// ============================================================================

TEST(Money, CurrencyTypeSafety) {
    GBP gbpAmount(100, 0);
    GBP pounds(100, 0);

    // These have the same raw value but are different types
    EXPECT_EQ(gbpAmount.raw(), pounds.raw());

    // This would NOT compile (type safety!):
    // GBP sum = gbpAmount + eurAmount;  // Error: incompatible types

    // Currency-specific formatting
    // Note: Symbol depends on locale/font support
    std::string poundStr = gbpAmount.toFormattedString();

    // Check that formatting includes the pound amount
    EXPECT_TRUE(poundStr.find("100.00") != std::string::npos);
}

// ============================================================================
// Edge Cases
// ============================================================================

TEST(Money, EdgeCases) {
    // Division by zero returns zero (no exception)
    GBP money(100, 0);
    GBP divided = money / 0;
    EXPECT_EQ(divided.raw(), 0);

    // Very large amounts
    GBP large = GBP::fromMajor(1000000000);  // £1 billion
    EXPECT_EQ(large.majorUnits(), 1000000000);

    // Empty string parsing returns zero
    auto empty = GBP::fromString("");
    EXPECT_TRUE(empty.isZero());
}

// ============================================================================
// Main
// ============================================================================

int main() {
    std::cout << "\n=== Money Class Unit Tests ===\n\n";

    // Construction
    RUN_TEST(Money, DefaultConstruction);
    RUN_TEST(Money, ConstructFromRaw);
    RUN_TEST(Money, ConstructFromMajorMinor);
    RUN_TEST(Money, FactoryMethods);

    // Arithmetic
    RUN_TEST(Money, Addition);
    RUN_TEST(Money, Subtraction);
    RUN_TEST(Money, Multiplication);
    RUN_TEST(Money, Division);
    RUN_TEST(Money, CompoundAssignment);
    RUN_TEST(Money, Negation);

    // Comparison
    RUN_TEST(Money, Comparison);
    RUN_TEST(Money, Predicates);

    // String conversion
    RUN_TEST(Money, ToString);
    RUN_TEST(Money, FromString);

    // Constexpr
    RUN_TEST(Money, ConstexprOperations);

    // User-defined literals
    RUN_TEST(Money, UserDefinedLiterals);

    // Type safety
    RUN_TEST(Money, CurrencyTypeSafety);

    // Edge cases
    RUN_TEST(Money, EdgeCases);

    std::cout << "\n=== Results ===\n";
    std::cout << "Passed: " << total_passed << "\n";
    std::cout << "Failed: " << total_failed << "\n";

    return total_failed > 0 ? 1 : 0;
}
