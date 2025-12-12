/**
 * @file Card.hpp
 * @brief ATM Card domain entity - COBOL CARD-REC.cpy translation
 *
 * COBOL Source: copybooks/CARD-REC.cpy
 * IBM Reference: Enterprise COBOL for z/OS 6.5 Programming Guide
 *
 * Key COBOL patterns translated:
 *   - Level 88 conditions for card status -> enum class + predicates
 *   - PIC X(n) -> std::string with validation
 *   - PIC 9(04) for MMYY dates -> uint16_t with accessors
 *   - PIC 9(08) for YYYYMMDD dates -> uint32_t
 *   - COMP-3 amounts -> Money<2>
 *   - Group items -> nested structs
 *
 * C++ References:
 *   - "Expert C++" (Strong types, constexpr)
 *   - "Hands-On Design Patterns with C++" (Builder pattern)
 */

#ifndef ATM_DOMAIN_CARD_HPP
#define ATM_DOMAIN_CARD_HPP

#include "../common/Result.hpp"
#include "../common/Money.hpp"
#include "../common/StrongTypes.hpp"
#include <string>
#include <chrono>
#include <ctime>

namespace atm {

// ============================================================================
// COBOL Level 88 Translation: Card Status
// ============================================================================

/**
 * @enum CardStatus
 * @brief Maps to COBOL CARD-STATUS with level 88 conditions
 *
 * COBOL:
 *   05  CARD-STATUS                 PIC X(01).
 *       88  CARD-ACTIVE             VALUE 'A'.
 *       88  CARD-BLOCKED            VALUE 'B'.
 *       88  CARD-EXPIRED            VALUE 'E'.
 *       88  CARD-REPORTED-LOST      VALUE 'L'.
 *       88  CARD-REPORTED-STOLEN    VALUE 'S'.
 */
enum class CardStatus : char {
    Active        = 'A',  // CARD-ACTIVE
    Blocked       = 'B',  // CARD-BLOCKED
    Expired       = 'E',  // CARD-EXPIRED
    ReportedLost  = 'L',  // CARD-REPORTED-LOST
    ReportedStolen = 'S'  // CARD-REPORTED-STOLEN
};

[[nodiscard]] constexpr char cardStatusCode(CardStatus status) noexcept {
    return static_cast<char>(status);
}

[[nodiscard]] constexpr const char* cardStatusName(CardStatus status) noexcept {
    switch (status) {
        case CardStatus::Active:         return "ACTIVE";
        case CardStatus::Blocked:        return "BLOCKED";
        case CardStatus::Expired:        return "EXPIRED";
        case CardStatus::ReportedLost:   return "REPORTED LOST";
        case CardStatus::ReportedStolen: return "REPORTED STOLEN";
        default: return "UNKNOWN";
    }
}

// ============================================================================
// COBOL Level 88 Translation: Card Type
// ============================================================================

/**
 * @enum CardType
 * @brief Maps to COBOL CARD-TYPE with level 88 conditions
 *
 * COBOL:
 *   05  CARD-TYPE                   PIC X(02).
 *       88  CARD-DEBIT              VALUE 'DB'.
 *       88  CARD-CREDIT             VALUE 'CR'.
 */
enum class CardType : uint8_t {
    Debit,   // 'DB' - CARD-DEBIT
    Credit   // 'CR' - CARD-CREDIT
};

[[nodiscard]] constexpr const char* cardTypeCode(CardType type) noexcept {
    switch (type) {
        case CardType::Debit:  return "DB";
        case CardType::Credit: return "CR";
        default: return "??";
    }
}

[[nodiscard]] constexpr const char* cardTypeName(CardType type) noexcept {
    switch (type) {
        case CardType::Debit:  return "DEBIT";
        case CardType::Credit: return "CREDIT";
        default: return "UNKNOWN";
    }
}

// ============================================================================
// COBOL Group Item: CARD-LINKED-ACCOUNTS
// ============================================================================

/**
 * @struct LinkedAccounts
 * @brief Maps to COBOL CARD-LINKED-ACCOUNTS group
 *
 * COBOL:
 *   05  CARD-LINKED-ACCOUNTS.
 *       10  CARD-PRIMARY-ACCT       PIC X(16).
 *       10  CARD-SECONDARY-ACCT     PIC X(16).
 */
struct LinkedAccounts {
    AccountNumber primary;    // CARD-PRIMARY-ACCT PIC X(16)
    AccountNumber secondary;  // CARD-SECONDARY-ACCT PIC X(16)

