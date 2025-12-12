/**
 * @file PinService.hpp
 * @brief PIN validation service using Policy-based design
 *
 * Based on patterns from:
 *   - "Hands-On Design Patterns with C++" (Policy pattern, RAII)
 *   - "Expert C++" (Modern C++ features, concepts)
 *   - "Test-Driven Development with C++" (Testable design)
 *
 * Translation from COBOL: PIN-VAL.cbl
 *
 * Key improvements:
 *   1. Policy-based hash algorithm selection (compile-time)
 *   2. Result<T> for explicit error handling
 *   3. Strong typing for PIN/PinHash
 *   4. Immutable request/response objects
 *   5. constexpr where possible
 */

#ifndef ATM_SERVICES_PIN_SERVICE_HPP
#define ATM_SERVICES_PIN_SERVICE_HPP

#include "../common/Result.hpp"
#include "../common/StrongTypes.hpp"
#include "HashPolicy.hpp"
#include <string>
#include <string_view>
#include <chrono>
#include <optional>

namespace atm {

/**
 * @enum PinStrength
 * @brief PIN strength assessment levels
 *
 * Translates COBOL:
 *   05 PIN-STRENGTH PIC 9(01).
 *       88 PIN-WEAK   VALUE 1.
 *       88 PIN-MEDIUM VALUE 2.
 *       88 PIN-STRONG VALUE 3.
 */
enum class PinStrength : uint8_t {
    Weak = 1,
    Medium = 2,
    Strong = 3
};

/**
 * @brief Get display name for PIN strength
 */
[[nodiscard]] constexpr const char* pinStrengthName(PinStrength strength) noexcept {
    switch (strength) {
        case PinStrength::Weak:   return "WEAK";
        case PinStrength::Medium: return "MEDIUM";
        case PinStrength::Strong: return "STRONG";
        default: return "UNKNOWN";
    }
}

/**
 * @struct PinValidationResult
 * @brief Immutable result of PIN validation
 *
 * Value object containing all validation results.
 * Replaces mutable response struct from original design.
 */
struct PinValidationResult {
    bool valid;
    PinStrength strength;
    std::string message;

    // Factory methods
    [[nodiscard]] static PinValidationResult success(PinStrength strength = PinStrength::Medium) {
        return {true, strength, "PIN VALIDATED SUCCESSFULLY"};
    }

    [[nodiscard]] static PinValidationResult invalidFormat() {
        return {false, PinStrength::Weak, "INVALID PIN FORMAT - MUST BE 4-6 DIGITS"};
    }

    [[nodiscard]] static PinValidationResult mismatch() {
        return {false, PinStrength::Weak, "INCORRECT PIN ENTERED"};
    }

    [[nodiscard]] static PinValidationResult locked() {
        return {false, PinStrength::Weak, "PIN LOCKED - CONTACT BANK"};
    }
};

/**
 * @struct PinChangeResult
 * @brief Immutable result of PIN change operation
 */
struct PinChangeResult {
    bool success;
    PinHash newHash;  // Empty if failed
    std::string message;

    [[nodiscard]] static PinChangeResult succeeded(PinHash hash) {
        return {true, std::move(hash), "PIN CHANGED SUCCESSFULLY"};
    }

    [[nodiscard]] static PinChangeResult failed(std::string reason) {
        return {false, PinHash{}, std::move(reason)};
    }
};

/**
 * @class PinService
 * @brief PIN validation and management service
 *
 * @tparam HashPolicy The hashing policy to use (default: SHA256StylePolicy)
 *
 * Translates COBOL PIN-VAL.cbl paragraphs:
 *   - 1000-VALIDATE-PIN    -> validate()
 *   - 2100-COMPUTE-HASH    -> createHash()
 *   - 2200-ASSESS-STRENGTH -> assessStrength()
 *   - 3000-CHECK-FORMAT    -> isValidFormat()
 *
 * Usage:
 *   PinService<> service;  // Uses default hash policy
 *   auto result = service.validate(enteredPin, storedHash, salt);
 *
 *   // Or with test policy:
 *   PinService<TestHashPolicy> testService;
 */
template<HashPolicyType HashPolicy = DefaultHashPolicy>
class PinService {
public:
    // Configuration constants
    static constexpr size_t MIN_PIN_LENGTH = 4;
    static constexpr size_t MAX_PIN_LENGTH = 6;

    /**
     * @brief Validate entered PIN against stored hash
     *
     * Translates COBOL 1000-VALIDATE-PIN paragraph
     *
     * @param enteredPin The PIN entered by user
     * @param storedHash The stored hash to compare against
     * @param salt Account-specific salt for hashing
     * @return Result<PinValidationResult> Success with validation details or error
     */
    [[nodiscard]] Result<PinValidationResult> validate(
        std::string_view enteredPin,
        const PinHash& storedHash,
        std::string_view salt = "") const noexcept {

        // Check format first
        if (!isValidFormat(enteredPin)) {
            return PinValidationResult::invalidFormat();
        }

        // Verify against stored hash
        if (!HashPolicy::verify(enteredPin, salt, storedHash)) {
            return PinValidationResult::mismatch();
        }

        // PIN is valid - assess strength for advisory
        auto strength = assessStrength(enteredPin);
        return PinValidationResult::success(strength);
    }

