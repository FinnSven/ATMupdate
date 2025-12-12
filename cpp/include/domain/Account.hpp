/**
 * @file Account.hpp
 * @brief Account domain entity with Builder pattern
 *
 * Based on patterns from:
 *   - "Hands-On Design Patterns with C++" (Ch. 9 - Builder pattern)
 *   - "Expert C++" (Immutability, value semantics)
 *   - "Software Architecture with C++" (Domain-Driven Design)
 *
 * Translation from COBOL copybook: ACCT-REC.cpy
 *
 * Key improvements:
 *   1. Builder pattern for complex object construction
 *   2. Immutable balances via copy-on-write semantics
 *   3. Strong typing with AccountNumber, Money types
 *   4. constexpr where possible
 *   5. Result<T> for operations that can fail
 */

#ifndef ATM_DOMAIN_ACCOUNT_HPP
#define ATM_DOMAIN_ACCOUNT_HPP

#include "../common/Result.hpp"
#include "../common/Money.hpp"
#include "../common/StrongTypes.hpp"
#include <string>
#include <chrono>
#include <optional>

namespace atm {

/**
 * @enum AccountType
 * @brief Account classification
 *
 * COBOL:
 *   05 ACCT-TYPE PIC X(02).
 *       88 ACCT-CHECKING     VALUE 'CH'.
 *       88 ACCT-SAVINGS      VALUE 'SV'.
 *       88 ACCT-MONEY-MARKET VALUE 'MM'.
 */
enum class AccountType : uint8_t {
    Checking,
    Savings,
    MoneyMarket
};

[[nodiscard]] constexpr const char* accountTypeCode(AccountType type) noexcept {
    switch (type) {
        case AccountType::Checking:    return "CH";
        case AccountType::Savings:     return "SV";
        case AccountType::MoneyMarket: return "MM";
        default: return "??";
    }
}

[[nodiscard]] constexpr const char* accountTypeName(AccountType type) noexcept {
    switch (type) {
        case AccountType::Checking:    return "Checking";
        case AccountType::Savings:     return "Savings";
        case AccountType::MoneyMarket: return "Money Market";
        default: return "Unknown";
    }
}

/**
 * @enum AccountStatus
 * @brief Account operational status
 *
 * COBOL:
 *   05 ACCT-STATUS PIC X(01).
 *       88 ACCT-ACTIVE VALUE 'A'.
 *       88 ACCT-FROZEN VALUE 'F'.
 *       88 ACCT-CLOSED VALUE 'C'.
 */
enum class AccountStatus : char {
    Active = 'A',
    Frozen = 'F',
    Closed = 'C'
};

[[nodiscard]] constexpr bool isAccountActive(AccountStatus status) noexcept {
    return status == AccountStatus::Active;
}

/**
 * @struct AccountHolder
 * @brief Account holder information (immutable value object)
 *
 * COBOL: 05 ACCT-HOLDER-INFO group
 */
struct AccountHolder {
    std::string name;    // ACCT-HOLDER-NAME PIC X(40)
    std::string id;      // ACCT-HOLDER-ID   PIC X(12)

    [[nodiscard]] bool isValid() const noexcept {
        return !name.empty() && !id.empty();
    }
};

/**
 * @struct AccountBalances
 * @brief Account balance information (immutable value object)
 *
 * COBOL: 05 ACCT-BALANCES group
 */
struct AccountBalances {
    GBP current;      // ACCT-CURRENT-BAL   PIC S9(13)V99 COMP-3
    GBP available;    // ACCT-AVAILABLE-BAL PIC S9(13)V99 COMP-3
    GBP held;         // ACCT-HOLD-AMOUNT   PIC S9(13)V99 COMP-3

    [[nodiscard]] static constexpr AccountBalances zero() noexcept {
        return {GBP::zero(), GBP::zero(), GBP::zero()};
    }

    // Create new balances with updated current
    [[nodiscard]] AccountBalances withCurrent(GBP newCurrent) const noexcept {
        return {newCurrent, available, held};
    }

    // Create new balances with updated available
    [[nodiscard]] AccountBalances withAvailable(GBP newAvailable) const noexcept {
        return {current, newAvailable, held};
    }

    // Create new balances with updated held
    [[nodiscard]] AccountBalances withHeld(GBP newHeld) const noexcept {
        return {current, available, newHeld};
    }
};

/**
 * @struct AccountLimits
 * @brief Transaction limits (immutable value object)
 *
 * COBOL: 05 ACCT-LIMITS group
 */
struct AccountLimits {
    GBP dailyWithdrawalLimit;    // ACCT-DAILY-LIMIT PIC S9(09)V99 COMP-3
    GBP dailyWithdrawn;          // ACCT-DAILY-WITHDRAWN PIC S9(09)V99 COMP-3

    [[nodiscard]] constexpr GBP remaining() const noexcept {
        return dailyWithdrawalLimit - dailyWithdrawn;
    }

    [[nodiscard]] constexpr bool canWithdraw(GBP amount) const noexcept {
        return amount <= remaining();
    }

