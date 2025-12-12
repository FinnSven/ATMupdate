/**
 * @file ATMController.hpp
 * @brief Main ATM transaction controller
 *
 * Translation from COBOL program: ATM-MAIN.cbl
 *
 * This is the main controller that orchestrates the ATM session:
 * - Card validation
 * - PIN verification
 * - Transaction processing
 * - Session management
 */

#ifndef ATM_CONTROLLER_HPP
#define ATM_CONTROLLER_HPP

#include "Types.hpp"
#include "Decimal.hpp"
#include "Account.hpp"
#include "Card.hpp"
#include "Transaction.hpp"
#include "DataStore.hpp"
#include "PinValidator.hpp"
#include "WithdrawalService.hpp"
#include "TransactionLogger.hpp"
#include <iostream>
#include <string>
#include <limits>
#include <memory>

namespace atm {

/**
 * @struct ATMInfo
 * @brief ATM terminal information - translates COBOL WS-ATM-INFO
 */
struct ATMInfo {
    std::string id = "ATM001";                           // WS-ATM-ID
    std::string location = "LONDON BRANCH - HIGH STREET"; // WS-ATM-LOCATION
};

/**
 * @struct SessionContext
 * @brief Current session data - translates COBOL WS-CURRENT-SESSION
 */
struct SessionContext {
    CardNumber cardNumber;          // WS-CURR-CARD-NUM
    AccountNumber accountNumber;    // WS-CURR-ACCT-NUM
    std::string holderName;         // WS-CURR-HOLDER-NAME
    Decimal balance;                // WS-CURR-BALANCE
    Decimal availableBalance;       // WS-CURR-AVAILABLE
    Decimal dailyRemaining;         // WS-CURR-DAILY-REMAINING
    bool isActive = false;          // WS-SESSION-ACTIVE

    void clear() {
        cardNumber.clear();
        accountNumber.clear();
        holderName.clear();
        balance = Decimal::zero();
        availableBalance = Decimal::zero();
        dailyRemaining = Decimal::zero();
        isActive = false;
    }
};

/**
 * @class ATMController
 * @brief Main ATM controller - translates COBOL ATM-MAIN.cbl
 *
 * Translates COBOL PROCEDURE DIVISION paragraphs:
 *   - 0000-MAIN-CONTROL      -> run()
 *   - 1000-INITIALIZE        -> initialize()
 *   - 2000-PROCESS-ATM-SESSION -> processSession()
 *   - 2100-READ-CARD         -> readCard()
 *   - 2110-VALIDATE-CARD     -> validateCard()
 *   - 2120-LOAD-ACCOUNT      -> loadAccount()
 *   - 2200-VALIDATE-PIN      -> validatePin()
 *   - 2300-PROCESS-TRANSACTIONS -> processTransactions()
 *   - 3000-BALANCE-INQUIRY   -> balanceInquiry()
 *   - 4000-CASH-WITHDRAWAL   -> cashWithdrawal()
 *   - 5000-DEPOSIT           -> deposit()
 *   - 6000-TRANSFER          -> transfer()
 *   - 7000-PIN-CHANGE        -> pinChange()
 *   - 9000-TERMINATE         -> terminate()
 */
class ATMController {
public:
    /**
     * @brief Constructor - initializes services
     */
    ATMController()
        : withdrawalService_(dataStore_)
        , transactionLogger_(dataStore_) {}

    /**
     * @brief Main entry point - translates COBOL 0000-MAIN-CONTROL
     *
     * COBOL:
     *   PERFORM 1000-INITIALIZE
     *   PERFORM 2000-PROCESS-ATM-SESSION UNTIL SESSION-ENDED
     *   PERFORM 9000-TERMINATE
     *   STOP RUN.
     */
    void run() {
        initialize();

        // Main session loop
        bool continueRunning = true;
        while (continueRunning) {
            continueRunning = processSession();
        }

        terminate();
    }

private:
    // Services
    DataStore dataStore_;
    PinValidator pinValidator_;
    WithdrawalService withdrawalService_;
    TransactionLogger transactionLogger_;

