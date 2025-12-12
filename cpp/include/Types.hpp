/**
 * @file Types.hpp
 * @brief Common types and enumerations for ATM system
 *
 * Translation from COBOL copybooks:
 *   - ATM-MSG.cpy -> ResponseCode enum and messages
 *   - Level 88 conditions -> enum classes
 *
 * @note COBOL Level 88 translation example:
 *   COBOL:
 *     05  ACCT-STATUS PIC X(01).
 *         88  ACCT-ACTIVE  VALUE 'A'.
 *         88  ACCT-FROZEN  VALUE 'F'.
 *         88  ACCT-CLOSED  VALUE 'C'.
 *
 *   C++:
 *     enum class AccountStatus { Active = 'A', Frozen = 'F', Closed = 'C' };
 */

#ifndef ATM_TYPES_HPP
#define ATM_TYPES_HPP

#include <string>
#include <cstdint>
#include <chrono>

namespace atm {

// Type aliases for clarity
using AccountNumber = std::string;  // PIC X(16)
using CardNumber = std::string;     // PIC X(16)
using TransactionId = std::string;  // PIC X(20)
using PinHash = std::string;        // PIC X(64)
using Date = uint32_t;              // PIC 9(08) - YYYYMMDD format
using Time = uint32_t;              // PIC 9(06) - HHMMSS format

/**
 * @enum AccountType
 * @brief Translates COBOL ACCT-TYPE with level 88 conditions
 *
 * COBOL:
 *   05  ACCT-TYPE PIC X(02).
 *       88  ACCT-CHECKING      VALUE 'CH'.
 *       88  ACCT-SAVINGS       VALUE 'SV'.
 *       88  ACCT-MONEY-MARKET  VALUE 'MM'.
 */
enum class AccountType {
    Checking,     // 'CH'
    Savings,      // 'SV'
    MoneyMarket   // 'MM'
};

inline std::string accountTypeToString(AccountType type) {
    switch (type) {
        case AccountType::Checking:    return "CH";
        case AccountType::Savings:     return "SV";
        case AccountType::MoneyMarket: return "MM";
        default: return "??";
    }
}

inline AccountType stringToAccountType(const std::string& str) {
    if (str == "CH") return AccountType::Checking;
    if (str == "SV") return AccountType::Savings;
    if (str == "MM") return AccountType::MoneyMarket;
    return AccountType::Checking;  // Default
}

/**
 * @enum AccountStatus
 * @brief Translates COBOL ACCT-STATUS with level 88 conditions
 */
enum class AccountStatus {
    Active = 'A',
    Frozen = 'F',
    Closed = 'C'
};

inline char accountStatusToChar(AccountStatus status) {
    return static_cast<char>(status);
}

inline AccountStatus charToAccountStatus(char c) {
    switch (c) {
        case 'A': return AccountStatus::Active;
        case 'F': return AccountStatus::Frozen;
        case 'C': return AccountStatus::Closed;
        default:  return AccountStatus::Closed;
    }
}

/**
 * @enum CardStatus
 * @brief Translates COBOL CARD-STATUS with level 88 conditions
 *
 * COBOL:
 *   05  CARD-STATUS PIC X(01).
 *       88  CARD-ACTIVE          VALUE 'A'.
 *       88  CARD-BLOCKED         VALUE 'B'.
 *       88  CARD-EXPIRED         VALUE 'E'.
 *       88  CARD-REPORTED-LOST   VALUE 'L'.
 *       88  CARD-REPORTED-STOLEN VALUE 'S'.
 */
enum class CardStatus {
    Active = 'A',
    Blocked = 'B',
    Expired = 'E',
    Lost = 'L',
    Stolen = 'S'
};

inline bool isCardUsable(CardStatus status) {
    return status == CardStatus::Active;
}

/**
 * @enum CardType
 * @brief Translates COBOL CARD-TYPE with level 88 conditions
 */
enum class CardType {
    Debit,   // 'DB'
    Credit   // 'CR'
};

/**
 * @enum TransactionType
 * @brief Translates COBOL TRAN-TYPE with level 88 conditions
 *
 * COBOL:
 *   05  TRAN-TYPE PIC X(03).
 *       88  TRAN-WITHDRAWAL  VALUE 'WDR'.
 *       88  TRAN-DEPOSIT     VALUE 'DEP'.
 *       88  TRAN-TRANSFER    VALUE 'TRF'.
 *       88  TRAN-INQUIRY     VALUE 'INQ'.
 *       88  TRAN-PIN-CHANGE  VALUE 'PIN'.
 */
enum class TransactionType {
    Withdrawal,  // 'WDR'
    Deposit,     // 'DEP'
    Transfer,    // 'TRF'
    Inquiry,     // 'INQ'
    PinChange    // 'PIN'
};

inline std::string transactionTypeToString(TransactionType type) {
    switch (type) {
        case TransactionType::Withdrawal: return "WDR";
        case TransactionType::Deposit:    return "DEP";
        case TransactionType::Transfer:   return "TRF";
        case TransactionType::Inquiry:    return "INQ";
        case TransactionType::PinChange:  return "PIN";
        default: return "???";
    }
}

inline std::string transactionTypeToDisplayString(TransactionType type) {
    switch (type) {
        case TransactionType::Withdrawal: return "WITHDRAWAL";
        case TransactionType::Deposit:    return "DEPOSIT";
        case TransactionType::Transfer:   return "TRANSFER";
        case TransactionType::Inquiry:    return "BALANCE INQUIRY";
        case TransactionType::PinChange:  return "PIN CHANGE";
        default: return "UNKNOWN";
    }
}

/**
 * @enum TransactionStatus
 * @brief Translates COBOL TRAN-STATUS with level 88 conditions
 */
enum class TransactionStatus {
    Success,   // 'OK'
    Failed,    // 'FL'
    Pending,   // 'PN'
    Reversed   // 'RV'
};

inline std::string transactionStatusToString(TransactionStatus status) {
    switch (status) {
        case TransactionStatus::Success:  return "OK";
        case TransactionStatus::Failed:   return "FL";
        case TransactionStatus::Pending:  return "PN";
        case TransactionStatus::Reversed: return "RV";
        default: return "??";
    }
}

/**
 * @enum ResponseCode
 * @brief Translates ATM-MSG.cpy ATM-RESPONSE-CODES
 *
 * COBOL:
 *   05  RESP-SUCCESS           PIC X(04) VALUE '0000'.
 *   05  RESP-INVALID-CARD      PIC X(04) VALUE '1001'.
 *   ... etc
 */
enum class ResponseCode {
    Success = 0,

