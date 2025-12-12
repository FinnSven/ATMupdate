/**
 * @file Account.hpp
 * @brief Account record structure and operations
 *
 * Translation from COBOL copybook: ACCT-REC.cpy
 *
 * COBOL Record Layout:
 *   01  ACCOUNT-RECORD.
 *       05  ACCT-NUMBER           PIC X(16).
 *       05  ACCT-TYPE             PIC X(02).
 *       05  ACCT-STATUS           PIC X(01).
 *       05  ACCT-HOLDER-INFO.
 *           10  ACCT-HOLDER-NAME  PIC X(40).
 *           10  ACCT-HOLDER-ID    PIC X(12).
 *       05  ACCT-BALANCES.
 *           10  ACCT-CURRENT-BAL    PIC S9(13)V99 COMP-3.
 *           10  ACCT-AVAILABLE-BAL  PIC S9(13)V99 COMP-3.
 *           10  ACCT-HOLD-AMOUNT    PIC S9(13)V99 COMP-3.
 *       05  ACCT-LIMITS.
 *           10  ACCT-DAILY-LIMIT     PIC S9(09)V99 COMP-3.
 *           10  ACCT-DAILY-WITHDRAWN PIC S9(09)V99 COMP-3.
 *       05  ACCT-DATES.
 *           10  ACCT-OPEN-DATE      PIC 9(08).
 *           10  ACCT-LAST-ACTIVITY  PIC 9(08).
 *       05  ACCT-PIN-DATA.
 *           10  ACCT-PIN-HASH       PIC X(64).
 *           10  ACCT-PIN-ATTEMPTS   PIC 9(01).
 */

#ifndef ATM_ACCOUNT_HPP
#define ATM_ACCOUNT_HPP

#include "Types.hpp"
#include "Decimal.hpp"
#include <string>

namespace atm {

/**
 * @struct AccountHolderInfo
 * @brief Translates COBOL ACCT-HOLDER-INFO group
 */
struct AccountHolderInfo {
    std::string name;    // ACCT-HOLDER-NAME PIC X(40)
    std::string id;      // ACCT-HOLDER-ID   PIC X(12)
};

/**
 * @struct AccountBalances
 * @brief Translates COBOL ACCT-BALANCES group
 */
struct AccountBalances {
    Decimal currentBalance;    // ACCT-CURRENT-BAL   PIC S9(13)V99 COMP-3
    Decimal availableBalance;  // ACCT-AVAILABLE-BAL PIC S9(13)V99 COMP-3
    Decimal holdAmount;        // ACCT-HOLD-AMOUNT   PIC S9(13)V99 COMP-3
};

/**
 * @struct AccountLimits
 * @brief Translates COBOL ACCT-LIMITS group
 */
struct AccountLimits {
    Decimal dailyLimit;      // ACCT-DAILY-LIMIT     PIC S9(09)V99 COMP-3
    Decimal dailyWithdrawn;  // ACCT-DAILY-WITHDRAWN PIC S9(09)V99 COMP-3

    /**
     * @brief Calculate remaining daily withdrawal allowance
     *
     * COBOL equivalent:
     *   COMPUTE WS-DAILY-REMAINING = ACCT-DAILY-LIMIT - ACCT-DAILY-WITHDRAWN
     */
    Decimal getDailyRemaining() const {
        return dailyLimit - dailyWithdrawn;
    }
};

/**
 * @struct AccountDates
 * @brief Translates COBOL ACCT-DATES group
 */
struct AccountDates {
    Date openDate;       // ACCT-OPEN-DATE     PIC 9(08)
    Date lastActivity;   // ACCT-LAST-ACTIVITY PIC 9(08)
};

/**
 * @struct PinData
 * @brief Translates COBOL ACCT-PIN-DATA group
 */
struct PinData {
    PinHash hash;           // ACCT-PIN-HASH     PIC X(64)
    int failedAttempts;     // ACCT-PIN-ATTEMPTS PIC 9(01)

    static constexpr int MAX_PIN_ATTEMPTS = 3;

    /**
     * @brief Check if PIN is locked due to failed attempts
     *
     * Translates COBOL level 88:
     *   88  ACCT-PIN-LOCKED VALUE 3 THRU 9.
     */
    bool isLocked() const {
        return failedAttempts >= MAX_PIN_ATTEMPTS;
    }
};

/**
 * @class Account
 * @brief Complete account record - translates COBOL 01 ACCOUNT-RECORD
 */
class Account {
public:
    // Constructors
    Account() = default;