    // State
    ATMInfo atmInfo_;
    SessionContext session_;
    ResponseCode lastResponseCode_ = ResponseCode::Success;
    std::string lastResponseMessage_;

    // Constants - translates COBOL WS-CONSTANTS
    static constexpr int MAX_PIN_RETRIES = 3;  // WS-MAX-RETRIES

    /**
     * @brief Initialize ATM system
     *
     * Translates COBOL 1000-INITIALIZE paragraph
     */
    void initialize() {
        session_.clear();
        lastResponseCode_ = ResponseCode::Success;

        // COBOL: ACCEPT WS-CURRENT-DATE FROM DATE YYYYMMDD
        // (Done automatically in Types.hpp functions)
    }

    /**
     * @brief Process one ATM session
     *
     * Translates COBOL 2000-PROCESS-ATM-SESSION paragraph
     */
    bool processSession() {
        displayWelcome();

        // Read and validate card
        if (!readCard()) {
            displayMessage(lastResponseMessage_);
            return askToContinue();
        }

        // Validate PIN
        if (!validatePin()) {
            displayMessage(lastResponseMessage_);
            return askToContinue();
        }

        // Process transactions until user exits
        session_.isActive = true;
        while (session_.isActive) {
            processTransactions();
        }

        displayMessage("THANK YOU FOR BANKING WITH US.");
        displayMessage("PLEASE TAKE YOUR CARD.");
        std::cout << "\n";

        return askToContinue();
    }

    /**
     * @brief Display welcome screen
     */
    void displayWelcome() {
        std::cout << "\n";
        std::cout << "==========================================\n";
        std::cout << "     WELCOME TO FIRST NATIONAL BANK      \n";
        std::cout << "==========================================\n";
        std::cout << "\n";
        std::cout << "PLEASE INSERT YOUR CARD\n";
    }

    /**
     * @brief Read and validate card
     *
     * Translates COBOL 2100-READ-CARD paragraph
     */
    bool readCard() {
        std::cout << "ENTER CARD NUMBER: ";
        std::string cardNum;
        std::cin >> cardNum;
        clearInputBuffer();

        // Look up card in data store
        // COBOL: MOVE WS-INPUT-CARD-NUM TO CARD-NUMBER
        //        READ CARD-FILE ...
        auto cardOpt = dataStore_.cards().get(cardNum);

        if (!cardOpt) {
            lastResponseCode_ = ResponseCode::InvalidCard;
            lastResponseMessage_ = getResponseMessage(ResponseCode::InvalidCard);
            return false;
        }

        return validateCard(*cardOpt);
    }

    /**
     * @brief Validate card status
     *
     * Translates COBOL 2110-VALIDATE-CARD paragraph
     */
    bool validateCard(const Card& card) {
        // COBOL: EVALUATE TRUE
        //        WHEN CARD-BLOCKED ...
        //        WHEN CARD-EXPIRED ...

        if (card.isBlocked()) {
            lastResponseCode_ = ResponseCode::CardBlocked;
            lastResponseMessage_ = getResponseMessage(ResponseCode::CardBlocked);
            return false;
        }

        if (card.isExpired()) {
            lastResponseCode_ = ResponseCode::CardExpired;
            lastResponseMessage_ = getResponseMessage(ResponseCode::CardExpired);
            return false;
        }

        if (card.isReportedLost() || card.isReportedStolen()) {
            lastResponseCode_ = ResponseCode::CardBlocked;
            lastResponseMessage_ = getResponseMessage(ResponseCode::CardBlocked);
            return false;
        }

        if (!card.isActive()) {
            lastResponseCode_ = ResponseCode::InvalidCard;
            lastResponseMessage_ = getResponseMessage(ResponseCode::InvalidCard);
            return false;
        }

        // Card is valid - load account
        session_.cardNumber = card.getNumber();
        session_.accountNumber = card.getPrimaryAccount();

        return loadAccount();
    }