    // Create new limits with updated withdrawn amount
    [[nodiscard]] AccountLimits withWithdrawn(GBP amount) const noexcept {
        return {dailyWithdrawalLimit, dailyWithdrawn + amount};
    }

    // Reset daily withdrawn (for new day)
    [[nodiscard]] AccountLimits resetDaily() const noexcept {
        return {dailyWithdrawalLimit, GBP::zero()};
    }

    // Default limits
    [[nodiscard]] static constexpr AccountLimits defaultLimits() noexcept {
        return {GBP::fromMajor(500), GBP::zero()};  // £500 daily limit
    }
};

/**
 * @struct PinInfo
 * @brief PIN-related data
 *
 * COBOL: 05 ACCT-PIN-DATA group
 */
struct PinInfo {
    PinHash hash;         // ACCT-PIN-HASH PIC X(64)
    int failedAttempts;   // ACCT-PIN-ATTEMPTS PIC 9(01)

    static constexpr int MAX_ATTEMPTS = 3;

    [[nodiscard]] constexpr bool isLocked() const noexcept {
        return failedAttempts >= MAX_ATTEMPTS;
    }

    [[nodiscard]] constexpr int attemptsRemaining() const noexcept {
        return MAX_ATTEMPTS - failedAttempts;
    }

    // Create with incremented failed attempts
    [[nodiscard]] PinInfo withFailedAttempt() const {
        return {hash, failedAttempts + 1};
    }

    // Create with reset attempts
    [[nodiscard]] PinInfo withResetAttempts() const {
        return {hash, 0};
    }

    // Create with new hash
    [[nodiscard]] PinInfo withNewHash(PinHash newHash) const {
        return {std::move(newHash), 0};
    }
};

// Forward declaration for Builder
class Account;

/**
 * @class AccountBuilder
 * @brief Builder for Account construction
 *
 * Based on "Hands-On Design Patterns with C++" Ch. 9
 *
 * Usage:
 *   auto account = Account::builder()
 *       .number(AccountNumber("1234567890123456"))
 *       .type(AccountType::Checking)
 *       .holder("John Doe", "ID12345")
 *       .initialBalance(GBP::fromMajor(1000))
 *       .build();
 */
class AccountBuilder {
public:
    AccountBuilder& number(AccountNumber num) {
        number_ = std::move(num);
        return *this;
    }

    AccountBuilder& type(AccountType t) {
        type_ = t;
        return *this;
    }

    AccountBuilder& status(AccountStatus s) {
        status_ = s;
        return *this;
    }

    AccountBuilder& holder(std::string name, std::string id) {
        holder_ = AccountHolder{std::move(name), std::move(id)};
        return *this;
    }

    AccountBuilder& holder(AccountHolder h) {
        holder_ = std::move(h);
        return *this;
    }

    AccountBuilder& initialBalance(GBP amount) {
        balances_ = AccountBalances{amount, amount, GBP::zero()};
        return *this;
    }

    AccountBuilder& balances(AccountBalances bal) {
        balances_ = bal;
        return *this;
    }

    AccountBuilder& limits(AccountLimits lim) {
        limits_ = lim;
        return *this;
    }

    AccountBuilder& dailyLimit(GBP limit) {
        limits_.dailyWithdrawalLimit = limit;
        return *this;
    }

    AccountBuilder& pinHash(PinHash hash) {
        pinInfo_.hash = std::move(hash);
        return *this;
    }

    AccountBuilder& pinInfo(PinInfo info) {
        pinInfo_ = std::move(info);
        return *this;
    }

    [[nodiscard]] Result<Account> build() const;

private:
    AccountNumber number_;
    AccountType type_ = AccountType::Checking;
    AccountStatus status_ = AccountStatus::Active;
    AccountHolder holder_;
    AccountBalances balances_ = AccountBalances::zero();
    AccountLimits limits_ = AccountLimits::defaultLimits();
    PinInfo pinInfo_{PinHash{}, 0};
};

/**
 * @class Account
 * @brief Account domain entity
 *
 * Translates COBOL 01 ACCOUNT-RECORD
 *
 * Design principles:
 *   - Immutable core data (use with* methods for modifications)
 *   - Value semantics (cheap to copy - only holds data)
 *   - Builder for construction
 *   - Result<T> for fallible operations
 */
class Account {
public:
    // Factory method to get builder
    [[nodiscard]] static AccountBuilder builder() {
        return AccountBuilder{};
    }

    // Accessors (all const and noexcept)
    [[nodiscard]] const AccountNumber& number() const noexcept { return number_; }
    [[nodiscard]] AccountType type() const noexcept { return type_; }
    [[nodiscard]] AccountStatus status() const noexcept { return status_; }
    [[nodiscard]] const AccountHolder& holder() const noexcept { return holder_; }
    [[nodiscard]] const AccountBalances& balances() const noexcept { return balances_; }
    [[nodiscard]] const AccountLimits& limits() const noexcept { return limits_; }
    [[nodiscard]] const PinInfo& pinInfo() const noexcept { return pinInfo_; }

