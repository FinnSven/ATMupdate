/**
 * @file Transaction.hpp
 * @brief Transaction domain entity - COBOL TRAN-REC.cpy translation
 *
 * COBOL Source: copybooks/TRAN-REC.cpy
 * IBM Reference: Enterprise COBOL for z/OS 6.5 Programming Guide
 *
 * Key COBOL-to-C++ mappings:
 *   - Level 88 conditions -> enum class + constexpr predicates
 *   - COMP-3 PIC S9(13)V99 -> Money<2> (scaled integer)
 *   - PIC X(n) -> std::string with fixed max length
 *   - PIC 9(n) -> uint32_t/uint64_t (unsigned numeric)
 *   - Group items (05, 10) -> nested structs
 *
 * C++ References:
 *   - "Hands-On Design Patterns with C++" (Builder, Value Objects)
 *   - "Expert C++" (constexpr, strong types)
 */

#ifndef ATM_DOMAIN_TRANSACTION_HPP
#define ATM_DOMAIN_TRANSACTION_HPP

#include "../common/Result.hpp"
#include "../common/Money.hpp"
#include "../common/StrongTypes.hpp"
#include <string>
#include <chrono>
#include <optional>
#include <ctime>
#include <iomanip>
#include <sstream>

namespace atm {

// ============================================================================
// COBOL Level 88 Translation: Transaction Types
// ============================================================================

/**
 * @enum TransactionType
 * @brief Maps to COBOL TRAN-TYPE with level 88 conditions
 *
 * COBOL:
 *   05  TRAN-TYPE                   PIC X(03).
 *       88  TRAN-WITHDRAWAL         VALUE 'WDR'.
 *       88  TRAN-DEPOSIT            VALUE 'DEP'.
 *       88  TRAN-TRANSFER           VALUE 'TRF'.
 *       88  TRAN-INQUIRY            VALUE 'INQ'.
 *       88  TRAN-PIN-CHANGE         VALUE 'PIN'.
 */
enum class TransactionType : uint8_t {
    Withdrawal,   // 'WDR'
    Deposit,      // 'DEP'
    Transfer,     // 'TRF'
    Inquiry,      // 'INQ'
    PinChange     // 'PIN'
};

/**
 * @brief COBOL-compatible type code (PIC X(03))
 * Matches exact COBOL VALUE clauses
 */
[[nodiscard]] constexpr const char* transactionTypeCode(TransactionType type) noexcept {
    switch (type) {
        case TransactionType::Withdrawal: return "WDR";
        case TransactionType::Deposit:    return "DEP";
        case TransactionType::Transfer:   return "TRF";
        case TransactionType::Inquiry:    return "INQ";
        case TransactionType::PinChange:  return "PIN";
        default: return "???";
    }
}

[[nodiscard]] constexpr const char* transactionTypeName(TransactionType type) noexcept {
    switch (type) {
        case TransactionType::Withdrawal: return "WITHDRAWAL";
        case TransactionType::Deposit:    return "DEPOSIT";
        case TransactionType::Transfer:   return "TRANSFER";
        case TransactionType::Inquiry:    return "BALANCE INQUIRY";
        case TransactionType::PinChange:  return "PIN CHANGE";
        default: return "UNKNOWN";
    }
}

// ============================================================================
// COBOL Level 88 Translation: Transaction Status
// ============================================================================

/**
 * @enum TransactionStatus
 * @brief Maps to COBOL TRAN-STATUS with level 88 conditions
 *
 * COBOL:
 *   05  TRAN-STATUS                 PIC X(02).
 *       88  TRAN-SUCCESS            VALUE 'OK'.
 *       88  TRAN-FAILED             VALUE 'FL'.
 *       88  TRAN-PENDING            VALUE 'PN'.
 *       88  TRAN-REVERSED           VALUE 'RV'.
 */
enum class TransactionStatus : uint8_t {
    Success,   // 'OK' - TRAN-SUCCESS
    Failed,    // 'FL' - TRAN-FAILED
    Pending,   // 'PN' - TRAN-PENDING
    Reversed   // 'RV' - TRAN-REVERSED
};

[[nodiscard]] constexpr const char* transactionStatusCode(TransactionStatus status) noexcept {
    switch (status) {
        case TransactionStatus::Success:  return "OK";
        case TransactionStatus::Failed:   return "FL";
        case TransactionStatus::Pending:  return "PN";
        case TransactionStatus::Reversed: return "RV";
        default: return "??";
    }
}

// ============================================================================
// COBOL Group Item: TRAN-DATETIME
// ============================================================================

/**
 * @struct TransactionDateTime
 * @brief Maps to COBOL TRAN-DATETIME group
 *
 * COBOL:
 *   05  TRAN-DATETIME.
 *       10  TRAN-DATE               PIC 9(08).
 *       10  TRAN-TIME               PIC 9(06).
 *
 * PIC 9(08) = YYYYMMDD format (20231215 = December 15, 2023)
 * PIC 9(06) = HHMMSS format (143052 = 14:30:52)
 */
struct TransactionDateTime {
    uint32_t date;  // PIC 9(08) - YYYYMMDD
    uint32_t time;  // PIC 9(06) - HHMMSS