    /**
     * @brief Load account data for session
     *
     * Translates COBOL 2120-LOAD-ACCOUNT paragraph
     */
    bool loadAccount() {
        auto accountOpt = dataStore_.accounts().get(session_.accountNumber);

        if (!accountOpt) {
            lastResponseCode_ = ResponseCode::SystemError;
            lastResponseMessage_ = getResponseMessage(ResponseCode::SystemError);
            return false;
        }

        const Account& account = *accountOpt;

        // COBOL: MOVE fields TO WS-CURR-xxx
        session_.holderName = account.getHolderInfo().name;
        session_.balance = account.getBalances().currentBalance;
        session_.availableBalance = account.getBalances().availableBalance;
        session_.dailyRemaining = account.getLimits().getDailyRemaining();

        return true;
    }

    /**
     * @brief Validate PIN with retry logic
     *
     * Translates COBOL 2200-VALIDATE-PIN paragraph
     */
    bool validatePin() {
        auto accountOpt = dataStore_.accounts().get(session_.accountNumber);
        if (!accountOpt) return false;

        Account account = *accountOpt;

        // Check if already locked
        if (account.getPinData().isLocked()) {
            lastResponseCode_ = ResponseCode::PinLocked;
            lastResponseMessage_ = getResponseMessage(ResponseCode::PinLocked);
            return false;
        }

        // COBOL: PERFORM 2210-PIN-ENTRY UNTIL success OR max retries
        int retryCount = 0;
        while (retryCount < MAX_PIN_RETRIES) {
            std::cout << "ENTER YOUR PIN: ";
            std::string pin;
            std::cin >> pin;
            clearInputBuffer();

            // Validate PIN
            PinValidateRequest request;
            request.pinEntered = pin;
            request.storedHash = account.getPinData().hash;
            request.accountNumber = session_.accountNumber;
            request.operation = PinValidateRequest::Operation::Validate;

            PinValidateResponse response = pinValidator_.process(request);

            if (response.isSuccess()) {
                // Reset failed attempts on success
                account.resetPinAttempts();
                dataStore_.accounts().update(account);
                lastResponseCode_ = ResponseCode::Success;
                return true;
            }

            // Failed attempt
            retryCount++;
            account.recordFailedPinAttempt();
            dataStore_.accounts().update(account);

            int remaining = MAX_PIN_RETRIES - retryCount;
            if (remaining > 0) {
                std::cout << "INCORRECT PIN. " << remaining << " ATTEMPTS REMAINING.\n";
            }
        }

        // Max retries exceeded - lock card
        // COBOL: PERFORM 2220-LOCK-CARD
        lockCard();

        lastResponseCode_ = ResponseCode::PinLocked;
        lastResponseMessage_ = getResponseMessage(ResponseCode::PinLocked);
        return false;
    }

    /**
     * @brief Lock the card after too many PIN failures
     *
     * Translates COBOL 2220-LOCK-CARD paragraph
     */
    void lockCard() {
        auto cardOpt = dataStore_.cards().get(session_.cardNumber);
        if (cardOpt) {
            Card card = *cardOpt;
            card.block();
            dataStore_.cards().update(card);
        }
    }

    /**
     * @brief Display menu and process selected transaction
     *
     * Translates COBOL 2300-PROCESS-TRANSACTIONS paragraph
     */
    void processTransactions() {
        refreshSessionData();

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

        int option;
        std::cin >> option;
        clearInputBuffer();

        // COBOL: EVALUATE TRUE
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
                session_.isActive = false;
                break;
            default:
                std::cout << "INVALID OPTION. PLEASE TRY AGAIN.\n";
        }
    }