    /**
     * @brief Check if card has a secondary account
     */
    [[nodiscard]] bool hasSecondary() const noexcept {
        return !secondary.empty();
    }
};

// ============================================================================
// COBOL Date Handling: Expiry Date (MMYY format)
// ============================================================================

/**
 * @struct ExpiryDate
 * @brief COBOL CARD-EXPIRY-DATE PIC 9(04) - MMYY format
 *
 * COBOL stores dates as numeric: 1225 = December 2025
 * This is different from YYYYMMDD format used elsewhere.
 */
struct ExpiryDate {
    uint16_t value;  // PIC 9(04) - MMYY format

    /**
     * @brief Create from month and year
     */
    constexpr ExpiryDate(int month, int year) noexcept
        : value(static_cast<uint16_t>(month * 100 + (year % 100))) {}

    /**
     * @brief Create from raw COBOL value
     */
    explicit constexpr ExpiryDate(uint16_t mmyy) noexcept
        : value(mmyy) {}

    [[nodiscard]] constexpr int month() const noexcept {
        return value / 100;
    }

    [[nodiscard]] constexpr int year() const noexcept {
        // Convert 2-digit year to 4-digit (assuming 2000s)
        int yy = value % 100;
        return (yy < 70) ? 2000 + yy : 1900 + yy;
    }

    /**
     * @brief Check if card is expired
     *
     * COBOL equivalent logic:
     *   IF FUNCTION CURRENT-DATE(5:2) > CARD-EXPIRY-MM
     *      OR FUNCTION CURRENT-DATE(1:4) > 20 || CARD-EXPIRY-YY
     *      SET CARD-EXPIRED TO TRUE
     */
    [[nodiscard]] bool isExpired() const noexcept {
        auto now = std::chrono::system_clock::now();
        auto time_t = std::chrono::system_clock::to_time_t(now);
        std::tm* tm = std::localtime(&time_t);

        int currentYear = tm->tm_year + 1900;
        int currentMonth = tm->tm_mon + 1;

        // Compare: expired if we're past the expiry month/year
        if (year() < currentYear) return true;
        if (year() == currentYear && month() < currentMonth) return true;
        return false;
    }

    /**
     * @brief Get months until expiry (negative if expired)
     */
    [[nodiscard]] int monthsUntilExpiry() const noexcept {
        auto now = std::chrono::system_clock::now();
        auto time_t = std::chrono::system_clock::to_time_t(now);
        std::tm* tm = std::localtime(&time_t);

        int currentYear = tm->tm_year + 1900;
        int currentMonth = tm->tm_mon + 1;

        return (year() - currentYear) * 12 + (month() - currentMonth);
    }

    /**
     * @brief Format as MM/YY string
     */
    [[nodiscard]] std::string toString() const {
        char buf[6];
        snprintf(buf, sizeof(buf), "%02d/%02d", month(), value % 100);
        return buf;
    }
};

// ============================================================================
// Card Builder (Forward Declaration)
// ============================================================================

class Card;

/**
 * @class CardBuilder
 * @brief Builder pattern for Card construction
 */
class CardBuilder {
public:
    CardBuilder& number(CardNumber num) {
        number_ = std::move(num);
        return *this;
    }

    CardBuilder& status(CardStatus s) {
        status_ = s;
        return *this;
    }

    CardBuilder& type(CardType t) {
        type_ = t;
        return *this;
    }

    CardBuilder& primaryAccount(AccountNumber acc) {
        linkedAccounts_.primary = std::move(acc);
        return *this;
    }

    CardBuilder& secondaryAccount(AccountNumber acc) {
        linkedAccounts_.secondary = std::move(acc);
        return *this;
    }

    CardBuilder& holderName(std::string name) {
        holderName_ = std::move(name);
        return *this;
    }

    CardBuilder& expiryDate(int month, int year) {
        expiryDate_ = ExpiryDate(month, year);
        return *this;
    }

    CardBuilder& expiryDate(ExpiryDate date) {
        expiryDate_ = date;
        return *this;
    }

    CardBuilder& issueDate(uint32_t yyyymmdd) {
        issueDate_ = yyyymmdd;
        return *this;
    }

    CardBuilder& cvvHash(std::string hash) {
        cvvHash_ = std::move(hash);
        return *this;
    }