    // Convenience accessors
    [[nodiscard]] GBP currentBalance() const noexcept { return balances_.current; }
    [[nodiscard]] GBP availableBalance() const noexcept { return balances_.available; }

    // Status checks (translate COBOL level 88 conditions)
    [[nodiscard]] bool isActive() const noexcept { return status_ == AccountStatus::Active; }
    [[nodiscard]] bool isFrozen() const noexcept { return status_ == AccountStatus::Frozen; }
    [[nodiscard]] bool isClosed() const noexcept { return status_ == AccountStatus::Closed; }
    [[nodiscard]] bool isPinLocked() const noexcept { return pinInfo_.isLocked(); }

    // Validation
    [[nodiscard]] bool canWithdraw(GBP amount) const noexcept {
        return isActive() &&
               amount <= balances_.available &&
               limits_.canWithdraw(amount);
    }

    // Immutable update methods - return new Account with modification
    // (Copy-on-write semantics)

    [[nodiscard]] Account withStatus(AccountStatus newStatus) const {
        Account copy = *this;
        copy.status_ = newStatus;
        return copy;
    }

    [[nodiscard]] Account withBalances(AccountBalances newBalances) const {
        Account copy = *this;
        copy.balances_ = newBalances;
        return copy;
    }

    [[nodiscard]] Account withLimits(AccountLimits newLimits) const {
        Account copy = *this;
        copy.limits_ = newLimits;
        return copy;
    }

    [[nodiscard]] Account withPinInfo(PinInfo newPinInfo) const {
        Account copy = *this;
        copy.pinInfo_ = std::move(newPinInfo);
        return copy;
    }

    /**
     * @brief Debit (withdraw) from account
     *
     * Returns new Account with updated balances, or error.
     *
     * COBOL:
     *   SUBTRACT WS-AMOUNT FROM ACCT-CURRENT-BAL
     *   SUBTRACT WS-AMOUNT FROM ACCT-AVAILABLE-BAL
     *   ADD WS-AMOUNT TO ACCT-DAILY-WITHDRAWN
     */
    [[nodiscard]] Result<Account> debit(GBP amount) const {
        if (!isActive()) {
            return Error::accountFrozen();
        }
        if (amount > balances_.available) {
            return Error::insufficientFunds();
        }
        if (!limits_.canWithdraw(amount)) {
            return Error::exceedsLimit();
        }

        Account updated = *this;
        updated.balances_.current -= amount;
        updated.balances_.available -= amount;
        updated.limits_ = limits_.withWithdrawn(amount);
        return updated;
    }

    /**
     * @brief Credit (deposit) to account
     *
     * COBOL:
     *   ADD WS-AMOUNT TO ACCT-CURRENT-BAL
     *   ADD WS-AMOUNT TO ACCT-AVAILABLE-BAL
     */
    [[nodiscard]] Result<Account> credit(GBP amount) const {
        if (!isActive()) {
            return Error::accountFrozen();
        }
        if (amount <= GBP::zero()) {
            return Error::invalidAmount();
        }

        Account updated = *this;
        updated.balances_.current += amount;
        updated.balances_.available += amount;
        return updated;
    }

    /**
     * @brief Record failed PIN attempt
     */
    [[nodiscard]] Account recordFailedPinAttempt() const {
        return withPinInfo(pinInfo_.withFailedAttempt());
    }

    /**
     * @brief Reset PIN attempts on successful login
     */
    [[nodiscard]] Account resetPinAttempts() const {
        return withPinInfo(pinInfo_.withResetAttempts());
    }

    /**
     * @brief Update PIN hash
     */
    [[nodiscard]] Account updatePinHash(PinHash newHash) const {
        return withPinInfo(pinInfo_.withNewHash(std::move(newHash)));
    }

private:
    friend class AccountBuilder;

    // Private constructor - use builder
    Account(AccountNumber number,
            AccountType type,
            AccountStatus status,
            AccountHolder holder,
            AccountBalances balances,
            AccountLimits limits,
            PinInfo pinInfo)
        : number_(std::move(number))
        , type_(type)
        , status_(status)
        , holder_(std::move(holder))
        , balances_(balances)
        , limits_(limits)
        , pinInfo_(std::move(pinInfo)) {}

    AccountNumber number_;
    AccountType type_;
    AccountStatus status_;
    AccountHolder holder_;
    AccountBalances balances_;
    AccountLimits limits_;
    PinInfo pinInfo_;
};

// Builder build() implementation
inline Result<Account> AccountBuilder::build() const {
    // Validation
    if (number_.empty()) {
        return Error(9001, "Account number is required");
    }
    if (!holder_.isValid()) {
        return Error(9001, "Account holder information is required");
    }

    return Account(
        number_,
        type_,
        status_,
        holder_,
        balances_,
        limits_,
        pinInfo_
    );
}

} // namespace atm

#endif // ATM_DOMAIN_ACCOUNT_HPP
