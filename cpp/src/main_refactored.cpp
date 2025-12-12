/**
 * @file main_refactored.cpp
 * @brief Refactored ATM System Entry Point using Modern C++ Patterns
 *
 * Based on patterns from:
 *   - "Hands-On Design Patterns with C++" (RAII, Policy pattern)
 *   - "Expert C++" (Modern C++20 features, concepts)
 *   - "Software Architecture with C++" (Clean architecture)
 *   - "Building Low Latency Applications with C++" (Performance)
 *   - "Test-Driven Development with C++" (Testable design)
 *
 * Key improvements over original main.cpp:
 *   1. No exceptions in error paths (Result<T> pattern)
 *   2. Dependency injection for testability
 *   3. Immutable domain objects
 *   4. Strong typing throughout
 *   5. RAII for all resources
 *
 * Build: g++ -std=c++20 -Wall -Wextra -I include -o atm_system src/main_refactored.cpp
 * Run:   ./atm_system
 */

#include "common/Result.hpp"
#include "common/Money.hpp"
#include "common/StrongTypes.hpp"
#include "services/PinService.hpp"
#include "domain/Account.hpp"
#include "repository/Repository.hpp"
#include <iostream>
#include <string>
#include <limits>
#include <chrono>
#include <iomanip>

namespace atm {

// ============================================================================
// Domain Types using Strong Typing
// ============================================================================

/**
 * @enum MenuOption
 * @brief ATM menu options with explicit underlying type
 */
enum class MenuOption : int {
    BalanceInquiry = 1,
    Withdrawal = 2,
    Deposit = 3,
    Transfer = 4,
    PinChange = 5,
    Exit = 9
};

/**
 * @struct ATMConfiguration
 * @brief Immutable ATM terminal configuration
 */
struct ATMConfiguration {
    std::string id;
    std::string location;
    GBP dailyLimit;
    int maxPinRetries;

    static constexpr ATMConfiguration defaultConfig() {
        return {
            "ATM001",
            "LONDON BRANCH - HIGH STREET",
            GBP::fromMajor(500),
            3
        };
    }
};

// ============================================================================
// Card Domain (placeholder - would normally be in separate file)
// ============================================================================

enum class CardStatus : char {
    Active = 'A',
    Blocked = 'B',
    Expired = 'E',
    Lost = 'L',
    Stolen = 'S'
};

struct Card {
    CardNumber number;
    AccountNumber primaryAccount;
    CardStatus status;
    std::string holderName;
    int expiryDate;  // MMYY format

    [[nodiscard]] bool isActive() const noexcept {
        return status == CardStatus::Active;
    }

    [[nodiscard]] bool isBlocked() const noexcept {
        return status == CardStatus::Blocked;
    }

    [[nodiscard]] bool isExpired() const noexcept {
        // Simplified check - would compare with current date
        auto now = std::chrono::system_clock::now();
        auto time = std::chrono::system_clock::to_time_t(now);
        std::tm* tm = std::localtime(&time);
        int currentMMYY = (tm->tm_mon + 1) * 100 + (tm->tm_year % 100);
        return expiryDate < currentMMYY;
    }
};

// ============================================================================
// Session Context (Immutable Value Object)
// ============================================================================

/**
 * @struct SessionContext
 * @brief Current session data - immutable with `with*` methods for updates
 */
struct SessionContext {
    CardNumber cardNumber;
    AccountNumber accountNumber;
    std::string holderName;
    GBP balance;
    GBP availableBalance;
    GBP dailyRemaining;
    bool isActive;

    [[nodiscard]] static SessionContext empty() {
        return {
            CardNumber{},
            AccountNumber{},
            "",
            GBP::zero(),
            GBP::zero(),
            GBP::zero(),
            false
        };
    }

    [[nodiscard]] SessionContext activate() const {
        SessionContext copy = *this;
        copy.isActive = true;
        return copy;
    }

    [[nodiscard]] SessionContext deactivate() const {
        SessionContext copy = *this;
        copy.isActive = false;
        return copy;
    }