    Account(const AccountNumber& number,
            AccountType type,
            AccountStatus status)
        : number_(number)
        , type_(type)
        , status_(status) {}

    // Accessors (COBOL: direct field access)
    const AccountNumber& getNumber() const { return number_; }
    AccountType getType() const { return type_; }
    AccountStatus getStatus() const { return status_; }

    const AccountHolderInfo& getHolderInfo() const { return holderInfo_; }
    AccountHolderInfo& getHolderInfo() { return holderInfo_; }

    const AccountBalances& getBalances() const { return balances_; }
    AccountBalances& getBalances() { return balances_; }

    const AccountLimits& getLimits() const { return limits_; }
    AccountLimits& getLimits() { return limits_; }

    const AccountDates& getDates() const { return dates_; }
    AccountDates& getDates() { return dates_; }

    const PinData& getPinData() const { return pinData_; }
    PinData& getPinData() { return pinData_; }

    // Mutators
    void setStatus(AccountStatus status) { status_ = status; }

    /**
     * @brief Check if account is active
     *
     * Translates COBOL level 88:
     *   IF ACCT-ACTIVE
     */
    bool isActive() const {
        return status_ == AccountStatus::Active;
    }

    /**
     * @brief Check if account is frozen
     *
     * Translates COBOL level 88:
     *   IF ACCT-FROZEN
     */
    bool isFrozen() const {
        return status_ == AccountStatus::Frozen;
    }

    /**
     * @brief Check if account is closed
     *
     * Translates COBOL level 88:
     *   IF ACCT-CLOSED
     */
    bool isClosed() const {
        return status_ == AccountStatus::Closed;
    }

    /**
     * @brief Debit (subtract) amount from account
     *
     * COBOL equivalent:
     *   SUBTRACT WS-AMOUNT FROM ACCT-CURRENT-BAL
     *   SUBTRACT WS-AMOUNT FROM ACCT-AVAILABLE-BAL
     *   ADD WS-AMOUNT TO ACCT-DAILY-WITHDRAWN
     */
    void debit(const Decimal& amount) {
        balances_.currentBalance -= amount;
        balances_.availableBalance -= amount;
        limits_.dailyWithdrawn += amount;
        dates_.lastActivity = getCurrentDate();
    }

    /**
     * @brief Credit (add) amount to account
     *
     * COBOL equivalent:
     *   ADD WS-AMOUNT TO ACCT-CURRENT-BAL
     *   ADD WS-AMOUNT TO ACCT-AVAILABLE-BAL
     */
    void credit(const Decimal& amount) {
        balances_.currentBalance += amount;
        balances_.availableBalance += amount;
        dates_.lastActivity = getCurrentDate();
    }

    /**
     * @brief Record failed PIN attempt
     *
     * COBOL equivalent:
     *   ADD 1 TO ACCT-PIN-ATTEMPTS
     */
    void recordFailedPinAttempt() {
        pinData_.failedAttempts++;
    }

    /**
     * @brief Reset PIN attempt counter on successful login
     *
     * COBOL equivalent:
     *   MOVE 0 TO ACCT-PIN-ATTEMPTS
     */
    void resetPinAttempts() {
        pinData_.failedAttempts = 0;
    }

    /**
     * @brief Update PIN hash
     *
     * COBOL equivalent:
     *   MOVE WS-NEW-PIN-HASH TO ACCT-PIN-HASH
     */
    void updatePinHash(const PinHash& newHash) {
        pinData_.hash = newHash;
        dates_.lastActivity = getCurrentDate();
    }

private:
    AccountNumber number_;           // ACCT-NUMBER
    AccountType type_ = AccountType::Checking;
    AccountStatus status_ = AccountStatus::Active;
    AccountHolderInfo holderInfo_;   // ACCT-HOLDER-INFO group
    AccountBalances balances_;       // ACCT-BALANCES group
    AccountLimits limits_;           // ACCT-LIMITS group
    AccountDates dates_;             // ACCT-DATES group
    PinData pinData_;                // ACCT-PIN-DATA group
};

} // namespace atm

#endif // ATM_ACCOUNT_HPP