    CardBuilder& dailyLimit(GBP limit) {
        dailyLimit_ = limit;
        return *this;
    }

    [[nodiscard]] Result<Card> build() const;

private:
    CardNumber number_;
    CardStatus status_ = CardStatus::Active;
    CardType type_ = CardType::Debit;
    LinkedAccounts linkedAccounts_;
    std::string holderName_;
    ExpiryDate expiryDate_{12, 2025};  // Default: Dec 2025
    uint32_t issueDate_ = 0;  // YYYYMMDD
    std::string cvvHash_;
    GBP dailyLimit_ = GBP::fromMajor(500);
};

// ============================================================================
// Card Entity
// ============================================================================

/**
 * @class Card
 * @brief Complete translation of COBOL CARD-RECORD (CARD-REC.cpy)
 *
 * COBOL Record Structure:
 *   01  CARD-RECORD.
 *       05  CARD-NUMBER                 PIC X(16).
 *       05  CARD-STATUS                 PIC X(01).
 *           88  CARD-ACTIVE             VALUE 'A'.
 *           88  CARD-BLOCKED            VALUE 'B'.
 *           88  CARD-EXPIRED            VALUE 'E'.
 *           88  CARD-REPORTED-LOST      VALUE 'L'.
 *           88  CARD-REPORTED-STOLEN    VALUE 'S'.
 *       05  CARD-TYPE                   PIC X(02).
 *           88  CARD-DEBIT              VALUE 'DB'.
 *           88  CARD-CREDIT             VALUE 'CR'.
 *       05  CARD-LINKED-ACCOUNTS.
 *           10  CARD-PRIMARY-ACCT       PIC X(16).
 *           10  CARD-SECONDARY-ACCT     PIC X(16).
 *       05  CARD-HOLDER-NAME            PIC X(26).
 *       05  CARD-EXPIRY-DATE            PIC 9(04).
 *       05  CARD-ISSUE-DATE             PIC 9(08).
 *       05  CARD-CVV-HASH               PIC X(64).
 *       05  CARD-DAILY-LIMIT            PIC S9(09)V99 COMP-3.
 *       05  CARD-FILLER                 PIC X(40).
 */
class Card {
public:
    // Factory method
    [[nodiscard]] static CardBuilder builder() {
        return CardBuilder{};
    }

    // Constants matching COBOL PIC specifications
    static constexpr size_t MAX_HOLDER_NAME_LENGTH = 26;  // PIC X(26)
    static constexpr size_t CVV_HASH_LENGTH = 64;         // PIC X(64)

    // Accessors
    [[nodiscard]] const CardNumber& number() const noexcept { return number_; }
    [[nodiscard]] CardStatus status() const noexcept { return status_; }
    [[nodiscard]] CardType type() const noexcept { return type_; }
    [[nodiscard]] const LinkedAccounts& linkedAccounts() const noexcept { return linkedAccounts_; }
    [[nodiscard]] const AccountNumber& primaryAccount() const noexcept { return linkedAccounts_.primary; }
    [[nodiscard]] const AccountNumber& secondaryAccount() const noexcept { return linkedAccounts_.secondary; }
    [[nodiscard]] const std::string& holderName() const noexcept { return holderName_; }
    [[nodiscard]] const ExpiryDate& expiryDate() const noexcept { return expiryDate_; }
    [[nodiscard]] uint32_t issueDate() const noexcept { return issueDate_; }
    [[nodiscard]] const std::string& cvvHash() const noexcept { return cvvHash_; }
    [[nodiscard]] GBP dailyLimit() const noexcept { return dailyLimit_; }

    // COBOL Level 88 condition predicates
    // These map directly to the level 88 condition names

    /**
     * @brief COBOL: 88 CARD-ACTIVE VALUE 'A'.
     */
    [[nodiscard]] bool isActive() const noexcept {
        return status_ == CardStatus::Active;
    }

    /**
     * @brief COBOL: 88 CARD-BLOCKED VALUE 'B'.
     */
    [[nodiscard]] bool isBlocked() const noexcept {
        return status_ == CardStatus::Blocked;
    }

    /**
     * @brief COBOL: 88 CARD-EXPIRED VALUE 'E'.
     * Also checks actual expiry date.
     */
    [[nodiscard]] bool isExpired() const noexcept {
        return status_ == CardStatus::Expired || expiryDate_.isExpired();
    }

