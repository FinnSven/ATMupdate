/**
 * @file ResponseCodes.hpp
 * @brief ATM Response Codes and Messages - COBOL ATM-MSG.cpy translation
 *
 * COBOL Source: copybooks/ATM-MSG.cpy
 * IBM Reference: Enterprise COBOL for z/OS 6.5 Programming Guide
 *
 * This file demonstrates translation of COBOL:
 *   - Level 01 group items with related VALUE clauses
 *   - PIC X(n) VALUE 'literal' for constants
 *   - Structured response code/message pairs
 *
 * C++ References:
 *   - "Expert C++" (constexpr, compile-time strings)
 *   - "Software Architecture with C++" (Error handling patterns)
 */

#ifndef ATM_COMMON_RESPONSE_CODES_HPP
#define ATM_COMMON_RESPONSE_CODES_HPP

#include <string>
#include <string_view>
#include <array>
#include <optional>

namespace atm {

// ============================================================================
// Response Code Constants
// ============================================================================

/**
 * @brief ATM Response Codes matching COBOL ATM-RESPONSE-CODES
 *
 * COBOL:
 *   01  ATM-RESPONSE-CODES.
 *       05  RESP-SUCCESS                PIC X(04) VALUE '0000'.
 *       05  RESP-INVALID-CARD           PIC X(04) VALUE '1001'.
 *       ...
 *
 * Each code is exactly 4 characters (PIC X(04)) per COBOL spec.
 */
namespace ResponseCode {
    // Success
    constexpr std::string_view SUCCESS            = "0000";

    // Card errors (1xxx series)
    constexpr std::string_view INVALID_CARD       = "1001";
    constexpr std::string_view CARD_EXPIRED       = "1002";
    constexpr std::string_view CARD_BLOCKED       = "1003";

    // PIN errors (2xxx series)
    constexpr std::string_view INVALID_PIN        = "2001";
    constexpr std::string_view PIN_LOCKED         = "2002";

    // Account/Amount errors (3xxx series)
    constexpr std::string_view INSUFFICIENT_FUNDS = "3001";
    constexpr std::string_view EXCEEDS_LIMIT      = "3002";
    constexpr std::string_view ACCOUNT_FROZEN     = "3003";
    constexpr std::string_view ACCOUNT_CLOSED     = "3004";
    constexpr std::string_view INVALID_AMOUNT     = "3005";

    // System errors (9xxx series)
    constexpr std::string_view SYSTEM_ERROR       = "9001";
    constexpr std::string_view DB_ERROR           = "9002";
    constexpr std::string_view TIMEOUT            = "9003";

    /**
     * @brief Check if code indicates success
     * COBOL equivalent: IF TRAN-RESPONSE-CODE = RESP-SUCCESS
     */
    [[nodiscard]] constexpr bool isSuccess(std::string_view code) noexcept {
        return code == SUCCESS;
    }

    /**
     * @brief Check if code is a card error (1xxx)
     */
    [[nodiscard]] constexpr bool isCardError(std::string_view code) noexcept {
        return !code.empty() && code[0] == '1';
    }

    /**
     * @brief Check if code is a PIN error (2xxx)
     */
    [[nodiscard]] constexpr bool isPinError(std::string_view code) noexcept {
        return !code.empty() && code[0] == '2';
    }

    /**
     * @brief Check if code is an account/amount error (3xxx)
     */
    [[nodiscard]] constexpr bool isAccountError(std::string_view code) noexcept {
        return !code.empty() && code[0] == '3';
    }

    /**
     * @brief Check if code is a system error (9xxx)
     */
    [[nodiscard]] constexpr bool isSystemError(std::string_view code) noexcept {
        return !code.empty() && code[0] == '9';
    }
}

// ============================================================================
// Response Messages
// ============================================================================

/**
 * @brief ATM Messages matching COBOL ATM-MESSAGES
 *
 * COBOL:
 *   01  ATM-MESSAGES.
 *       05  MSG-SUCCESS                 PIC X(40)
 *           VALUE 'TRANSACTION COMPLETED SUCCESSFULLY'.
 *       ...
 *
 * Each message is max 40 characters (PIC X(40)) per COBOL spec.
 * Using constexpr for compile-time evaluation.
 */
namespace ResponseMessage {
    // Max message length from COBOL PIC X(40)
    constexpr size_t MAX_LENGTH = 40;

