/**
 * @file PinValidator.hpp
 * @brief PIN validation service
 *
 * Translation from COBOL program: PIN-VAL.cbl
 *
 * COBOL CALL interface:
 *   CALL 'PIN-VAL' USING PIN-VALIDATE-REQUEST
 *                        PIN-VALIDATE-RESPONSE
 *
 * C++ equivalent: Class with methods returning response structures
 */

#ifndef ATM_PIN_VALIDATOR_HPP
#define ATM_PIN_VALIDATOR_HPP

#include "Types.hpp"
#include <string>
#include <functional>
#include <algorithm>
#include <sstream>
#include <iomanip>

namespace atm {

/**
 * @struct PinValidateRequest
 * @brief Translates COBOL 01 PIN-VALIDATE-REQUEST in LINKAGE SECTION
 *
 * COBOL:
 *   01  PIN-VALIDATE-REQUEST.
 *       05  PVR-PIN-ENTERED      PIC X(06).
 *       05  PVR-STORED-HASH      PIC X(64).
 *       05  PVR-ACCOUNT-NUMBER   PIC X(16).
 *       05  PVR-OPERATION        PIC X(01).
 */
struct PinValidateRequest {
    std::string pinEntered;      // PVR-PIN-ENTERED    PIC X(06)
    PinHash storedHash;          // PVR-STORED-HASH    PIC X(64)
    AccountNumber accountNumber; // PVR-ACCOUNT-NUMBER PIC X(16)

    enum class Operation {
        Validate = 'V',      // PVR-VALIDATE
        GenerateHash = 'G',  // PVR-GENERATE-HASH
        CheckFormat = 'C'    // PVR-CHECK-FORMAT
    };

    Operation operation = Operation::Validate;
};

/**
 * @struct PinValidateResponse
 * @brief Translates COBOL 01 PIN-VALIDATE-RESPONSE in LINKAGE SECTION
 *
 * COBOL:
 *   01  PIN-VALIDATE-RESPONSE.
 *       05  PVS-RESULT-CODE      PIC X(04).
 *       05  PVS-RESULT-MESSAGE   PIC X(40).
 *       05  PVS-GENERATED-HASH   PIC X(64).
 *       05  PVS-PIN-STRENGTH     PIC 9(01).
 */
struct PinValidateResponse {
    ResponseCode resultCode = ResponseCode::Success;
    std::string resultMessage;
    PinHash generatedHash;
    PinStrength strength = PinStrength::Medium;

    bool isSuccess() const {
        return resultCode == ResponseCode::Success;
    }
};

/**
 * @class PinValidator
 * @brief PIN validation service - translates COBOL PIN-VAL.cbl
 *
 * Translates COBOL PROCEDURE DIVISION paragraphs to class methods:
 *   - 1000-VALIDATE-PIN     -> validate()
 *   - 2000-GENERATE-HASH    -> generateHash()
 *   - 2100-COMPUTE-HASH     -> computeHash() [private]
 *   - 2200-ASSESS-STRENGTH  -> assessStrength() [private]
 *   - 3000-CHECK-FORMAT     -> checkFormat()
 */
class PinValidator {
public:
    // Constants - translate COBOL WS-CONSTANTS
    static constexpr int MAX_PIN_LENGTH = 6;  // WS-MAX-PIN-LENGTH
    static constexpr int MIN_PIN_LENGTH = 4;  // WS-MIN-PIN-LENGTH
    static constexpr int HASH_LENGTH = 64;    // WS-HASH-LENGTH

    /**
     * @brief Main entry point - translates COBOL 0000-MAIN
     *
     * COBOL:
     *   EVALUATE TRUE
     *       WHEN PVR-VALIDATE
     *           PERFORM 1000-VALIDATE-PIN
     *       WHEN PVR-GENERATE-HASH
     *           PERFORM 2000-GENERATE-HASH
     *       WHEN PVR-CHECK-FORMAT
     *           PERFORM 3000-CHECK-FORMAT
     *   END-EVALUATE
     */
    PinValidateResponse process(const PinValidateRequest& request) {
        switch (request.operation) {
            case PinValidateRequest::Operation::Validate:
                return validate(request);
            case PinValidateRequest::Operation::GenerateHash:
                return generateHash(request);
            case PinValidateRequest::Operation::CheckFormat:
                return checkFormat(request);
            default:
                PinValidateResponse response;
                response.resultCode = ResponseCode::SystemError;
                response.resultMessage = "INVALID OPERATION CODE";
                return response;
        }
    }

    /**
     * @brief Validate PIN against stored hash
     *
     * Translates COBOL 1000-VALIDATE-PIN paragraph
     */
    PinValidateResponse validate(const PinValidateRequest& request) {
        // First check PIN format
        PinValidateResponse response = checkFormat(request);

        if (response.isSuccess()) {
            // Generate hash of entered PIN
            std::string calculatedHash = computeHash(request.pinEntered,
                                                     request.accountNumber);

            // Compare with stored hash
            if (calculatedHash == request.storedHash) {
                response.resultCode = ResponseCode::Success;
                response.resultMessage = "PIN VALIDATED SUCCESSFULLY";
            } else {
                response.resultCode = ResponseCode::InvalidPin;
                response.resultMessage = "INVALID PIN";
            }
        }

        return response;
    }