    /**
     * @brief Create from system clock (now)
     */
    [[nodiscard]] static TransactionDateTime now() noexcept {
        auto now = std::chrono::system_clock::now();
        auto time_t = std::chrono::system_clock::to_time_t(now);
        std::tm* tm = std::localtime(&time_t);

        return {
            static_cast<uint32_t>(
                (tm->tm_year + 1900) * 10000 +
                (tm->tm_mon + 1) * 100 +
                tm->tm_mday
            ),
            static_cast<uint32_t>(
                tm->tm_hour * 10000 +
                tm->tm_min * 100 +
                tm->tm_sec
            )
        };
    }

    /**
     * @brief Extract year from COBOL date (YYYYMMDD)
     */
    [[nodiscard]] constexpr int year() const noexcept {
        return static_cast<int>(date / 10000);
    }

    /**
     * @brief Extract month from COBOL date (1-12)
     */
    [[nodiscard]] constexpr int month() const noexcept {
        return static_cast<int>((date % 10000) / 100);
    }

    /**
     * @brief Extract day from COBOL date (1-31)
     */
    [[nodiscard]] constexpr int day() const noexcept {
        return static_cast<int>(date % 100);
    }

    /**
     * @brief Extract hour from COBOL time (0-23)
     */
    [[nodiscard]] constexpr int hour() const noexcept {
        return static_cast<int>(time / 10000);
    }

    /**
     * @brief Extract minute from COBOL time (0-59)
     */
    [[nodiscard]] constexpr int minute() const noexcept {
        return static_cast<int>((time % 10000) / 100);
    }

    /**
     * @brief Extract second from COBOL time (0-59)
     */
    [[nodiscard]] constexpr int second() const noexcept {
        return static_cast<int>(time % 100);
    }

    /**
     * @brief Format as ISO 8601 string
     */
    [[nodiscard]] std::string toISOString() const {
        std::ostringstream oss;
        oss << std::setfill('0')
            << std::setw(4) << year() << "-"
            << std::setw(2) << month() << "-"
            << std::setw(2) << day() << "T"
            << std::setw(2) << hour() << ":"
            << std::setw(2) << minute() << ":"
            << std::setw(2) << second();
        return oss.str();
    }

    /**
     * @brief Format as COBOL-style string (YYYYMMDD HHMMSS)
     */
    [[nodiscard]] std::string toCOBOLString() const {
        std::ostringstream oss;
        oss << std::setfill('0')
            << std::setw(8) << date << " "
            << std::setw(6) << time;
        return oss.str();
    }
};

// ============================================================================
// COBOL Group Item: TRAN-ATM-INFO
// ============================================================================

/**
 * @struct ATMInfo
 * @brief Maps to COBOL TRAN-ATM-INFO group
 *
 * COBOL:
 *   05  TRAN-ATM-INFO.
 *       10  TRAN-ATM-ID             PIC X(10).
 *       10  TRAN-ATM-LOCATION       PIC X(30).
 */
struct ATMInfo {
    std::string id;        // PIC X(10) - max 10 chars
    std::string location;  // PIC X(30) - max 30 chars