    [[nodiscard]] SessionContext withBalance(GBP newBalance) const {
        SessionContext copy = *this;
        copy.balance = newBalance;
        copy.availableBalance = newBalance;
        return copy;
    }
};

// ============================================================================
// Repository Setup using Generic Repository Pattern
// ============================================================================

// Key extractors for repositories
auto accountKeyExtractor = [](const Account& a) { return a.number(); };
auto cardKeyExtractor = [](const Card& c) { return c.number; };

using AccountRepository = Repository<AccountNumber, Account, decltype(accountKeyExtractor)>;
using CardRepository = Repository<CardNumber, Card, decltype(cardKeyExtractor)>;

// ============================================================================
// Data Initialization
// ============================================================================

void initializeSampleData(AccountRepository& accounts, CardRepository& cards) {
    // Use the Builder pattern for creating accounts

    // Account 1: John Smith - Active checking
    auto acc1Result = Account::builder()
        .number(AccountNumber("1234567890123456"))
        .type(AccountType::Checking)
        .status(AccountStatus::Active)
        .holder("JOHN SMITH", "NS123456")
        .initialBalance(GBP::fromMajor(2500))
        .dailyLimit(GBP::fromMajor(500))
        .pinHash(PinHash("1234"))  // Simplified for demo
        .build();

    if (acc1Result.isOk()) {
        accounts.save(acc1Result.value());
    }

    // Account 2: Mary Johnson - Active savings
    auto acc2Result = Account::builder()
        .number(AccountNumber("2345678901234567"))
        .type(AccountType::Savings)
        .status(AccountStatus::Active)
        .holder("MARY JOHNSON", "MJ789012")
        .initialBalance(GBP::fromMajor(15000))
        .dailyLimit(GBP::fromMajor(1000))
        .pinHash(PinHash("2345"))
        .build();

    if (acc2Result.isOk()) {
        accounts.save(acc2Result.value());
    }

    // Account 3: Robert Williams - Frozen account
    auto acc3Result = Account::builder()
        .number(AccountNumber("3456789012345678"))
        .type(AccountType::Checking)
        .status(AccountStatus::Frozen)
        .holder("ROBERT WILLIAMS", "RW345678")
        .initialBalance(GBP::fromMajor(500))
        .dailyLimit(GBP::fromMajor(500))
        .pinHash(PinHash("3456"))
        .build();

    if (acc3Result.isOk()) {
        accounts.save(acc3Result.value());
    }

    // Account 4: Emily Brown - Money market with high balance
    auto acc4Result = Account::builder()
        .number(AccountNumber("4567890123456789"))
        .type(AccountType::MoneyMarket)
        .status(AccountStatus::Active)
        .holder("EMILY BROWN", "EB901234")
        .initialBalance(GBP::fromMajor(50000))
        .dailyLimit(GBP::fromMajor(2000))
        .pinHash(PinHash("4567"))
        .build();

    if (acc4Result.isOk()) {
        accounts.save(acc4Result.value());
    }

    // Sample cards
    cards.save(Card{
        CardNumber("4111111111111111"),
        AccountNumber("1234567890123456"),
        CardStatus::Active,
        "JOHN SMITH",
        1225  // December 2025
    });

    cards.save(Card{
        CardNumber("4222222222222222"),
        AccountNumber("2345678901234567"),
        CardStatus::Active,
        "MARY JOHNSON",
        626   // June 2026
    });

    cards.save(Card{
        CardNumber("4333333333333333"),
        AccountNumber("3456789012345678"),
        CardStatus::Blocked,
        "ROBERT WILLIAMS",
        324   // March 2024 - expired
    });

    cards.save(Card{
        CardNumber("4444444444444444"),
        AccountNumber("4567890123456789"),
        CardStatus::Active,
        "EMILY BROWN",
        927   // September 2027
    });
}

// ============================================================================
// ATM Controller using Modern Patterns
// ============================================================================

/**
 * @class ATMController
 * @brief Main ATM controller with dependency injection
 *
 * Key improvements:
 *   - Dependencies injected (testable)
 *   - Result<T> for error handling
 *   - Immutable session state
 *   - No exceptions in normal flow
 */
class ATMController {
public:
    ATMController(AccountRepository& accounts,
                  CardRepository& cards,
                  ATMConfiguration config = ATMConfiguration::defaultConfig())
        : accounts_(accounts)
        , cards_(cards)
        , config_(config)
        , pinService_()
        , session_(SessionContext::empty()) {}

