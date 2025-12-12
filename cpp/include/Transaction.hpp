/**
 * @file Transaction.hpp
 * @brief Transaction record structure
 *
 * Translation from COBOL copybook: TRAN-REC.cpy
 *
 * COBOL Record Layout:
 *   01  TRANSACTION-RECORD.
 *       05  TRAN-ID               PIC X(20).
 *       05  TRAN-DATETIME.
 *           10  TRAN-DATE         PIC 9(08).
 *           10  TRAN-TIME         PIC 9(06).
 *       05  TRAN-TYPE             PIC X(03).
 *       05  TRAN-ACCOUNT          PIC X(16).
 *       05  TRAN-AMOUNT           PIC S9(13)V99 COMP-3.
 *       05  TRAN-TARGET-ACCOUNT   PIC X(16).
 *       05  TRAN-ATM-INFO.
 *           10  TRAN-ATM-ID       PIC X(10).
 *           10  TRAN-ATM-LOCATION PIC X(30).
 *       05  TRAN-CARD-NUMBER      PIC X(16).
 *       05  TRAN-STATUS           PIC X(02).
 *       05  TRAN-RESPONSE-CODE    PIC X(04).
 *       05  TRAN-BALANCE-BEFORE   PIC S9(13)V99 COMP-3.
 *       05  TRAN-BALANCE-AFTER    PIC S9(13)V99 COMP-3.
 */

#ifndef ATM_TRANSACTION_HPP
#define ATM_TRANSACTION_HPP

#include "Types.hpp"
#include "Decimal.hpp"
#include <string>

namespace atm {

/**
 * @struct TransactionDateTime
 * @brief Translates COBOL TRAN-DATETIME group
 */
struct TransactionDateTime {
    Date date;  // TRAN-DATE PIC 9(08)
    Time time;  // TRAN-TIME PIC 9(06)

    TransactionDateTime()
        : date(getCurrentDate())
        , time(getCurrentTime()) {}

    TransactionDateTime(Date d, Time t)
        : date(d), time(t) {}

    std::string toString() const {
        return formatDate(date) + " " + formatTime(time);
    }
};

/**
 * @struct AtmInfo
 * @brief Translates COBOL TRAN-ATM-INFO group
 */
struct AtmInfo {
    std::string id;        // TRAN-ATM-ID       PIC X(10)
    std::string location;  // TRAN-ATM-LOCATION PIC X(30)
};

/**
 * @class Transaction
 * @brief Transaction record - translates COBOL 01 TRANSACTION-RECORD
 */
class Transaction {
public:
    // Constructors
    Transaction() = default;

    Transaction(const TransactionId& id,
                TransactionType type,
                const AccountNumber& account,
                const Decimal& amount)
        : id_(id)
        , type_(type)
        , account_(account)
        , amount_(amount) {}

    // Accessors
    const TransactionId& getId() const { return id_; }
    const TransactionDateTime& getDateTime() const { return dateTime_; }
    TransactionType getType() const { return type_; }
    const AccountNumber& getAccount() const { return account_; }
    const Decimal& getAmount() const { return amount_; }
    const AccountNumber& getTargetAccount() const { return targetAccount_; }
    const AtmInfo& getAtmInfo() const { return atmInfo_; }
    const CardNumber& getCardNumber() const { return cardNumber_; }
    TransactionStatus getStatus() const { return status_; }
    ResponseCode getResponseCode() const { return responseCode_; }
    const Decimal& getBalanceBefore() const { return balanceBefore_; }
    const Decimal& getBalanceAfter() const { return balanceAfter_; }

    // Mutators
    void setId(const TransactionId& id) { id_ = id; }
    void setDateTime(const TransactionDateTime& dt) { dateTime_ = dt; }
    void setType(TransactionType type) { type_ = type; }
    void setAccount(const AccountNumber& account) { account_ = account; }
    void setAmount(const Decimal& amount) { amount_ = amount; }
    void setTargetAccount(const AccountNumber& target) { targetAccount_ = target; }
    void setAtmInfo(const AtmInfo& info) { atmInfo_ = info; }
    void setCardNumber(const CardNumber& card) { cardNumber_ = card; }
    void setStatus(TransactionStatus status) { status_ = status; }
    void setResponseCode(ResponseCode code) { responseCode_ = code; }
    void setBalanceBefore(const Decimal& bal) { balanceBefore_ = bal; }
    void setBalanceAfter(const Decimal& bal) { balanceAfter_ = bal; }