    static constexpr size_t MAX_ID_LENGTH = 10;
    static constexpr size_t MAX_LOCATION_LENGTH = 30;

    /**
     * @brief Validate lengths match COBOL PIC definitions
     */
    [[nodiscard]] bool isValid() const noexcept {
        return id.length() <= MAX_ID_LENGTH &&
               location.length() <= MAX_LOCATION_LENGTH;
    }
};

// ============================================================================
// Transaction Builder (Forward Declaration)
// ============================================================================

class Transaction;

/**
 * @class TransactionBuilder
 * @brief Builder pattern for Transaction construction
 *
 * Follows COBOL record initialization patterns where
 * fields are populated step by step.
 */
class TransactionBuilder {
public:
    TransactionBuilder& id(TransactionId transId) {
        id_ = std::move(transId);
        return *this;
    }

    TransactionBuilder& type(TransactionType t) {
        type_ = t;
        return *this;
    }

    TransactionBuilder& account(AccountNumber acc) {
        account_ = std::move(acc);
        return *this;
    }

    TransactionBuilder& amount(GBP amt) {
        amount_ = amt;
        return *this;
    }

    TransactionBuilder& targetAccount(AccountNumber target) {
        targetAccount_ = std::move(target);
        return *this;
    }

    TransactionBuilder& atm(std::string atmId, std::string atmLocation) {
        atmInfo_ = ATMInfo{std::move(atmId), std::move(atmLocation)};
        return *this;
    }

    TransactionBuilder& card(CardNumber cardNum) {
        cardNumber_ = std::move(cardNum);
        return *this;
    }

    TransactionBuilder& status(TransactionStatus s) {
        status_ = s;
        return *this;
    }

    TransactionBuilder& responseCode(std::string code) {
        responseCode_ = std::move(code);
        return *this;
    }

    TransactionBuilder& balanceBefore(GBP balance) {
        balanceBefore_ = balance;
        return *this;
    }

    TransactionBuilder& balanceAfter(GBP balance) {
        balanceAfter_ = balance;
        return *this;
    }

    [[nodiscard]] Result<Transaction> build() const;

private:
    TransactionId id_;
    TransactionDateTime dateTime_ = TransactionDateTime::now();
    TransactionType type_ = TransactionType::Inquiry;
    AccountNumber account_;
    GBP amount_ = GBP::zero();
    AccountNumber targetAccount_;
    ATMInfo atmInfo_;
    CardNumber cardNumber_;
    TransactionStatus status_ = TransactionStatus::Pending;
    std::string responseCode_ = "0000";
    GBP balanceBefore_ = GBP::zero();
    GBP balanceAfter_ = GBP::zero();
};

// ============================================================================
// Transaction Entity
// ============================================================================

/**
 * @class Transaction
 * @brief Complete translation of COBOL TRANSACTION-RECORD (TRAN-REC.cpy)
 *
 * COBOL Record Structure:
 *   01  TRANSACTION-RECORD.
 *       05  TRAN-ID                     PIC X(20).
 *       05  TRAN-DATETIME.
 *           10  TRAN-DATE               PIC 9(08).
 *           10  TRAN-TIME               PIC 9(06).
 *       05  TRAN-TYPE                   PIC X(03).
 *       05  TRAN-ACCOUNT                PIC X(16).
 *       05  TRAN-AMOUNT                 PIC S9(13)V99 COMP-3.
 *       05  TRAN-TARGET-ACCOUNT         PIC X(16).
 *       05  TRAN-ATM-INFO.
 *           10  TRAN-ATM-ID             PIC X(10).
 *           10  TRAN-ATM-LOCATION       PIC X(30).
 *       05  TRAN-CARD-NUMBER            PIC X(16).
 *       05  TRAN-STATUS                 PIC X(02).
 *       05  TRAN-RESPONSE-CODE          PIC X(04).
 *       05  TRAN-BALANCE-BEFORE         PIC S9(13)V99 COMP-3.
 *       05  TRAN-BALANCE-AFTER          PIC S9(13)V99 COMP-3.
 *       05  TRAN-FILLER                 PIC X(30).
 *
 * Data Type Mapping:
 *   PIC S9(13)V99 COMP-3 -> GBP (Money<2>) - 15 digits, 2 decimal places
 *   PIC X(n) -> std::string with max length n
 *   PIC 9(n) -> uint32_t (for dates/times)
 */
class Transaction {
public:
    // Factory method
    [[nodiscard]] static TransactionBuilder builder() {
        return TransactionBuilder{};
    }