    /**
     * @brief Main entry point - no exceptions thrown
     * @return 0 on success, non-zero on error
     */
    int run() noexcept {
        displayWelcome();

        bool continueRunning = true;
        while (continueRunning) {
            auto sessionResult = processSession();

            sessionResult.match(
                [&continueRunning](bool shouldContinue) {
                    continueRunning = shouldContinue;
                },
                [&continueRunning](const Error& error) {
                    std::cerr << "Session error: " << error.message() << "\n";
                    continueRunning = false;
                }
            );
        }

        displayGoodbye();
        return 0;
    }

private:
    AccountRepository& accounts_;
    CardRepository& cards_;
    ATMConfiguration config_;
    TestPinService pinService_;  // Using test policy for demo
    SessionContext session_;

    void displayWelcome() const {
        std::cout << "\n";
        std::cout << "==========================================\n";
        std::cout << "     WELCOME TO FIRST NATIONAL BANK      \n";
        std::cout << "==========================================\n";
        std::cout << "      [Refactored C++ Edition]           \n";
        std::cout << "==========================================\n";
    }

    void displayGoodbye() const {
        std::cout << "\n";
        std::cout << "==========================================\n";
        std::cout << "          ATM SESSION ENDED              \n";
        std::cout << "==========================================\n";
    }

    /**
     * @brief Process one ATM session
     * @return Result indicating whether to continue
     */
    Result<bool> processSession() {
        std::cout << "\nPLEASE INSERT YOUR CARD\n";

        // Read card - using Result pattern
        auto cardResult = readCard();
        if (!cardResult.isOk()) {
            displayError(cardResult.error());
            return askToContinue();
        }

        // Load account
        auto accountResult = loadAccount(cardResult.value().primaryAccount);
        if (!accountResult.isOk()) {
            displayError(accountResult.error());
            return askToContinue();
        }

        // Validate PIN
        auto pinResult = validatePin(accountResult.value());
        if (!pinResult.isOk()) {
            displayError(pinResult.error());
            return askToContinue();
        }

        // Session is now active
        session_ = session_.activate();

        // Main transaction loop
        while (session_.isActive) {
            processTransactions();
        }

        std::cout << "\nTHANK YOU FOR BANKING WITH US.\n";
        std::cout << "PLEASE TAKE YOUR CARD.\n";

        return askToContinue();
    }

    /**
     * @brief Read and validate card
     * @return Result<Card> or error
     */
    Result<Card> readCard() {
        std::cout << "ENTER CARD NUMBER: ";
        std::string cardNum;
        std::cin >> cardNum;
        clearInputBuffer();

        // Look up card using Repository pattern
        auto cardOpt = cards_.find(CardNumber(cardNum));

        if (!cardOpt) {
            return Error::invalidCard();
        }

        const Card& card = *cardOpt;

        // Validate card status
        if (card.isBlocked()) {
            return Error::cardBlocked();
        }

        if (card.isExpired()) {
            return Error::cardExpired();
        }

        if (!card.isActive()) {
            return Error::invalidCard();
        }

        return card;
    }

    /**
     * @brief Load account for session
     * @return Result<Account> or error
     */
    Result<Account> loadAccount(const AccountNumber& accountNumber) {
        auto accountResult = accounts_.get(accountNumber);

        if (!accountResult.isOk()) {
            return Error::systemError("Account not found");
        }

        const Account& account = accountResult.value();

        // Initialize session context
        session_.accountNumber = account.number();
        session_.holderName = account.holder().name;
        session_.balance = account.currentBalance();
        session_.availableBalance = account.availableBalance();
        session_.dailyRemaining = account.limits().remaining();

        return account;
    }

