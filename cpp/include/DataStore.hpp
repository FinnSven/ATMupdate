/**
 * @file DataStore.hpp
 * @brief Data access layer - replaces COBOL indexed file I/O
 *
 * Translation from COBOL FILE-CONTROL and file operations:
 *
 * COBOL:
 *   SELECT ACCOUNT-FILE
 *       ASSIGN TO ACCTFILE
 *       ORGANIZATION IS INDEXED
 *       ACCESS MODE IS DYNAMIC
 *       RECORD KEY IS ACCT-NUMBER
 *       FILE STATUS IS WS-FILE-STATUS.
 *
 * C++ equivalent: In-memory map (could be replaced with SQLite/database)
 *
 * COBOL file operations translated:
 *   - OPEN I-O file     -> DataStore constructor / load()
 *   - READ file         -> find() / get()
 *   - WRITE record      -> insert()
 *   - REWRITE record    -> update()
 *   - DELETE record     -> remove()
 *   - CLOSE file        -> destructor / save()
 */

#ifndef ATM_DATA_STORE_HPP
#define ATM_DATA_STORE_HPP

#include "Account.hpp"
#include "Card.hpp"
#include "Transaction.hpp"
#include <map>
#include <vector>
#include <optional>
#include <fstream>
#include <sstream>
#include <iostream>
#include <mutex>

namespace atm {

/**
 * @enum FileStatus
 * @brief Translates COBOL FILE STATUS codes
 *
 * COBOL:
 *   01  WS-FILE-STATUS PIC X(02).
 *       88  WS-FILE-OK        VALUE '00'.
 *       88  WS-FILE-NOT-FOUND VALUE '23'.
 *       88  WS-FILE-EOF       VALUE '10'.
 *       88  WS-DUPLICATE-KEY  VALUE '22'.
 */
enum class FileStatus {
    Ok = 0,          // '00'
    EndOfFile = 10,  // '10'
    DuplicateKey = 22, // '22'
    NotFound = 23,   // '23'
    FileError = 99
};

/**
 * @class AccountStore
 * @brief Account data access - replaces COBOL ACCOUNT-FILE operations
 *
 * Translates COBOL indexed file operations:
 *   READ ACCOUNT-FILE  -> get()
 *   WRITE ACCOUNT-REC  -> insert()
 *   REWRITE ACCOUNT-REC -> update()
 */
class AccountStore {
public:
    AccountStore() = default;

    /**
     * @brief Get account by number
     *
     * Translates COBOL:
     *   MOVE acct-num TO ACCT-NUMBER
     *   READ ACCOUNT-FILE
     *       INVALID KEY ...
     *       NOT INVALID KEY ...
     */
    std::optional<Account> get(const AccountNumber& accountNumber) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = accounts_.find(accountNumber);
        if (it != accounts_.end()) {
            lastStatus_ = FileStatus::Ok;
            return it->second;
        }
        lastStatus_ = FileStatus::NotFound;
        return std::nullopt;
    }