    // Accessors matching COBOL field names
    [[nodiscard]] const TransactionId& id() const noexcept { return id_; }
    [[nodiscard]] const TransactionDateTime& dateTime() const noexcept { return dateTime_; }
    [[nodiscard]] TransactionType type() const noexcept { return type_; }
    [[nodiscard]] const AccountNumber& account() const noexcept { return account_; }
    [[nodiscard]] GBP amount() const noexcept { return amount_; }
    [[nodiscard]] const AccountNumber& targetAccount() const noexcept { return targetAccount_; }
    [[nodiscard]] const ATMInfo& atmInfo() const noexcept { return atmInfo_; }
    [[nodiscard]] const CardNumber& cardNumber() const noexcept { return cardNumber_; }
    [[nodiscard]] TransactionStatus status() const noexcept { return status_; }
    [[nodiscard]] const std::string& responseCode() const noexcept { return responseCode_; }
    [[nodiscard]] GBP balanceBefore() const noexcept { return balanceBefore_; }
    [[nodiscard]] GBP balanceAfter() const noexcept { return balanceAfter_; }

    // COBOL Level 88 condition translations (predicates)
    // These map directly to the level 88 condition names

    /**
     * @brief COBOL: 88 TRAN-WITHDRAWAL VALUE 'WDR'.
     */
    [[nodiscard]] bool isWithdrawal() const noexcept {
        return type_ == TransactionType::Withdrawal;
    }

    /**
     * @brief COBOL: 88 TRAN-DEPOSIT VALUE 'DEP'.
     */
    [[nodiscard]] bool isDeposit() const noexcept {
        return type_ == TransactionType::Deposit;
    }

    /**
     * @brief COBOL: 88 TRAN-TRANSFER VALUE 'TRF'.
     */
    [[nodiscard]] bool isTransfer() const noexcept {
        return type_ == TransactionType::Transfer;
    }

    /**
     * @brief COBOL: 88 TRAN-INQUIRY VALUE 'INQ'.
     */
    [[nodiscard]] bool isInquiry() const noexcept {
        return type_ == TransactionType::Inquiry;
    }

    /**
     * @brief COBOL: 88 TRAN-PIN-CHANGE VALUE 'PIN'.
     */
    [[nodiscard]] bool isPinChange() const noexcept {
        return type_ == TransactionType::PinChange;
    }

    /**
     * @brief COBOL: 88 TRAN-SUCCESS VALUE 'OK'.
     */
    [[nodiscard]] bool isSuccess() const noexcept {
        return status_ == TransactionStatus::Success;
    }

    /**
     * @brief COBOL: 88 TRAN-FAILED VALUE 'FL'.
     */
    [[nodiscard]] bool isFailed() const noexcept {
        return status_ == TransactionStatus::Failed;
    }

    /**
     * @brief COBOL: 88 TRAN-PENDING VALUE 'PN'.
     */
    [[nodiscard]] bool isPending() const noexcept {
        return status_ == TransactionStatus::Pending;
    }