    /**
     * @brief COBOL: 88 CARD-REPORTED-LOST VALUE 'L'.
     */
    [[nodiscard]] bool isReportedLost() const noexcept {
        return status_ == CardStatus::ReportedLost;
    }

    /**
     * @brief COBOL: 88 CARD-REPORTED-STOLEN VALUE 'S'.
     */
    [[nodiscard]] bool isReportedStolen() const noexcept {
        return status_ == CardStatus::ReportedStolen;
    }

    /**
     * @brief COBOL: 88 CARD-DEBIT VALUE 'DB'.
     */
    [[nodiscard]] bool isDebit() const noexcept {
        return type_ == CardType::Debit;
    }

    /**
     * @brief COBOL: 88 CARD-CREDIT VALUE 'CR'.
     */
    [[nodiscard]] bool isCredit() const noexcept {
        return type_ == CardType::Credit;
    }

    /**
     * @brief Check if card can be used for transactions
     */
    [[nodiscard]] bool canTransact() const noexcept {
        return isActive() && !isExpired();
    }

    // Immutable update methods (copy-on-write)

    [[nodiscard]] Card withStatus(CardStatus newStatus) const {
        Card copy = *this;
        copy.status_ = newStatus;
        return copy;
    }

    [[nodiscard]] Card withDailyLimit(GBP newLimit) const {
        Card copy = *this;
        copy.dailyLimit_ = newLimit;
        return copy;
    }

    /**
     * @brief Block the card
     *
     * COBOL equivalent:
     *   SET CARD-BLOCKED TO TRUE
     */
    [[nodiscard]] Card block() const {
        return withStatus(CardStatus::Blocked);
    }

    /**
     * @brief Report card as lost
     *
     * COBOL equivalent:
     *   SET CARD-REPORTED-LOST TO TRUE
     */
    [[nodiscard]] Card reportLost() const {
        return withStatus(CardStatus::ReportedLost);
    }

    /**
     * @brief Report card as stolen
     *
     * COBOL equivalent:
     *   SET CARD-REPORTED-STOLEN TO TRUE
     */
    [[nodiscard]] Card reportStolen() const {
        return withStatus(CardStatus::ReportedStolen);
    }

    /**
     * @brief Reactivate card (if not lost/stolen)
     */
    [[nodiscard]] Result<Card> reactivate() const {
        if (isReportedLost() || isReportedStolen()) {
            return Error(1003, "Cannot reactivate lost or stolen card");
        }
        return withStatus(CardStatus::Active);
    }

private:
    friend class CardBuilder;

    Card(CardNumber number,
         CardStatus status,
         CardType type,
         LinkedAccounts linkedAccounts,
         std::string holderName,
         ExpiryDate expiryDate,
         uint32_t issueDate,
         std::string cvvHash,
         GBP dailyLimit)
        : number_(std::move(number))
        , status_(status)
        , type_(type)
        , linkedAccounts_(std::move(linkedAccounts))
        , holderName_(std::move(holderName))
        , expiryDate_(expiryDate)
        , issueDate_(issueDate)
        , cvvHash_(std::move(cvvHash))
        , dailyLimit_(dailyLimit) {}

    CardNumber number_;
    CardStatus status_;
    CardType type_;
    LinkedAccounts linkedAccounts_;
    std::string holderName_;
    ExpiryDate expiryDate_;
    uint32_t issueDate_;
    std::string cvvHash_;
    GBP dailyLimit_;
};

// Builder implementation
inline Result<Card> CardBuilder::build() const {
    // Validation
    if (number_.empty()) {
        return Error(9001, "Card number is required");
    }

    if (!number_.isValid()) {
        return Error(1001, "Invalid card number (Luhn check failed)");
    }

    if (linkedAccounts_.primary.empty()) {
        return Error(9001, "Primary account is required");
    }

    if (holderName_.empty()) {
        return Error(9001, "Card holder name is required");
    }

    if (holderName_.length() > Card::MAX_HOLDER_NAME_LENGTH) {
        return Error(9001, "Holder name exceeds maximum length");
    }

    return Card(
        number_,
        status_,
        type_,
        linkedAccounts_,
        holderName_,
        expiryDate_,
        issueDate_,
        cvvHash_,
        dailyLimit_
    );
}

} // namespace atm

#endif // ATM_DOMAIN_CARD_HPP