    constexpr std::string_view SUCCESS =
        "TRANSACTION COMPLETED SUCCESSFULLY";

    constexpr std::string_view INVALID_CARD =
        "CARD NOT RECOGNIZED";

    constexpr std::string_view CARD_EXPIRED =
        "CARD HAS EXPIRED";

    constexpr std::string_view CARD_BLOCKED =
        "CARD IS BLOCKED - CONTACT BANK";

    constexpr std::string_view INVALID_PIN =
        "INCORRECT PIN ENTERED";

    constexpr std::string_view PIN_LOCKED =
        "PIN LOCKED - CONTACT BANK";

    constexpr std::string_view INSUFFICIENT_FUNDS =
        "INSUFFICIENT FUNDS";

    constexpr std::string_view EXCEEDS_LIMIT =
        "AMOUNT EXCEEDS DAILY LIMIT";

    constexpr std::string_view ACCOUNT_FROZEN =
        "ACCOUNT FROZEN - CONTACT BANK";

    constexpr std::string_view ACCOUNT_CLOSED =
        "ACCOUNT IS CLOSED";

    constexpr std::string_view INVALID_AMOUNT =
        "INVALID AMOUNT ENTERED";

    constexpr std::string_view SYSTEM_ERROR =
        "SYSTEM ERROR - TRY AGAIN LATER";

    constexpr std::string_view DB_ERROR =
        "DATABASE ERROR - TRY AGAIN LATER";

    constexpr std::string_view TIMEOUT =
        "REQUEST TIMEOUT - TRY AGAIN";
}

// ============================================================================
// Response Code/Message Mapping
// ============================================================================

/**
 * @struct ResponseEntry
 * @brief Single code-message pair (immutable)
 */
struct ResponseEntry {
    std::string_view code;
    std::string_view message;
};

/**
 * @brief Complete response table matching COBOL structure
 *
 * This mirrors the COBOL pattern of having parallel structures
 * ATM-RESPONSE-CODES and ATM-MESSAGES that are logically linked.
 */
constexpr std::array<ResponseEntry, 14> RESPONSE_TABLE = {{
    {ResponseCode::SUCCESS,            ResponseMessage::SUCCESS},
    {ResponseCode::INVALID_CARD,       ResponseMessage::INVALID_CARD},
    {ResponseCode::CARD_EXPIRED,       ResponseMessage::CARD_EXPIRED},
    {ResponseCode::CARD_BLOCKED,       ResponseMessage::CARD_BLOCKED},
    {ResponseCode::INVALID_PIN,        ResponseMessage::INVALID_PIN},
    {ResponseCode::PIN_LOCKED,         ResponseMessage::PIN_LOCKED},
    {ResponseCode::INSUFFICIENT_FUNDS, ResponseMessage::INSUFFICIENT_FUNDS},
    {ResponseCode::EXCEEDS_LIMIT,      ResponseMessage::EXCEEDS_LIMIT},
    {ResponseCode::ACCOUNT_FROZEN,     ResponseMessage::ACCOUNT_FROZEN},
    {ResponseCode::ACCOUNT_CLOSED,     ResponseMessage::ACCOUNT_CLOSED},
    {ResponseCode::INVALID_AMOUNT,     ResponseMessage::INVALID_AMOUNT},
    {ResponseCode::SYSTEM_ERROR,       ResponseMessage::SYSTEM_ERROR},
    {ResponseCode::DB_ERROR,           ResponseMessage::DB_ERROR},
    {ResponseCode::TIMEOUT,            ResponseMessage::TIMEOUT}
}};

/**
 * @brief Get message for a response code
 *
 * COBOL equivalent of table lookup via SEARCH or EVALUATE:
 *   EVALUATE TRAN-RESPONSE-CODE
 *       WHEN RESP-SUCCESS
 *           MOVE MSG-SUCCESS TO WS-DISPLAY-MESSAGE
 *       WHEN RESP-INVALID-CARD
 *           MOVE MSG-INVALID-CARD TO WS-DISPLAY-MESSAGE
 *       ...
 *   END-EVALUATE
 *
 * @param code The 4-character response code
 * @return Message string or "UNKNOWN ERROR" if not found
 */
[[nodiscard]] inline std::string_view getMessageForCode(std::string_view code) noexcept {
    for (const auto& entry : RESPONSE_TABLE) {
        if (entry.code == code) {
            return entry.message;
        }
    }
    return "UNKNOWN ERROR";
}

/**
 * @brief Get code for a message (reverse lookup)
 * @param message The message text
 * @return Code or nullopt if not found
 */
[[nodiscard]] inline std::optional<std::string_view> getCodeForMessage(std::string_view message) noexcept {
    for (const auto& entry : RESPONSE_TABLE) {
        if (entry.message == message) {
            return entry.code;
        }
    }
    return std::nullopt;
}

// ============================================================================
// ATMResponse Class (Complete Response Object)
// ============================================================================

/**
 * @class ATMResponse
 * @brief Combines response code and message (immutable value object)
 *
 * Represents a complete ATM response matching COBOL usage pattern:
 *   MOVE RESP-SUCCESS TO WS-RESPONSE-CODE
 *   MOVE MSG-SUCCESS TO WS-RESPONSE-MESSAGE
 */
class ATMResponse {
public:
    /**
     * @brief Create response from code (message auto-populated)
     */
    explicit ATMResponse(std::string_view code) noexcept
        : code_(code)
        , message_(getMessageForCode(code)) {}