    /**
     * @brief Validate PIN with retry logic
     * @return Result<void> or error
     */
    Result<void> validatePin(const Account& account) {
        if (account.isPinLocked()) {
            return Error::pinLocked();
        }

        int retryCount = 0;
        Account currentAccount = account;

        while (retryCount < config_.maxPinRetries) {
            std::cout << "ENTER YOUR PIN: ";
            std::string pin;
            std::cin >> pin;
            clearInputBuffer();

            // Use PinService for validation
            auto validationResult = pinService_.validate(
                pin,
                currentAccount.pinInfo().hash,
                currentAccount.number().value()  // salt
            );

            if (validationResult.isOk() && validationResult.value().valid) {
                // Success - reset attempts
                auto resetAccount = currentAccount.resetPinAttempts();
                accounts_.update(resetAccount);
                return Ok();
            }

            // Failed attempt
            retryCount++;
            currentAccount = currentAccount.recordFailedPinAttempt();
            accounts_.update(currentAccount);

            int remaining = config_.maxPinRetries - retryCount;
            if (remaining > 0) {
                std::cout << "INCORRECT PIN. " << remaining << " ATTEMPTS REMAINING.\n";
            }
        }

        // Lock the card after max retries
        auto lockedAccount = currentAccount;
        // In a real system, would also block the card
        accounts_.update(lockedAccount);

        return Error::pinLocked();
    }

    /**
     * @brief Process transaction menu
     */
    void processTransactions() {
        refreshSessionData();
        displayMenu();

        int option;
        std::cin >> option;
        clearInputBuffer();

        switch (static_cast<MenuOption>(option)) {
            case MenuOption::BalanceInquiry:
                balanceInquiry();
                break;
            case MenuOption::Withdrawal:
                cashWithdrawal();
                break;
            case MenuOption::Deposit:
                deposit();
                break;
            case MenuOption::Transfer:
                transfer();
                break;
            case MenuOption::PinChange:
                pinChange();
                break;
            case MenuOption::Exit:
                session_ = session_.deactivate();
                break;
            default:
                std::cout << "INVALID OPTION. PLEASE TRY AGAIN.\n";
        }
    }

    void displayMenu() const {
        std::cout << "\n";
        std::cout << "==========================================\n";
        std::cout << "HELLO, " << session_.holderName << "\n";
        std::cout << "==========================================\n";
        std::cout << "\n";
        std::cout << "PLEASE SELECT AN OPTION:\n";
        std::cout << "  1. BALANCE INQUIRY\n";
        std::cout << "  2. CASH WITHDRAWAL\n";
        std::cout << "  3. DEPOSIT\n";
        std::cout << "  4. TRANSFER\n";
        std::cout << "  5. CHANGE PIN\n";
        std::cout << "  9. EXIT\n";
        std::cout << "\n";
        std::cout << "ENTER OPTION: ";
    }

    /**
     * @brief Balance inquiry - uses immutable session data
     */
    void balanceInquiry() const {
        std::cout << "\n";
        std::cout << "==========================================\n";
        std::cout << "           BALANCE INQUIRY               \n";
        std::cout << "==========================================\n";
        std::cout << "CURRENT BALANCE:       " << session_.balance.toFormattedString() << "\n";
        std::cout << "AVAILABLE BALANCE:     " << session_.availableBalance.toFormattedString() << "\n";
        std::cout << "DAILY LIMIT REMAINING: " << session_.dailyRemaining.toFormattedString() << "\n";
        std::cout << "==========================================\n";
    }

