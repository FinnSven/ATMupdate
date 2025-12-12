/**
 * @file HashPolicy.hpp
 * @brief Policy-based design for PIN hashing strategies
 *
 * Based on patterns from:
 *   - "Hands-On Design Patterns with C++" (Ch. 15 - Policy-Based Design)
 *   - "Software Architecture with C++" (Strategy pattern)
 *   - "Building Low Latency Applications with C++" (Compile-time polymorphism)
 *
 * The Policy pattern (compile-time Strategy) allows:
 *   1. Zero-overhead abstraction (no virtual dispatch)
 *   2. Algorithm selection at compile time
 *   3. Easy addition of new hash algorithms
 *   4. Testing with mock hash policies
 *
 * COBOL Translation:
 *   Original used CALL 'HASH-COMPUTE' USING hash-algorithm-code
 *   C++ uses template parameter to select algorithm at compile time
 */

#ifndef ATM_SERVICES_HASH_POLICY_HPP
#define ATM_SERVICES_HASH_POLICY_HPP

#include "../common/StrongTypes.hpp"
#include <string>
#include <string_view>
#include <array>
#include <cstdint>
#include <algorithm>
#include <numeric>
#include <functional>
#include <iomanip>
#include <sstream>

namespace atm {

/**
 * @brief Simple hash policy for demonstration
 *
 * NOT CRYPTOGRAPHICALLY SECURE - for demonstration only.
 * In production, use SHA-256 or bcrypt from a crypto library.
 */
struct SimpleHashPolicy {
    [[nodiscard]] static PinHash hash(std::string_view pin, std::string_view salt) noexcept {
        // Simple hash: combine pin and salt, then compute checksum
        // This is NOT secure - use proper crypto library in production
        std::string combined;
        combined.reserve(pin.size() + salt.size());
        combined.append(pin);
        combined.append(salt);

        // Simple hash computation (for demonstration)
        uint64_t h = 0;
        for (char c : combined) {
            h = h * 31 + static_cast<unsigned char>(c);
        }

        // Convert to hex string (64 chars to match expected PinHash format)
        std::ostringstream oss;
        oss << std::hex << std::setfill('0');
        for (int i = 0; i < 8; ++i) {
            oss << std::setw(8) << (h ^ (h >> (i * 8)));
        }

        return PinHash(oss.str());
    }

    [[nodiscard]] static bool verify(std::string_view pin,
                                     std::string_view salt,
                                     const PinHash& storedHash) noexcept {
        return hash(pin, salt) == storedHash;
    }

    static constexpr const char* name() noexcept { return "SimpleHash"; }
};

/**
 * @brief SHA-256 style hash policy (simplified implementation)
 *
 * This provides a more realistic hash output format.
 * In production, use OpenSSL or a proper crypto library.
 */
struct SHA256StylePolicy {
    [[nodiscard]] static PinHash hash(std::string_view pin, std::string_view salt) noexcept {
        // Combine with salt
        std::string combined;
        combined.reserve(pin.size() + salt.size() + 1);
        combined.append(salt);
        combined += ':';
        combined.append(pin);

        // Initialize with standard SHA-256-like constants
        std::array<uint32_t, 8> state = {
            0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
            0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19
        };

        // Simple mixing (NOT actual SHA-256)
        for (size_t i = 0; i < combined.size(); ++i) {
            uint32_t c = static_cast<unsigned char>(combined[i]);
            for (size_t j = 0; j < 8; ++j) {
                state[j] = rotateRight(state[j] ^ c, 7) + state[(j + 1) % 8];
            }
        }

        // Additional rounds
        for (int round = 0; round < 64; ++round) {
            for (size_t j = 0; j < 8; ++j) {
                state[j] = rotateRight(state[j], 11) ^ rotateRight(state[(j + 3) % 8], 17);
            }
        }

        // Convert to 64-character hex string
        std::ostringstream oss;
        oss << std::hex << std::setfill('0');
        for (uint32_t word : state) {
            oss << std::setw(8) << word;
        }

        return PinHash(oss.str());
    }

    [[nodiscard]] static bool verify(std::string_view pin,
                                     std::string_view salt,
                                     const PinHash& storedHash) noexcept {
        return hash(pin, salt) == storedHash;
    }

    static constexpr const char* name() noexcept { return "SHA256Style"; }

private:
    static constexpr uint32_t rotateRight(uint32_t value, unsigned int count) noexcept {
        return (value >> count) | (value << (32 - count));
    }
};

/**
 * @brief Test/mock hash policy that stores PIN in cleartext
 *
 * ONLY FOR TESTING - never use in production.
 * Allows predictable verification for unit tests.
 */
struct TestHashPolicy {
    [[nodiscard]] static PinHash hash(std::string_view pin, [[maybe_unused]] std::string_view salt) noexcept {
        // Store pin padded to 64 chars (for testing only)
        std::string padded(64, '0');
        std::copy_n(pin.begin(), std::min(pin.size(), size_t{64}), padded.begin());
        return PinHash(padded);
    }

    [[nodiscard]] static bool verify(std::string_view pin,
                                     std::string_view salt,
                                     const PinHash& storedHash) noexcept {
        return hash(pin, salt) == storedHash;
    }

    static constexpr const char* name() noexcept { return "TestHash"; }
};

/**
 * @brief Concept for hash policies (C++20)
 *
 * Any type satisfying this concept can be used as a HashPolicy.
 */
template<typename T>
concept HashPolicyType = requires(std::string_view sv, const PinHash& ph) {
    { T::hash(sv, sv) } -> std::same_as<PinHash>;
    { T::verify(sv, sv, ph) } -> std::same_as<bool>;
    { T::name() } -> std::convertible_to<const char*>;
};

// Verify our policies satisfy the concept
static_assert(HashPolicyType<SimpleHashPolicy>);
static_assert(HashPolicyType<SHA256StylePolicy>);
static_assert(HashPolicyType<TestHashPolicy>);

// Default hash policy for production
using DefaultHashPolicy = SHA256StylePolicy;

} // namespace atm

#endif // ATM_SERVICES_HASH_POLICY_HPP