    /**
     * @brief COBOL: 88 TRAN-REVERSED VALUE 'RV'.
     */
    [[nodiscard]] bool isReversed() const noexcept {
        return status_ == TransactionStatus::Reversed;
    }

    // Immutable update methods (copy-on-write)

    [[nodiscard]] Transaction withStatus(TransactionStatus newStatus) const {
        Transaction copy = *this;
        copy.status_ = newStatus;
        return copy;
    }

    [[nodiscard]] Transaction withResponseCode(std::string code) const {
        Transaction copy = *this;
        copy.responseCode_ = std::move(code);
        return copy;
    }

    [[nodiscard]] Transaction withBalanceAfter(GBP balance) const {
        Transaction copy = *this;
        copy.balanceAfter_ = balance;
        return copy;
    }

    /**
     * @brief Mark transaction as completed successfully
     *
     * COBOL equivalent:
     *   SET TRAN-SUCCESS TO TRUE
     *   MOVE '0000' TO TRAN-RESPONSE-CODE
     */
    [[nodiscard]] Transaction complete(GBP newBalance) const {
        Transaction copy = *this;
        copy.status_ = TransactionStatus::Success;
        copy.responseCode_ = "0000";
        copy.balanceAfter_ = newBalance;
        return copy;
    }

    /**
     * @brief Mark transaction as failed
     *
     * COBOL equivalent:
     *   SET TRAN-FAILED TO TRUE
     *   MOVE WS-RESP-CODE TO TRAN-RESPONSE-CODE
     */
    [[nodiscard]] Transaction fail(const std::string& code) const {
        Transaction copy = *this;
        copy.status_ = TransactionStatus::Failed;
        copy.responseCode_ = code;
        return copy;
    }

    /**
     * @brief Mark transaction as reversed
     *
     * COBOL equivalent:
     *   SET TRAN-REVERSED TO TRUE
     */
    [[nodiscard]] Transaction reverse() const {
        Transaction copy = *this;
        copy.status_ = TransactionStatus::Reversed;
        return copy;
    }

private:
    friend class TransactionBuilder;

    Transaction(TransactionId id,
                TransactionDateTime dateTime,
                TransactionType type,
                AccountNumber account,
                GBP amount,
                AccountNumber targetAccount,
                ATMInfo atmInfo,
                CardNumber cardNumber,
                TransactionStatus status,
                std::string responseCode,
                GBP balanceBefore,
                GBP balanceAfter)
        : id_(std::move(id))
        , dateTime_(dateTime)
        , type_(type)
        , account_(std::move(account))
        , amount_(amount)
        , targetAccount_(std::move(targetAccount))
        , atmInfo_(std::move(atmInfo))
        , cardNumber_(std::move(cardNumber))
        , status_(status)
        , responseCode_(std::move(responseCode))
        , balanceBefore_(balanceBefore)
        , balanceAfter_(balanceAfter) {}

    TransactionId id_;
    TransactionDateTime dateTime_;
    TransactionType type_;
    AccountNumber account_;
    GBP amount_;
    AccountNumber targetAccount_;
    ATMInfo atmInfo_;
    CardNumber cardNumber_;
    TransactionStatus status_;
    std::string responseCode_;
    GBP balanceBefore_;
    GBP balanceAfter_;
};

// Builder implementation
inline Result<Transaction> TransactionBuilder::build() const {
    // Validation
    if (id_.empty()) {
        return Error(9001, "Transaction ID is required");
    }
    if (account_.empty()) {
        return Error(9001, "Account number is required");
    }

    // Transfers require target account
    if (type_ == TransactionType::Transfer && targetAccount_.empty()) {
        return Error(9001, "Target account required for transfer");
    }

    return Transaction(
        id_,
        dateTime_,
        type_,
        account_,
        amount_,
        targetAccount_,
        atmInfo_,
        cardNumber_,
        status_,
        responseCode_,
        balanceBefore_,
        balanceAfter_
    );
}

} // namespace atm

#endif // ATM_DOMAIN_TRANSACTION_HPP