    /**
     * @brief Balance inquiry
     *
     * Translates COBOL 3000-BALANCE-INQUIRY paragraph
     */
    void balanceInquiry() {
        TransactionId transId = transactionLogger_.generateId();

        std::cout << "\n";
        std::cout << "==========================================\n";
        std::cout << "           BALANCE INQUIRY               \n";
        std::cout << "==========================================\n";
        std::cout << "CURRENT BALANCE:       " << session_.balance.toFormattedString() << "\n";
        std::cout << "AVAILABLE BALANCE:     " << session_.availableBalance.toFormattedString() << "\n";
        std::cout << "DAILY LIMIT REMAINING: " << session_.dailyRemaining.toFormattedString() << "\n";
        std::cout << "==========================================\n";

        // Log transaction
        logTransaction(transId, TransactionType::Inquiry, Decimal::zero(),
                      TransactionStatus::Success, ResponseCode::Success);
    }

    /**
     * @brief Cash withdrawal
     *
     * Translates COBOL 4000-CASH-WITHDRAWAL paragraph
     */
    void cashWithdrawal() {
        TransactionId transId = transactionLogger_.generateId();

        std::cout << "\n";
        std::cout << "ENTER WITHDRAWAL AMOUNT: ";
        double amountInput;
        std::cin >> amountInput;
        clearInputBuffer();

        Decimal amount(std::to_string(amountInput));

        // Process withdrawal via service
        WithdrawalRequest request;
        request.accountNumber = session_.accountNumber;
        request.amount = amount;
        request.atmId = atmInfo_.id;
        request.cardNumber = session_.cardNumber;
        request.transactionId = transId;

        WithdrawalResponse response = withdrawalService_.process(request);

        if (response.isSuccess()) {
            std::cout << "\n";
            std::cout << "==========================================\n";
            std::cout << "      WITHDRAWAL SUCCESSFUL              \n";
            std::cout << "==========================================\n";
            std::cout << "AMOUNT DISPENSED: " << response.amountDispensed.toFormattedString() << "\n";
            std::cout << "NEW BALANCE:      " << response.balanceAfter.toFormattedString() << "\n";
            std::cout << "==========================================\n";
            std::cout << "PLEASE TAKE YOUR CASH.\n";
            std::cout << "Notes: " << response.dispenseDetail.notes20 << " x £20, "
                      << response.dispenseDetail.notes10 << " x £10\n";

            logTransaction(transId, TransactionType::Withdrawal, amount,
                          TransactionStatus::Success, ResponseCode::Success,
                          response.balanceBefore, response.balanceAfter);
        } else {
            displayMessage(response.resultMessage);
            logTransaction(transId, TransactionType::Withdrawal, amount,
                          TransactionStatus::Failed, response.resultCode);
        }
    }

    /**
     * @brief Deposit funds
     *
     * Translates COBOL 5000-DEPOSIT paragraph
     */
    void deposit() {
        TransactionId transId = transactionLogger_.generateId();

        std::cout << "\n";
        std::cout << "PLEASE INSERT CASH OR CHEQUE\n";
        std::cout << "ENTER DEPOSIT AMOUNT: ";
        double amountInput;
        std::cin >> amountInput;
        clearInputBuffer();

        Decimal amount(std::to_string(amountInput));

        if (amount <= Decimal::zero()) {
            displayMessage(getResponseMessage(ResponseCode::InvalidAmount));
            logTransaction(transId, TransactionType::Deposit, amount,
                          TransactionStatus::Failed, ResponseCode::InvalidAmount);
            return;
        }

        // Get account and credit it
        auto accountOpt = dataStore_.accounts().get(session_.accountNumber);
        if (!accountOpt) {
            displayMessage(getResponseMessage(ResponseCode::SystemError));
            return;
        }

        Account account = *accountOpt;
        Decimal balanceBefore = account.getBalances().currentBalance;

        account.credit(amount);
        dataStore_.accounts().update(account);

        Decimal balanceAfter = account.getBalances().currentBalance;

        std::cout << "\n";
        std::cout << "==========================================\n";
        std::cout << "        DEPOSIT SUCCESSFUL               \n";
        std::cout << "==========================================\n";
        std::cout << "AMOUNT DEPOSITED: " << amount.toFormattedString() << "\n";
        std::cout << "NEW BALANCE:      " << balanceAfter.toFormattedString() << "\n";
        std::cout << "==========================================\n";

        logTransaction(transId, TransactionType::Deposit, amount,
                      TransactionStatus::Success, ResponseCode::Success,
                      balanceBefore, balanceAfter);
    }