    /**
     * @brief Insert new account
     *
     * Translates COBOL:
     *   WRITE ACCOUNT-RECORD
     */
    FileStatus insert(const Account& account) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto result = accounts_.insert({account.getNumber(), account});
        if (result.second) {
            lastStatus_ = FileStatus::Ok;
        } else {
            lastStatus_ = FileStatus::DuplicateKey;
        }
        return lastStatus_;
    }

    /**
     * @brief Update existing account
     *
     * Translates COBOL:
     *   REWRITE ACCOUNT-RECORD
     */
    FileStatus update(const Account& account) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = accounts_.find(account.getNumber());
        if (it != accounts_.end()) {
            it->second = account;
            lastStatus_ = FileStatus::Ok;
        } else {
            lastStatus_ = FileStatus::NotFound;
        }
        return lastStatus_;
    }

    /**
     * @brief Get last file operation status
     *
     * Translates COBOL:
     *   IF WS-FILE-OK ...
     */
    FileStatus getLastStatus() const { return lastStatus_; }

    /**
     * @brief Load sample data for testing
     */
    void loadSampleData() {
        // Account 1: John Smith - Active checking
        Account acc1("1234567890123456", AccountType::Checking, AccountStatus::Active);
        acc1.getHolderInfo().name = "JOHN SMITH";
        acc1.getHolderInfo().id = "NS123456";
        acc1.getBalances().currentBalance = Decimal(2500, 0);
        acc1.getBalances().availableBalance = Decimal(2450, 0);
        acc1.getBalances().holdAmount = Decimal(50, 0);
        acc1.getLimits().dailyLimit = Decimal(500, 0);
        acc1.getLimits().dailyWithdrawn = Decimal(100, 0);
        acc1.getDates().openDate = 20080315;
        acc1.getDates().lastActivity = 20231115;
        acc1.getPinData().hash = "1234";  // Simplified for demo
        acc1.getPinData().failedAttempts = 0;
        insert(acc1);

        // Account 2: Mary Johnson - Active savings
        Account acc2("2345678901234567", AccountType::Savings, AccountStatus::Active);
        acc2.getHolderInfo().name = "MARY JOHNSON";
        acc2.getHolderInfo().id = "MJ789012";
        acc2.getBalances().currentBalance = Decimal(15000, 0);
        acc2.getBalances().availableBalance = Decimal(15000, 0);
        acc2.getLimits().dailyLimit = Decimal(1000, 0);
        acc2.getLimits().dailyWithdrawn = Decimal(0, 0);
        acc2.getDates().openDate = 20080510;
        acc2.getDates().lastActivity = 20231110;
        acc2.getPinData().hash = "2345";
        insert(acc2);

        // Account 3: Robert Williams - Frozen account
        Account acc3("3456789012345678", AccountType::Checking, AccountStatus::Frozen);
        acc3.getHolderInfo().name = "ROBERT WILLIAMS";
        acc3.getHolderInfo().id = "RW345678";
        acc3.getBalances().currentBalance = Decimal(500, 0);
        acc3.getBalances().availableBalance = Decimal(500, 0);
        acc3.getLimits().dailyLimit = Decimal(500, 0);
        acc3.getDates().openDate = 20080725;
        acc3.getPinData().hash = "3456";
        insert(acc3);

        // Account 4: Emily Brown - Money market with high balance
        Account acc4("4567890123456789", AccountType::MoneyMarket, AccountStatus::Active);
        acc4.getHolderInfo().name = "EMILY BROWN";
        acc4.getHolderInfo().id = "EB901234";
        acc4.getBalances().currentBalance = Decimal(50000, 0);
        acc4.getBalances().availableBalance = Decimal(49500, 0);
        acc4.getBalances().holdAmount = Decimal(500, 0);
        acc4.getLimits().dailyLimit = Decimal(2000, 0);
        acc4.getDates().openDate = 20090115;
        acc4.getPinData().hash = "4567";
        insert(acc4);
    }

private:
    std::map<AccountNumber, Account> accounts_;
    FileStatus lastStatus_ = FileStatus::Ok;
    mutable std::mutex mutex_;
};

/**
 * @class CardStore
 * @brief Card data access - replaces COBOL CARD-FILE operations
 */
class CardStore {
public:
    CardStore() = default;

