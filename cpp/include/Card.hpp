/**
 * @file Card.hpp
 * @brief ATM Card record structure
 *
 * Translation from COBOL copybook: CARD-REC.cpy
 *
 * COBOL Record Layout:
 *   01  CARD-RECORD.
 *       05  CARD-NUMBER           PIC X(16).
 *       05  CARD-STATUS           PIC X(01).
 *       05  CARD-TYPE             PIC X(02).
 *       05  CARD-LINKED-ACCOUNTS.
 *           10  CARD-PRIMARY-ACCT   PIC X(16).
 *           10  CARD-SECONDARY-ACCT PIC X(16).
 *       05  CARD-HOLDER-NAME      PIC X(26).
 *       05  CARD-EXPIRY-DATE      PIC 9(04).
 *       05  CARD-ISSUE-DATE       PIC 9(08).
 *       05  CARD-CVV-HASH         PIC X(64).
 *       05  CARD-DAILY-LIMIT      PIC S9(09)V99 COMP-3.
 */

#ifndef ATM_CARD_HPP
#define ATM_CARD_HPP

#include "Types.hpp"
#include "Decimal.hpp"
#include <string>

namespace atm {

/**
 * @struct LinkedAccounts
 * @brief Translates COBOL CARD-LINKED-ACCOUNTS group
 *
 * A card can be linked to a primary checking account
 * and optionally a secondary savings account
 */
struct LinkedAccounts {
    AccountNumber primary;     // CARD-PRIMARY-ACCT   PIC X(16)
    AccountNumber secondary;   // CARD-SECONDARY-ACCT PIC X(16)

    bool hasSecondary() const {
        return !secondary.empty();
    }
};

/**
 * @class Card
 * @brief ATM Card record - translates COBOL 01 CARD-RECORD
 */
class Card {
public:
    // Constructors
    Card() = default;

    Card(const CardNumber& number,
         CardStatus status,
         CardType type)
        : number_(number)
        , status_(status)
        , type_(type) {}

    // Accessors
    const CardNumber& getNumber() const { return number_; }
    CardStatus getStatus() const { return status_; }
    CardType getType() const { return type_; }
    const LinkedAccounts& getLinkedAccounts() const { return linkedAccounts_; }
    LinkedAccounts& getLinkedAccounts() { return linkedAccounts_; }
    const std::string& getHolderName() const { return holderName_; }
    uint16_t getExpiryDate() const { return expiryDate_; }  // MMYY format
    Date getIssueDate() const { return issueDate_; }
    const std::string& getCvvHash() const { return cvvHash_; }
    const Decimal& getDailyLimit() const { return dailyLimit_; }

    // Mutators
    void setStatus(CardStatus status) { status_ = status; }
    void setHolderName(const std::string& name) { holderName_ = name; }
    void setExpiryDate(uint16_t expiry) { expiryDate_ = expiry; }
    void setIssueDate(Date date) { issueDate_ = date; }
    void setCvvHash(const std::string& hash) { cvvHash_ = hash; }
    void setDailyLimit(const Decimal& limit) { dailyLimit_ = limit; }

    /**
     * @brief Check if card is active and usable
     *
     * Translates COBOL level 88:
     *   IF CARD-ACTIVE
     */
    bool isActive() const {
        return status_ == CardStatus::Active;
    }

    /**
     * @brief Check if card is blocked
     *
     * Translates COBOL level 88:
     *   IF CARD-BLOCKED
     */
    bool isBlocked() const {
        return status_ == CardStatus::Blocked;
    }

    /**
     * @brief Check if card is expired
     *
     * Translates COBOL level 88:
     *   IF CARD-EXPIRED
     *
     * Also performs date comparison with current date
     */
    bool isExpired() const {
        if (status_ == CardStatus::Expired) {
            return true;
        }

        // Check expiry date against current date
        // expiryDate_ is MMYY format (e.g., 1225 = December 2025)
        Date currentDate = getCurrentDate();
        int currentYear = (currentDate / 10000) % 100;  // Last 2 digits of year
        int currentMonth = (currentDate / 100) % 100;

        int expiryMonth = expiryDate_ / 100;
        int expiryYear = expiryDate_ % 100;

        if (expiryYear < currentYear) {
            return true;
        }
        if (expiryYear == currentYear && expiryMonth < currentMonth) {
            return true;
        }

        return false;
    }

    /**
     * @brief Check if card was reported lost
     *
     * Translates COBOL level 88:
     *   IF CARD-REPORTED-LOST
     */
    bool isReportedLost() const {
        return status_ == CardStatus::Lost;
    }

    /**
     * @brief Check if card was reported stolen
     *
     * Translates COBOL level 88:
     *   IF CARD-REPORTED-STOLEN
     */
    bool isReportedStolen() const {
        return status_ == CardStatus::Stolen;
    }

    /**
     * @brief Check if card is usable for transactions
     *
     * Combined check for all blocking conditions
     */
    bool isUsable() const {
        return isActive() && !isExpired();
    }

    /**
     * @brief Block the card
     *
     * COBOL equivalent:
     *   MOVE 'B' TO CARD-STATUS
     */
    void block() {
        status_ = CardStatus::Blocked;
    }

    /**
     * @brief Get primary linked account number
     */
    const AccountNumber& getPrimaryAccount() const {
        return linkedAccounts_.primary;
    }

private:
    CardNumber number_;              // CARD-NUMBER PIC X(16)
    CardStatus status_ = CardStatus::Active;
    CardType type_ = CardType::Debit;
    LinkedAccounts linkedAccounts_;  // CARD-LINKED-ACCOUNTS group
    std::string holderName_;         // CARD-HOLDER-NAME PIC X(26)
    uint16_t expiryDate_ = 0;        // CARD-EXPIRY-DATE PIC 9(04) - MMYY
    Date issueDate_ = 0;             // CARD-ISSUE-DATE  PIC 9(08)
    std::string cvvHash_;            // CARD-CVV-HASH    PIC X(64)
    Decimal dailyLimit_;             // CARD-DAILY-LIMIT PIC S9(09)V99 COMP-3
};

} // namespace atm

#endif // ATM_CARD_HPP