    /**
     * @brief Create response with explicit code and message
     */
    ATMResponse(std::string_view code, std::string_view message) noexcept
        : code_(code)
        , message_(message) {}

    // Factory methods matching COBOL patterns
    [[nodiscard]] static ATMResponse success() noexcept {
        return ATMResponse(ResponseCode::SUCCESS);
    }

    [[nodiscard]] static ATMResponse invalidCard() noexcept {
        return ATMResponse(ResponseCode::INVALID_CARD);
    }

    [[nodiscard]] static ATMResponse cardExpired() noexcept {
        return ATMResponse(ResponseCode::CARD_EXPIRED);
    }

    [[nodiscard]] static ATMResponse cardBlocked() noexcept {
        return ATMResponse(ResponseCode::CARD_BLOCKED);
    }

    [[nodiscard]] static ATMResponse invalidPin() noexcept {
        return ATMResponse(ResponseCode::INVALID_PIN);
    }

    [[nodiscard]] static ATMResponse pinLocked() noexcept {
        return ATMResponse(ResponseCode::PIN_LOCKED);
    }

    [[nodiscard]] static ATMResponse insufficientFunds() noexcept {
        return ATMResponse(ResponseCode::INSUFFICIENT_FUNDS);
    }

    [[nodiscard]] static ATMResponse exceedsLimit() noexcept {
        return ATMResponse(ResponseCode::EXCEEDS_LIMIT);
    }

    [[nodiscard]] static ATMResponse accountFrozen() noexcept {
        return ATMResponse(ResponseCode::ACCOUNT_FROZEN);
    }

    [[nodiscard]] static ATMResponse accountClosed() noexcept {
        return ATMResponse(ResponseCode::ACCOUNT_CLOSED);
    }

    [[nodiscard]] static ATMResponse invalidAmount() noexcept {
        return ATMResponse(ResponseCode::INVALID_AMOUNT);
    }

    [[nodiscard]] static ATMResponse systemError() noexcept {
        return ATMResponse(ResponseCode::SYSTEM_ERROR);
    }

    [[nodiscard]] static ATMResponse dbError() noexcept {
        return ATMResponse(ResponseCode::DB_ERROR);
    }

    [[nodiscard]] static ATMResponse timeout() noexcept {
        return ATMResponse(ResponseCode::TIMEOUT);
    }

    // Accessors
    [[nodiscard]] std::string_view code() const noexcept { return code_; }
    [[nodiscard]] std::string_view message() const noexcept { return message_; }

    // Status checks (COBOL level 88 equivalent)
    [[nodiscard]] bool isSuccess() const noexcept {
        return ResponseCode::isSuccess(code_);
    }

    [[nodiscard]] bool isError() const noexcept {
        return !isSuccess();
    }

    [[nodiscard]] bool isCardError() const noexcept {
        return ResponseCode::isCardError(code_);
    }

    [[nodiscard]] bool isPinError() const noexcept {
        return ResponseCode::isPinError(code_);
    }

    [[nodiscard]] bool isAccountError() const noexcept {
        return ResponseCode::isAccountError(code_);
    }

    [[nodiscard]] bool isSystemError() const noexcept {
        return ResponseCode::isSystemError(code_);
    }

private:
    std::string_view code_;
    std::string_view message_;
};

} // namespace atm

#endif // ATM_COMMON_RESPONSE_CODES_HPP