    std::optional<Card> get(const CardNumber& cardNumber) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = cards_.find(cardNumber);
        if (it != cards_.end()) {
            lastStatus_ = FileStatus::Ok;
            return it->second;
        }
        lastStatus_ = FileStatus::NotFound;
        return std::nullopt;
    }

    FileStatus insert(const Card& card) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto result = cards_.insert({card.getNumber(), card});
        lastStatus_ = result.second ? FileStatus::Ok : FileStatus::DuplicateKey;
        return lastStatus_;
    }

    FileStatus update(const Card& card) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = cards_.find(card.getNumber());
        if (it != cards_.end()) {
            it->second = card;
            lastStatus_ = FileStatus::Ok;
        } else {
            lastStatus_ = FileStatus::NotFound;
        }
        return lastStatus_;
    }

    FileStatus getLastStatus() const { return lastStatus_; }

    void loadSampleData() {
        // Card for John Smith
        Card card1("4111111111111111", CardStatus::Active, CardType::Debit);
        card1.getLinkedAccounts().primary = "1234567890123456";
        card1.setHolderName("JOHN SMITH");
        card1.setExpiryDate(1225);  // December 2025
        card1.setIssueDate(20210301);
        card1.setDailyLimit(Decimal(500, 0));
        insert(card1);

        // Card for Mary Johnson (with secondary account)
        Card card2("4222222222222222", CardStatus::Active, CardType::Debit);
        card2.getLinkedAccounts().primary = "2345678901234567";
        card2.getLinkedAccounts().secondary = "3456789012345678";
        card2.setHolderName("MARY JOHNSON");
        card2.setExpiryDate(626);  // June 2026
        card2.setIssueDate(20220510);
        card2.setDailyLimit(Decimal(1000, 0));
        insert(card2);

        // Blocked card for Robert Williams
        Card card3("4333333333333333", CardStatus::Blocked, CardType::Debit);
        card3.getLinkedAccounts().primary = "3456789012345678";
        card3.setHolderName("ROBERT WILLIAMS");
        card3.setExpiryDate(324);  // March 2024 - expired
        card3.setDailyLimit(Decimal(500, 0));
        insert(card3);

        // Card for Emily Brown
        Card card4("4444444444444444", CardStatus::Active, CardType::Debit);
        card4.getLinkedAccounts().primary = "4567890123456789";
        card4.setHolderName("EMILY BROWN");
        card4.setExpiryDate(927);  // September 2027
        card4.setIssueDate(20230115);
        card4.setDailyLimit(Decimal(2000, 0));
        insert(card4);

        // Expired card (for testing)
        Card card5("4555555555555555", CardStatus::Expired, CardType::Debit);
        card5.getLinkedAccounts().primary = "1234567890123456";
        card5.setHolderName("EXPIRED TEST");
        card5.setExpiryDate(123);  // January 2023 - expired
        insert(card5);
    }

private:
    std::map<CardNumber, Card> cards_;
    FileStatus lastStatus_ = FileStatus::Ok;
    mutable std::mutex mutex_;
};

/**
 * @class TransactionStore
 * @brief Transaction data access - replaces COBOL TRANSACTION-FILE operations
 */
class TransactionStore {
public:
    TransactionStore() = default;

    FileStatus insert(const Transaction& transaction) {
        std::lock_guard<std::mutex> lock(mutex_);

        // Check for duplicate ID
        for (const auto& tx : transactions_) {
            if (tx.getId() == transaction.getId()) {
                lastStatus_ = FileStatus::DuplicateKey;
                return lastStatus_;
            }
        }

        transactions_.push_back(transaction);
        lastStatus_ = FileStatus::Ok;
        return lastStatus_;
    }

    std::optional<Transaction> getById(const TransactionId& id) {
        std::lock_guard<std::mutex> lock(mutex_);
        for (const auto& tx : transactions_) {
            if (tx.getId() == id) {
                lastStatus_ = FileStatus::Ok;
                return tx;
            }
        }
        lastStatus_ = FileStatus::NotFound;
        return std::nullopt;
    }

    /**
     * @brief Get recent transactions for an account
     *
     * Translates COBOL 4000-GET-TRANSACTIONS paragraph from ACCT-INQ.cbl
     */
    std::vector<Transaction> getByAccount(const AccountNumber& account, int limit = 10) {
        std::lock_guard<std::mutex> lock(mutex_);
        std::vector<Transaction> result;

        for (auto it = transactions_.rbegin();
             it != transactions_.rend() && result.size() < static_cast<size_t>(limit);
             ++it) {
            if (it->getAccount() == account) {
                result.push_back(*it);
            }
        }

        lastStatus_ = FileStatus::Ok;
        return result;
    }

    FileStatus getLastStatus() const { return lastStatus_; }

    size_t count() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return transactions_.size();
    }

private:
    std::vector<Transaction> transactions_;
    FileStatus lastStatus_ = FileStatus::Ok;
    mutable std::mutex mutex_;
};

/**
 * @class DataStore
 * @brief Combined data store facade
 *
 * Provides single point of access to all data stores,
 * similar to how COBOL programs open multiple files
 */
class DataStore {
public:
    DataStore() {
        // Load sample data on construction
        // In production, would load from database/files
        accounts_.loadSampleData();
        cards_.loadSampleData();
    }

    AccountStore& accounts() { return accounts_; }
    CardStore& cards() { return cards_; }
    TransactionStore& transactions() { return transactions_; }

private:
    AccountStore accounts_;
    CardStore cards_;
    TransactionStore transactions_;
};

} // namespace atm

#endif // ATM_DATA_STORE_HPP