    /**
     * @brief Cash withdrawal using Result pattern
     */
    void cashWithdrawal() {
        std::cout << "\nENTER WITHDRAWAL AMOUNT: $";
        double amountInput;
        std::cin >> amountInput;
        clearInputBuffer();

        // Create money amount using fromMajor for whole dollars
        GBP amount = GBP::fromMajor(static_cast<int64_t>(amountInput));

        // Get current account
        auto accountResult = accounts_.get(session_.accountNumber);
        if (!accountResult.isOk()) {
            displayError(Error::systemError("Account not found"));
            return;
        }

        Account account = accountResult.value();
        GBP balanceBefore = account.currentBalance();

        // Attempt debit using Account's Result-based method
        auto debitResult = account.debit(amount);

        debitResult.match(
            [&](const Account& updatedAccount) {
                // Success - update repository
                accounts_.update(updatedAccount);

                std::cout << "\n";
                std::cout << "==========================================\n";
                std::cout << "      WITHDRAWAL SUCCESSFUL              \n";
                std::cout << "==========================================\n";
                std::cout << "AMOUNT DISPENSED: " << amount.toFormattedString() << "\n";
                std::cout << "NEW BALANCE:      " << updatedAccount.currentBalance().toFormattedString() << "\n";
                std::cout << "==========================================\n";
                std::cout << "PLEASE TAKE YOUR CASH.\n";

                // Update session
                session_ = session_.withBalance(updatedAccount.currentBalance());
            },
            [this](const Error& error) {
                displayError(error);
            }
        );
    }

    /**
     * @brief Deposit funds using Result pattern
     */
    void deposit() {
        std::cout << "\nPLEASE INSERT CASH OR CHEQUE\n";
        std::cout << "ENTER DEPOSIT AMOUNT: $";
        double amountInput;
        std::cin >> amountInput;
        clearInputBuffer();

        GBP amount = GBP::fromMajor(static_cast<int64_t>(amountInput));

        if (amount <= GBP::zero()) {
            displayError(Error::invalidAmount());
            return;
        }

        auto accountResult = accounts_.get(session_.accountNumber);
        if (!accountResult.isOk()) {
            displayError(Error::systemError("Account not found"));
            return;
        }

        Account account = accountResult.value();

        auto creditResult = account.credit(amount);

        creditResult.match(
            [&](const Account& updatedAccount) {
                accounts_.update(updatedAccount);

                std::cout << "\n";
                std::cout << "==========================================\n";
                std::cout << "        DEPOSIT SUCCESSFUL               \n";
                std::cout << "==========================================\n";
                std::cout << "AMOUNT DEPOSITED: " << amount.toFormattedString() << "\n";
                std::cout << "NEW BALANCE:      " << updatedAccount.currentBalance().toFormattedString() << "\n";
                std::cout << "==========================================\n";

                session_ = session_.withBalance(updatedAccount.currentBalance());
            },
            [this](const Error& error) {
                displayError(error);
            }
        );
    }

    /**
     * @brief Transfer funds between accounts
     */
    void transfer() {
        std::cout << "\nENTER TARGET ACCOUNT NUMBER: ";
        std::string targetAccountStr;
        std::cin >> targetAccountStr;
        clearInputBuffer();

        std::cout << "ENTER TRANSFER AMOUNT: $";
        double amountInput;
        std::cin >> amountInput;
        clearInputBuffer();

        GBP amount = GBP::fromMajor(static_cast<int64_t>(amountInput));

        if (amount <= GBP::zero()) {
            displayError(Error::invalidAmount());
            return;
        }

        AccountNumber targetAccountNumber(targetAccountStr);

        // Get source account
        auto sourceResult = accounts_.get(session_.accountNumber);
        if (!sourceResult.isOk()) {
            displayError(Error::systemError("Source account not found"));
            return;
        }

        // Get target account
        auto targetResult = accounts_.get(targetAccountNumber);
        if (!targetResult.isOk()) {
            displayError(Error(404, "TARGET ACCOUNT NOT FOUND"));
            return;
        }

        Account sourceAccount = sourceResult.value();
        Account targetAccount = targetResult.value();

        if (!targetAccount.isActive()) {
            displayError(Error(403, "TARGET ACCOUNT NOT ACTIVE"));
            return;
        }

        // Attempt debit from source
        auto debitResult = sourceAccount.debit(amount);

        debitResult.match(
            [&](const Account& debitedSource) {
                // Credit target
                auto creditResult = targetAccount.credit(amount);

                creditResult.match(
                    [&](const Account& creditedTarget) {
                        // Both operations succeeded - update both accounts
                        accounts_.update(debitedSource);
                        accounts_.update(creditedTarget);

                        std::cout << "\n";
                        std::cout << "==========================================\n";
                        std::cout << "       TRANSFER SUCCESSFUL               \n";
                        std::cout << "==========================================\n";
                        std::cout << "AMOUNT TRANSFERRED: " << amount.toFormattedString() << "\n";
                        std::cout << "TO ACCOUNT:         " << targetAccountStr << "\n";
                        std::cout << "YOUR NEW BALANCE:   " << debitedSource.currentBalance().toFormattedString() << "\n";
                        std::cout << "==========================================\n";

                        session_ = session_.withBalance(debitedSource.currentBalance());
                    },
                    [this](const Error& error) {
                        displayError(error);
                    }
                );
            },
            [this](const Error& error) {
                displayError(error);
            }
        );
    }