    /**
     * @brief Generate hash for a new PIN
     *
     * Translates COBOL 2000-GENERATE-HASH paragraph
     */
    PinValidateResponse generateHash(const PinValidateRequest& request) {
        // First check PIN format
        PinValidateResponse response = checkFormat(request);

        if (response.isSuccess()) {
            response.generatedHash = computeHash(request.pinEntered,
                                                 request.accountNumber);
            response.strength = assessStrength(request.pinEntered);
            response.resultCode = ResponseCode::Success;
            response.resultMessage = "HASH GENERATED SUCCESSFULLY";
        }

        return response;
    }

    /**
     * @brief Check PIN format validity
     *
     * Translates COBOL 3000-CHECK-FORMAT paragraph
     */
    PinValidateResponse checkFormat(const PinValidateRequest& request) {
        PinValidateResponse response;
        response.resultCode = ResponseCode::Success;

        const std::string& pin = request.pinEntered;

        // Trim whitespace for length check
        std::string trimmedPin = pin;
        trimmedPin.erase(trimmedPin.find_last_not_of(" \t\n\r") + 1);
        trimmedPin.erase(0, trimmedPin.find_first_not_of(" \t\n\r"));

        // Check minimum length
        if (trimmedPin.length() < MIN_PIN_LENGTH) {
            response.resultCode = ResponseCode::PinFormatError;
            response.resultMessage = "PIN TOO SHORT - MINIMUM 4 DIGITS";
            return response;
        }

        // Check maximum length
        if (trimmedPin.length() > MAX_PIN_LENGTH) {
            response.resultCode = ResponseCode::PinFormatError;
            response.resultMessage = "PIN TOO LONG - MAXIMUM 6 DIGITS";
            return response;
        }

        // Check for numeric only
        // Translates COBOL: INSPECT ... TALLYING FOR ALL '0' '1' ... '9'
        for (char c : trimmedPin) {
            if (!std::isdigit(c)) {
                response.resultCode = ResponseCode::PinFormatError;
                response.resultMessage = "PIN MUST CONTAIN ONLY DIGITS";
                return response;
            }
        }

        return response;
    }

private:
    /**
     * @brief Compute hash of PIN with account number as salt
     *
     * Translates COBOL 2100-COMPUTE-HASH paragraph
     *
     * Note: In production, this would use a proper cryptographic hash
     * like SHA-256 via OpenSSL or similar library.
     * This simplified version matches the COBOL simulation.
     */
    std::string computeHash(const std::string& pin,
                           const AccountNumber& accountNumber) {
        // Combine PIN with salt (account number)
        // COBOL: STRING PVR-PIN-ENTERED WS-SALT INTO WS-COMBINED
        std::string salt = accountNumber.substr(0, 16);
        std::string combined = pin + salt;

        // Simulated hash calculation matching COBOL algorithm
        // COBOL: PERFORM VARYING WS-INDEX FROM 1 BY 1 UNTIL WS-INDEX > 22
        uint64_t hashAccum = 0;
        for (size_t i = 0; i < std::min(combined.length(), size_t(22)); ++i) {
            // COBOL: FUNCTION ORD(WS-COMBINED(WS-INDEX:1))
            int charVal = static_cast<unsigned char>(combined[i]);
            // COBOL: WS-HASH-ACCUM + (WS-CHAR-VAL * WS-INDEX * 31)
            hashAccum += charVal * (i + 1) * 31;
        }

        // Convert to hash string (simplified)
        // In production, use proper SHA-256
        std::ostringstream oss;
        oss << std::setfill('0') << std::setw(18) << hashAccum
            << std::setw(18) << hashAccum
            << std::setw(18) << hashAccum
            << accountNumber.substr(0, 10);

        std::string result = oss.str();
        if (result.length() > HASH_LENGTH) {
            result = result.substr(0, HASH_LENGTH);
        }
        while (result.length() < HASH_LENGTH) {
            result += '0';
        }

        return result;
    }

    /**
     * @brief Assess PIN strength
     *
     * Translates COBOL 2200-ASSESS-STRENGTH paragraph
     */
    PinStrength assessStrength(const std::string& pin) {
        int strength = 2;  // Default: Medium

        // Check for sequential digits (weak)
        // COBOL: IF PVR-PIN-ENTERED = '1234' OR '2345' ...
        static const std::vector<std::string> sequentialPatterns = {
            "0123", "1234", "2345", "3456", "4567", "5678", "6789"
        };
        for (const auto& pattern : sequentialPatterns) {
            if (pin.find(pattern) != std::string::npos) {
                strength = 1;  // Weak
                break;
            }
        }

        // Check for repeated digits (weak)
        // COBOL: IF PVR-PIN-ENTERED = '0000' OR '1111' ...
        static const std::vector<std::string> repeatedPatterns = {
            "0000", "1111", "2222", "3333", "4444",
            "5555", "6666", "7777", "8888", "9999"
        };
        for (const auto& pattern : repeatedPatterns) {
            if (pin == pattern) {
                strength = 1;  // Weak
                break;
            }
        }

        // Longer PINs are stronger
        // COBOL: IF FUNCTION LENGTH(FUNCTION TRIM(PVR-PIN-ENTERED)) > 4
        if (pin.length() > 4 && strength > 1) {
            strength++;
            if (strength > 3) strength = 3;
        }

        return static_cast<PinStrength>(strength);
    }
};

} // namespace atm

#endif // ATM_PIN_VALIDATOR_HPP