    // Card errors (1xxx)
    InvalidCard = 1001,
    CardExpired = 1002,
    CardBlocked = 1003,

    // PIN errors (2xxx)
    InvalidPin = 2001,
    PinLocked = 2002,
    PinFormatError = 2003,

    // Account/transaction errors (3xxx)
    InsufficientFunds = 3001,
    ExceedsLimit = 3002,
    AccountFrozen = 3003,
    AccountClosed = 3004,
    InvalidAmount = 3005,
    AccountNotFound = 3006,

    // ATM errors (4xxx)
    AtmEmpty = 4001,

    // Transaction log errors (5xxx)
    DuplicateTransaction = 5001,
    TransactionNotFound = 5002,

    // System errors (9xxx)
    SystemError = 9001,
    DatabaseError = 9002,
    Timeout = 9003
};

/**
 * @brief Get human-readable message for response code
 *
 * Translates ATM-MSG.cpy ATM-MESSAGES section
 */
inline std::string getResponseMessage(ResponseCode code) {
    switch (code) {
        case ResponseCode::Success:
            return "TRANSACTION COMPLETED SUCCESSFULLY";
        case ResponseCode::InvalidCard:
            return "CARD NOT RECOGNIZED";
        case ResponseCode::CardExpired:
            return "CARD HAS EXPIRED";
        case ResponseCode::CardBlocked:
            return "CARD IS BLOCKED - CONTACT BANK";
        case ResponseCode::InvalidPin:
            return "INCORRECT PIN ENTERED";
        case ResponseCode::PinLocked:
            return "PIN LOCKED - CONTACT BANK";
        case ResponseCode::PinFormatError:
            return "INVALID PIN FORMAT";
        case ResponseCode::InsufficientFunds:
            return "INSUFFICIENT FUNDS";
        case ResponseCode::ExceedsLimit:
            return "AMOUNT EXCEEDS DAILY LIMIT";
        case ResponseCode::AccountFrozen:
            return "ACCOUNT FROZEN - CONTACT BANK";
        case ResponseCode::AccountClosed:
            return "ACCOUNT IS CLOSED";
        case ResponseCode::InvalidAmount:
            return "INVALID AMOUNT ENTERED";
        case ResponseCode::AccountNotFound:
            return "ACCOUNT NOT FOUND";
        case ResponseCode::AtmEmpty:
            return "ATM CANNOT DISPENSE THIS AMOUNT";
        case ResponseCode::DuplicateTransaction:
            return "DUPLICATE TRANSACTION ID";
        case ResponseCode::TransactionNotFound:
            return "TRANSACTION NOT FOUND";
        case ResponseCode::SystemError:
        case ResponseCode::DatabaseError:
        case ResponseCode::Timeout:
            return "SYSTEM ERROR - TRY AGAIN LATER";
        default:
            return "UNKNOWN ERROR";
    }
}

/**
 * @enum MenuOption
 * @brief ATM menu selection options
 *
 * Translates COBOL WS-INPUT-OPTION with level 88 conditions
 */
enum class MenuOption {
    BalanceInquiry = 1,
    Withdrawal = 2,
    Deposit = 3,
    Transfer = 4,
    PinChange = 5,
    Exit = 9
};

/**
 * @enum PinStrength
 * @brief PIN strength assessment levels
 */
enum class PinStrength {
    Weak = 1,
    Medium = 2,
    Strong = 3
};

/**
 * @enum AuditSeverity
 * @brief Audit log severity levels
 *
 * Translates COBOL AUD-SEVERITY with level 88 conditions
 */
enum class AuditSeverity {
    Info = 'I',
    Warning = 'W',
    Error = 'E',
    Critical = 'C'
};

/**
 * @brief Get current date in YYYYMMDD format
 *
 * Replaces COBOL: ACCEPT WS-CURRENT-DATE FROM DATE YYYYMMDD
 */
inline Date getCurrentDate() {
    auto now = std::chrono::system_clock::now();
    auto time_t_now = std::chrono::system_clock::to_time_t(now);
    auto* tm = std::localtime(&time_t_now);

    return (tm->tm_year + 1900) * 10000 +
           (tm->tm_mon + 1) * 100 +
           tm->tm_mday;
}

/**
 * @brief Get current time in HHMMSS format
 *
 * Replaces COBOL: ACCEPT WS-CURRENT-TIME FROM TIME
 */
inline Time getCurrentTime() {
    auto now = std::chrono::system_clock::now();
    auto time_t_now = std::chrono::system_clock::to_time_t(now);
    auto* tm = std::localtime(&time_t_now);

    return tm->tm_hour * 10000 +
           tm->tm_min * 100 +
           tm->tm_sec;
}

/**
 * @brief Format date for display
 */
inline std::string formatDate(Date date) {
    int year = date / 10000;
    int month = (date / 100) % 100;
    int day = date % 100;

    char buf[11];
    snprintf(buf, sizeof(buf), "%04d/%02d/%02d", year, month, day);
    return std::string(buf);
}

/**
 * @brief Format time for display
 */
inline std::string formatTime(Time time) {
    int hour = time / 10000;
    int min = (time / 100) % 100;
    int sec = time % 100;

    char buf[9];
    snprintf(buf, sizeof(buf), "%02d:%02d:%02d", hour, min, sec);
    return std::string(buf);
}

} // namespace atm

#endif // ATM_TYPES_HPP