    /**
     * @brief Change PIN using PinService
     */
    void pinChange() {
        std::cout << "\nENTER CURRENT PIN: ";
        std::string currentPin;
        std::cin >> currentPin;
        clearInputBuffer();

        auto accountResult = accounts_.get(session_.accountNumber);
        if (!accountResult.isOk()) {
            displayError(Error::systemError("Account not found"));
            return;
        }

        Account account = accountResult.value();

        // Validate current PIN
        auto validateResult = pinService_.validate(
            currentPin,
            account.pinInfo().hash,
            account.number().value()
        );

        if (!validateResult.isOk() || !validateResult.value().valid) {
            displayError(Error::pinInvalid());
            return;
        }

        std::cout << "ENTER NEW PIN: ";
        std::string newPin;
        std::cin >> newPin;
        clearInputBuffer();

        // Change PIN using service
        auto changeResult = pinService_.changePin(
            currentPin,
            newPin,
            account.pinInfo().hash,
            account.number().value()
        );

        changeResult.match(
            [&](const PinChangeResult& result) {
                if (result.success) {
                    auto updatedAccount = account.updatePinHash(result.newHash);
                    accounts_.update(updatedAccount);

                    std::cout << "\n";
                    std::cout << "==========================================\n";
                    std::cout << "     PIN CHANGED SUCCESSFULLY            \n";
                    std::cout << "==========================================\n";
                } else {
                    std::cout << "\n" << result.message << "\n";
                }
            },
            [this](const Error& error) {
                displayError(error);
            }
        );
    }

    void refreshSessionData() {
        auto accountResult = accounts_.get(session_.accountNumber);
        if (accountResult.isOk()) {
            const Account& account = accountResult.value();
            session_.balance = account.currentBalance();
            session_.availableBalance = account.availableBalance();
            session_.dailyRemaining = account.limits().remaining();
        }
    }

    void displayError(const Error& error) const {
        std::cout << "\n*** " << error.message() << " ***\n";
    }

    Result<bool> askToContinue() const {
        std::cout << "\nWould you like to start a new session? (Y/N): ";
        char choice;
        std::cin >> choice;
        clearInputBuffer();
        return (choice == 'Y' || choice == 'y');
    }

    static void clearInputBuffer() {
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
};

} // namespace atm

// ============================================================================
// Main Entry Point
// ============================================================================

int main() {
    using namespace atm;

    std::cout << "ATM System Starting...\n";
    std::cout << "======================\n";
    std::cout << "(Modern C++ Refactored Version)\n\n";

    // Create repositories with key extractors
    auto accountKeyExtractor = [](const Account& a) { return a.number(); };
    auto cardKeyExtractor = [](const Card& c) { return c.number; };

    AccountRepository accounts(accountKeyExtractor);
    CardRepository cards(cardKeyExtractor);

    // Initialize with sample data
    initializeSampleData(accounts, cards);

    // Create controller with dependency injection
    ATMController controller(accounts, cards);

    // Run - returns exit code without throwing
    return controller.run();
}