    /**
     * @brief Create hash for a new PIN
     *
     * Translates COBOL 2100-COMPUTE-HASH paragraph
     *
     * @param newPin The new PIN to hash
     * @param salt Account-specific salt
     * @return Result<PinHash> The computed hash or error
     */
    [[nodiscard]] Result<PinHash> createHash(
        std::string_view newPin,
        std::string_view salt = "") const noexcept {

        if (!isValidFormat(newPin)) {
            return Error::pinFormatError();
        }

        return HashPolicy::hash(newPin, salt);
    }

    /**
     * @brief Change PIN from old to new
     *
     * @param currentPin Current PIN for verification
     * @param newPin New PIN to set
     * @param storedHash Current stored hash
     * @param salt Account salt
     * @return Result<PinChangeResult>
     */
    [[nodiscard]] Result<PinChangeResult> changePin(
        std::string_view currentPin,
        std::string_view newPin,
        const PinHash& storedHash,
        std::string_view salt = "") const noexcept {

        // Validate current PIN first
        auto validateResult = validate(currentPin, storedHash, salt);
        if (!validateResult.isOk() || !validateResult.value().valid) {
            return PinChangeResult::failed("CURRENT PIN IS INCORRECT");
        }

        // Validate new PIN format
        if (!isValidFormat(newPin)) {
            return PinChangeResult::failed("NEW PIN FORMAT INVALID - MUST BE 4-6 DIGITS");
        }

        // Check new PIN isn't same as old
        if (HashPolicy::verify(newPin, salt, storedHash)) {
            return PinChangeResult::failed("NEW PIN MUST BE DIFFERENT FROM CURRENT PIN");
        }

        // Check PIN strength
        auto strength = assessStrength(newPin);
        if (strength == PinStrength::Weak) {
            return PinChangeResult::failed("PIN TOO WEAK - AVOID SEQUENTIAL OR REPEATED DIGITS");
        }

        // Create new hash
        auto newHash = HashPolicy::hash(newPin, salt);
        return PinChangeResult::succeeded(std::move(newHash));
    }

    /**
     * @brief Assess PIN strength
     *
     * Translates COBOL 2200-ASSESS-STRENGTH paragraph
     *
     * Checks for:
     *   - Sequential digits (1234, 4321)
     *   - Repeated digits (1111, 0000)
     *   - Common patterns
     */
    [[nodiscard]] static constexpr PinStrength assessStrength(std::string_view pin) noexcept {
        if (pin.empty()) return PinStrength::Weak;

        // Check for all same digits
        bool allSame = true;
        for (size_t i = 1; i < pin.size(); ++i) {
            if (pin[i] != pin[0]) {
                allSame = false;
                break;
            }
        }
        if (allSame) return PinStrength::Weak;

        // Check for sequential ascending
        bool ascending = true;
        for (size_t i = 1; i < pin.size(); ++i) {
            if (pin[i] != pin[i-1] + 1) {
                ascending = false;
                break;
            }
        }
        if (ascending) return PinStrength::Weak;

        // Check for sequential descending
        bool descending = true;
        for (size_t i = 1; i < pin.size(); ++i) {
            if (pin[i] != pin[i-1] - 1) {
                descending = false;
                break;
            }
        }
        if (descending) return PinStrength::Weak;

        // Check for common weak patterns
        static constexpr std::array<std::string_view, 8> weakPatterns = {
            "1234", "4321", "0000", "1111",
            "2222", "1212", "2580", "0852"
        };

        for (auto pattern : weakPatterns) {
            if (pin.find(pattern) != std::string_view::npos) {
                return PinStrength::Weak;
            }
        }

        // 6-digit PINs are stronger
        if (pin.size() >= 6) {
            return PinStrength::Strong;
        }

        return PinStrength::Medium;
    }

    /**
     * @brief Check if PIN has valid format
     *
     * Translates COBOL 3000-CHECK-FORMAT paragraph
     *
     * @param pin PIN to validate
     * @return true if format is valid (4-6 digits)
     */
    [[nodiscard]] static constexpr bool isValidFormat(std::string_view pin) noexcept {
        if (pin.size() < MIN_PIN_LENGTH || pin.size() > MAX_PIN_LENGTH) {
            return false;
        }

        for (char c : pin) {
            if (c < '0' || c > '9') {
                return false;
            }
        }

        return true;
    }

    /**
     * @brief Get the name of the hash algorithm being used
     */
    [[nodiscard]] static constexpr const char* hashAlgorithmName() noexcept {
        return HashPolicy::name();
    }
};

// Type alias for default production service
using DefaultPinService = PinService<DefaultHashPolicy>;

// Type alias for testing
using TestPinService = PinService<TestHashPolicy>;

} // namespace atm

#endif // ATM_SERVICES_PIN_SERVICE_HPP