    /**
     * @brief Check if transaction was successful
     *
     * Translates COBOL level 88:
     *   IF TRAN-SUCCESS
     */
    bool isSuccess() const {
        return status_ == TransactionStatus::Success;
    }

    /**
     * @brief Check if transaction failed
     *
     * Translates COBOL level 88:
     *   IF TRAN-FAILED
     */
    bool isFailed() const {
        return status_ == TransactionStatus::Failed;
    }

    /**
     * @brief Check if this is a withdrawal
     *
     * Translates COBOL level 88:
     *   IF TRAN-WITHDRAWAL
     */
    bool isWithdrawal() const {
        return type_ == TransactionType::Withdrawal;
    }

    /**
     * @brief Check if this is a deposit
     *
     * Translates COBOL level 88:
     *   IF TRAN-DEPOSIT
     */
    bool isDeposit() const {
        return type_ == TransactionType::Deposit;
    }

    /**
     * @brief Check if this is a transfer
     *
     * Translates COBOL level 88:
     *   IF TRAN-TRANSFER
     */
    bool isTransfer() const {
        return type_ == TransactionType::Transfer;
    }

    /**
     * @brief Mark transaction as successful
     *
     * COBOL equivalent:
     *   MOVE 'OK' TO TRAN-STATUS
     *   MOVE RESP-SUCCESS TO TRAN-RESPONSE-CODE
     */
    void markSuccess() {
        status_ = TransactionStatus::Success;
        responseCode_ = ResponseCode::Success;
    }

    /**
     * @brief Mark transaction as failed
     *
     * COBOL equivalent:
     *   MOVE 'FL' TO TRAN-STATUS
     *   MOVE error-code TO TRAN-RESPONSE-CODE
     */
    void markFailed(ResponseCode code) {
        status_ = TransactionStatus::Failed;
        responseCode_ = code;
    }

private:
    TransactionId id_;                   // TRAN-ID PIC X(20)
    TransactionDateTime dateTime_;       // TRAN-DATETIME group
    TransactionType type_ = TransactionType::Inquiry;
    AccountNumber account_;              // TRAN-ACCOUNT PIC X(16)
    Decimal amount_;                     // TRAN-AMOUNT PIC S9(13)V99 COMP-3
    AccountNumber targetAccount_;        // TRAN-TARGET-ACCOUNT PIC X(16)
    AtmInfo atmInfo_;                    // TRAN-ATM-INFO group
    CardNumber cardNumber_;              // TRAN-CARD-NUMBER PIC X(16)
    TransactionStatus status_ = TransactionStatus::Pending;
    ResponseCode responseCode_ = ResponseCode::Success;
    Decimal balanceBefore_;              // TRAN-BALANCE-BEFORE
    Decimal balanceAfter_;               // TRAN-BALANCE-AFTER
};

/**
 * @struct AuditRecord
 * @brief Audit log record - translates COBOL AUDIT-RECORD from TRAN-LOG.cbl
 */
struct AuditRecord {
    std::string timestamp;      // AUD-TIMESTAMP       PIC X(26)
    TransactionId transactionId;// AUD-TRANSACTION-ID  PIC X(20)
    std::string eventType;      // AUD-EVENT-TYPE      PIC X(10)
    AuditSeverity severity;     // AUD-SEVERITY        PIC X(01)
    std::string atmId;          // AUD-ATM-ID          PIC X(10)
    AccountNumber account;      // AUD-ACCOUNT         PIC X(16)
    std::string message;        // AUD-MESSAGE         PIC X(100)

    AuditRecord()
        : severity(AuditSeverity::Info) {}
};

} // namespace atm

#endif // ATM_TRANSACTION_HPP