    /**
     * @brief Transfer funds to another account
     *
     * Translates COBOL 6000-TRANSFER paragraph
     */
    void transfer() {
        TransactionId transId = transactionLogger_.generateId();

        std::cout << "\n";
        std::cout << "ENTER TARGET ACCOUNT NUMBER: ";
        std::string targetAccount;
        std::cin >> targetAccount;
        clearInputBuffer();

        std::cout << "ENTER TRANSFER AMOUNT: ";
        double amountInput;
        std::cin >> amountInput;
        clearInputBuffer();

        Decimal amount(std::to_string(amountInput));

        // Validate amount
        if (amount <= Decimal::zero()) {
            displayMessage(getResponseMessage(ResponseCode::InvalidAmount));
            return;
        }

        // Get source account
        auto sourceOpt = dataStore_.accounts().get(session_.accountNumber);
        if (!sourceOpt) {
            displayMessage(getResponseMessage(ResponseCode::SystemError));
            return;
        }

        Account sourceAccount = *sourceOpt;

        // Check balance
        if (amount > sourceAccount.getBalances().availableBalance) {
            displayMessage(getResponseMessage(ResponseCode::InsufficientFunds));
            logTransaction(transId, TransactionType::Transfer, amount,
                          TransactionStatus::Failed, ResponseCode::InsufficientFunds);
            return;
        }

        // Get target account
        auto targetOpt = dataStore_.accounts().get(targetAccount);
        if (!targetOpt) {
            displayMessage("TARGET ACCOUNT NOT FOUND");
            return;
        }

        Account targetAcc = *targetOpt;
        if (!targetAcc.isActive()) {
            displayMessage("TARGET ACCOUNT NOT ACTIVE");
            return;
        }

        // Process transfer
        Decimal balanceBefore = sourceAccount.getBalances().currentBalance;

        sourceAccount.debit(amount);
        targetAcc.credit(amount);

        dataStore_.accounts().update(sourceAccount);
        dataStore_.accounts().update(targetAcc);

        Decimal balanceAfter = sourceAccount.getBalances().currentBalance;

        std::cout << "\n";
        std::cout << "==========================================\n";
        std::cout << "       TRANSFER SUCCESSFUL               \n";
        std::cout << "==========================================\n";
        std::cout << "AMOUNT TRANSFERRED: " << amount.toFormattedString() << "\n";
        std::cout << "TO ACCOUNT:         " << targetAccount << "\n";
        std::cout << "YOUR NEW BALANCE:   " << balanceAfter.toFormattedString() << "\n";
        std::cout << "==========================================\n";

        // Log with target account
        Transaction trans(transId, TransactionType::Transfer,
                         session_.accountNumber, amount);
        trans.setTargetAccount(targetAccount);
        trans.setAtmInfo({atmInfo_.id, atmInfo_.location});
        trans.setCardNumber(session_.cardNumber);
        trans.setBalanceBefore(balanceBefore);
        trans.setBalanceAfter(balanceAfter);
        trans.markSuccess();
        transactionLogger_.log(trans);
    }

    /**
     * @brief Change PIN
     *
     * Translates COBOL 7000-PIN-CHANGE paragraph
     */
    void pinChange() {
        TransactionId transId = transactionLogger_.generateId();

        std::cout << "\n";
        std::cout << "ENTER CURRENT PIN: ";
        std::string currentPin;
        std::cin >> currentPin;
        clearInputBuffer();

        // Validate current PIN
        auto accountOpt = dataStore_.accounts().get(session_.accountNumber);
        if (!accountOpt) {
            displayMessage(getResponseMessage(ResponseCode::SystemError));
            return;
        }

        Account account = *accountOpt;

        PinValidateRequest validateRequest;
        validateRequest.pinEntered = currentPin;
        validateRequest.storedHash = account.getPinData().hash;
        validateRequest.accountNumber = session_.accountNumber;
        validateRequest.operation = PinValidateRequest::Operation::Validate;

        PinValidateResponse validateResponse = pinValidator_.process(validateRequest);

        if (!validateResponse.isSuccess()) {
            displayMessage(getResponseMessage(ResponseCode::InvalidPin));
            logTransaction(transId, TransactionType::PinChange, Decimal::zero(),
                          TransactionStatus::Failed, ResponseCode::InvalidPin);
            return;
        }

        // Get new PIN
        std::cout << "ENTER NEW PIN: ";
        std::string newPin;
        std::cin >> newPin;
        clearInputBuffer();

        // Generate hash for new PIN
        PinValidateRequest hashRequest;
        hashRequest.pinEntered = newPin;
        hashRequest.accountNumber = session_.accountNumber;
        hashRequest.operation = PinValidateRequest::Operation::GenerateHash;

        PinValidateResponse hashResponse = pinValidator_.process(hashRequest);

        if (!hashResponse.isSuccess()) {
            displayMessage(hashResponse.resultMessage);
            return;
        }

        // Check PIN strength
        if (hashResponse.strength == PinStrength::Weak) {
            std::cout << "WARNING: This PIN is weak. Consider using a stronger PIN.\n";
        }

        // Update account with new PIN hash
        account.updatePinHash(hashResponse.generatedHash);
        dataStore_.accounts().update(account);

        std::cout << "\n";
        std::cout << "==========================================\n";
        std::cout << "     PIN CHANGED SUCCESSFULLY            \n";
        std::cout << "==========================================\n";

        logTransaction(transId, TransactionType::PinChange, Decimal::zero(),
                      TransactionStatus::Success, ResponseCode::Success);
    }

    /**
     * @brief Refresh session data from database
     */
    void refreshSessionData() {
        auto accountOpt = dataStore_.accounts().get(session_.accountNumber);
        if (accountOpt) {
            const Account& account = *accountOpt;
            session_.balance = account.getBalances().currentBalance;
            session_.availableBalance = account.getBalances().availableBalance;
            session_.dailyRemaining = account.getLimits().getDailyRemaining();
        }
    }

    /**
     * @brief Log a transaction
     */
    void logTransaction(const TransactionId& id,
                       TransactionType type,
                       const Decimal& amount,
                       TransactionStatus status,
                       ResponseCode code,
                       const Decimal& balBefore = Decimal::zero(),
                       const Decimal& balAfter = Decimal::zero()) {
        Transaction trans(id, type, session_.accountNumber, amount);
        trans.setAtmInfo({atmInfo_.id, atmInfo_.location});
        trans.setCardNumber(session_.cardNumber);
        trans.setStatus(status);
        trans.setResponseCode(code);
        trans.setBalanceBefore(balBefore);
        trans.setBalanceAfter(balAfter);
        transactionLogger_.log(trans);
    }

    /**
     * @brief Display a message to the user
     */
    void displayMessage(const std::string& message) {
        std::cout << "\n" << message << "\n";
    }

    /**
     * @brief Ask if user wants to start another session
     */
    bool askToContinue() {
        std::cout << "\nWould you like to start a new session? (Y/N): ";
        char choice;
        std::cin >> choice;
        clearInputBuffer();
        return (choice == 'Y' || choice == 'y');
    }

    /**
     * @brief Clear input buffer
     */
    void clearInputBuffer() {
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }

    /**
     * @brief Terminate ATM system
     *
     * Translates COBOL 9000-TERMINATE paragraph
     */
    void terminate() {
        std::cout << "\n";
        std::cout << "==========================================\n";
        std::cout << "          ATM SESSION ENDED              \n";
        std::cout << "==========================================\n";
    }
};

} // namespace atm

#endif // ATM_CONTROLLER_HPP
