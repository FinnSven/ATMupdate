/**
 * @file WithdrawalService.hpp
 * @brief Cash withdrawal processing service
 *
 * Translation from COBOL program: CASH-WDR.cbl
 *
 * COBOL CALL interface:
 *   CALL 'CASH-WDR' USING WITHDRAWAL-REQUEST
 *                         WITHDRAWAL-RESPONSE
 */

#ifndef ATM_WITHDRAWAL_SERVICE_HPP
#define ATM_WITHDRAWAL_SERVICE_HPP

#include "Types.hpp"
#include "Decimal.hpp"
#include "Account.hpp"
#include "DataStore.hpp"
#include <string>

namespace atm {

/**
 * @struct WithdrawalRequest
 * @brief Translates COBOL 01 WITHDRAWAL-REQUEST in LINKAGE SECTION
 */
struct WithdrawalRequest {
    AccountNumber accountNumber;  // WDR-ACCOUNT-NUMBER PIC X(16)
    Decimal amount;               // WDR-AMOUNT         PIC S9(09)V99 COMP-3
    std::string atmId;            // WDR-ATM-ID         PIC X(10)
    CardNumber cardNumber;        // WDR-CARD-NUMBER    PIC X(16)
    TransactionId transactionId;  // WDR-TRANSACTION-ID PIC X(20)
    bool isFastCash = false;      // WDR-FAST-CASH      PIC X(01)
    bool printReceipt = true;     // WDR-RECEIPT-REQUIRED PIC X(01)
};

/**
 * @struct DispenseDetail
 * @brief Translates COBOL WDS-DISPENSE-DETAIL group
 */
struct DispenseDetail {
    int notes20 = 0;  // WDS-NOTES-20 PIC 9(03)
    int notes10 = 0;  // WDS-NOTES-10 PIC 9(03)
};

/**
 * @struct WithdrawalResponse
 * @brief Translates COBOL 01 WITHDRAWAL-RESPONSE in LINKAGE SECTION
 */
struct WithdrawalResponse {
    ResponseCode resultCode = ResponseCode::Success;
    std::string resultMessage;
    Decimal amountDispensed;      // WDS-AMOUNT-DISPENSED
    Decimal balanceBefore;        // WDS-BALANCE-BEFORE
    Decimal balanceAfter;         // WDS-BALANCE-AFTER
    Decimal availableAfter;       // WDS-AVAILABLE-AFTER
    Decimal dailyRemaining;       // WDS-DAILY-REMAINING
    DispenseDetail dispenseDetail;
    std::string authorizationCode; // WDS-AUTHORIZATION-CODE PIC X(12)

    bool isSuccess() const {
        return resultCode == ResponseCode::Success;
    }
};

/**
 * @class WithdrawalService
 * @brief Cash withdrawal processing - translates COBOL CASH-WDR.cbl
 *
 * Translates COBOL PROCEDURE DIVISION paragraphs:
 *   - 0000-MAIN           -> process()
 *   - 1000-VALIDATE-REQUEST -> validateRequest()
 *   - 3000-RETRIEVE-ACCOUNT -> (done via DataStore)
 *   - 4000-VALIDATE-WITHDRAWAL -> validateWithdrawal()
 *   - 5000-PROCESS-WITHDRAWAL -> processWithdrawal()
 *   - 6000-CALCULATE-DISPENSE -> calculateDispense()
 */
class WithdrawalService {
public:
    /**
     * @brief Constructor with data store reference
     */
    explicit WithdrawalService(DataStore& dataStore)
        : dataStore_(dataStore) {}

    // ATM Configuration - translates COBOL WS-ATM-CONFIG
    static constexpr double MIN_WITHDRAWAL = 10.00;   // WS-MIN-WITHDRAWAL
    static constexpr double MAX_WITHDRAWAL = 500.00;  // WS-MAX-WITHDRAWAL
    static constexpr int DISPENSE_MULTIPLE = 10;      // WS-DISPENSE-MULTIPLE

    /**
     * @brief Main entry point - translates COBOL 0000-MAIN
     */
    WithdrawalResponse process(const WithdrawalRequest& request) {
        WithdrawalResponse response;
        currentDate_ = getCurrentDate();

        // 1000-VALIDATE-REQUEST
        response = validateRequest(request);
        if (!response.isSuccess()) return response;

        // 3000-RETRIEVE-ACCOUNT
        auto accountOpt = dataStore_.accounts().get(request.accountNumber);
        if (!accountOpt) {
            response.resultCode = ResponseCode::AccountNotFound;
            response.resultMessage = "ACCOUNT NOT FOUND";
            return response;
        }
        Account account = *accountOpt;

        // 4000-VALIDATE-WITHDRAWAL
        response = validateWithdrawal(request, account);
        if (!response.isSuccess()) return response;

        // 5000-PROCESS-WITHDRAWAL
        response = processWithdrawal(request, account);
        if (!response.isSuccess()) return response;

        // 6000-CALCULATE-DISPENSE
        calculateDispense(request.amount, response);

        return response;
    }

private:
    DataStore& dataStore_;
    Date currentDate_ = 0;
    Decimal atmCashAvailable_ = Decimal(50000, 0);  // WS-ATM-CASH-AVAILABLE

    /**
     * @brief Validate withdrawal request
     *
     * Translates COBOL 1000-VALIDATE-REQUEST paragraph
     */
    WithdrawalResponse validateRequest(const WithdrawalRequest& request) {
        WithdrawalResponse response;
        response.resultCode = ResponseCode::Success;

        // Check amount is positive
        // COBOL: IF WDR-AMOUNT <= 0
        if (request.amount <= Decimal::zero()) {
            response.resultCode = ResponseCode::InvalidAmount;
            response.resultMessage = getResponseMessage(ResponseCode::InvalidAmount);
            return response;
        }

        // Check minimum withdrawal
        // COBOL: IF WDR-AMOUNT < WS-MIN-WITHDRAWAL
        if (request.amount < Decimal::fromDollars(static_cast<int64_t>(MIN_WITHDRAWAL))) {
            response.resultCode = ResponseCode::InvalidAmount;
            response.resultMessage = "MINIMUM WITHDRAWAL IS $" +
                                    std::to_string(static_cast<int>(MIN_WITHDRAWAL));
            return response;
        }

        // Check maximum withdrawal
        // COBOL: IF WDR-AMOUNT > WS-MAX-WITHDRAWAL
        if (request.amount > Decimal::fromDollars(static_cast<int64_t>(MAX_WITHDRAWAL))) {
            response.resultCode = ResponseCode::InvalidAmount;
            response.resultMessage = "MAXIMUM WITHDRAWAL IS $" +
                                    std::to_string(static_cast<int>(MAX_WITHDRAWAL));
            return response;
        }

        // Check dispense multiple (must be multiple of 10)
        // COBOL: DIVIDE WS-AMOUNT-CHECK BY WS-DISPENSE-MULTIPLE
        //        GIVING ... REMAINDER WS-DISPENSE-REMAINDER
        if (request.amount.toCents() % (DISPENSE_MULTIPLE * 100) != 0) {
            response.resultCode = ResponseCode::InvalidAmount;
            response.resultMessage = "AMOUNT MUST BE MULTIPLE OF 10";
            return response;
        }

        // Check ATM has enough cash
        // COBOL: IF WDR-AMOUNT > WS-ATM-CASH-AVAILABLE
        if (request.amount > atmCashAvailable_) {
            response.resultCode = ResponseCode::AtmEmpty;
            response.resultMessage = "ATM CANNOT DISPENSE THIS AMOUNT";
            return response;
        }

        return response;
    }

    /**
     * @brief Validate withdrawal against account
     *
     * Translates COBOL 4000-VALIDATE-WITHDRAWAL paragraph
     */
    WithdrawalResponse validateWithdrawal(const WithdrawalRequest& request,
                                          const Account& account) {
        WithdrawalResponse response;
        response.resultCode = ResponseCode::Success;

        // Check account status
        // COBOL: IF NOT ACCT-ACTIVE ... EVALUATE TRUE ...
        if (!account.isActive()) {
            if (account.isFrozen()) {
                response.resultCode = ResponseCode::AccountFrozen;
                response.resultMessage = getResponseMessage(ResponseCode::AccountFrozen);
            } else if (account.isClosed()) {
                response.resultCode = ResponseCode::AccountClosed;
                response.resultMessage = getResponseMessage(ResponseCode::AccountClosed);
            } else {
                response.resultCode = ResponseCode::AccountFrozen;
                response.resultMessage = "ACCOUNT NOT AVAILABLE";
            }
            return response;
        }

        // Check available balance
        // COBOL: IF WDR-AMOUNT > ACCT-AVAILABLE-BAL
        if (request.amount > account.getBalances().availableBalance) {
            response.resultCode = ResponseCode::InsufficientFunds;
            response.resultMessage = getResponseMessage(ResponseCode::InsufficientFunds);
            return response;
        }

        // Check daily limit
        // COBOL: COMPUTE WS-DAILY-REMAINING = ACCT-DAILY-LIMIT - ACCT-DAILY-WITHDRAWN
        //        IF WDR-AMOUNT > WS-DAILY-REMAINING
        Decimal dailyRemaining = account.getLimits().getDailyRemaining();
        if (request.amount > dailyRemaining) {
            response.resultCode = ResponseCode::ExceedsLimit;
            response.resultMessage = getResponseMessage(ResponseCode::ExceedsLimit);
            return response;
        }

        return response;
    }

    /**
     * @brief Process the withdrawal
     *
     * Translates COBOL 5000-PROCESS-WITHDRAWAL paragraph
     */
    WithdrawalResponse processWithdrawal(const WithdrawalRequest& request,
                                         Account& account) {
        WithdrawalResponse response;

        // Store balance before
        // COBOL: MOVE ACCT-CURRENT-BAL TO WDS-BALANCE-BEFORE
        response.balanceBefore = account.getBalances().currentBalance;

        // Update account
        // COBOL:
        //   COMPUTE WS-NEW-BALANCE = ACCT-CURRENT-BAL - WDR-AMOUNT
        //   COMPUTE WS-NEW-AVAILABLE = ACCT-AVAILABLE-BAL - WDR-AMOUNT
        //   ADD WDR-AMOUNT TO ACCT-DAILY-WITHDRAWN
        account.debit(request.amount);

        // Save to data store
        // COBOL: REWRITE ACCOUNT-RECORD
        FileStatus status = dataStore_.accounts().update(account);
        if (status != FileStatus::Ok) {
            response.resultCode = ResponseCode::DatabaseError;
            response.resultMessage = getResponseMessage(ResponseCode::SystemError);
            return response;
        }

        // Set response fields
        response.resultCode = ResponseCode::Success;
        response.resultMessage = getResponseMessage(ResponseCode::Success);
        response.amountDispensed = request.amount;
        response.balanceAfter = account.getBalances().currentBalance;
        response.availableAfter = account.getBalances().availableBalance;
        response.dailyRemaining = account.getLimits().getDailyRemaining();

        // Generate authorization code
        // COBOL: STRING WDR-ATM-ID WS-CURRENT-DATE(5:4) INTO WDS-AUTHORIZATION-CODE
        response.authorizationCode = request.atmId +
                                    std::to_string(currentDate_).substr(4, 4);

        // Update ATM cash (simulation)
        atmCashAvailable_ -= request.amount;

        return response;
    }

    /**
     * @brief Calculate note dispense combination
     *
     * Translates COBOL 6000-CALCULATE-DISPENSE paragraph
     *
     * Prefer 20s, then 10s for optimal note usage
     */
    void calculateDispense(const Decimal& amount, WithdrawalResponse& response) {
        int64_t amountInDollars = amount.toDollars();

        // Calculate 20s
        // COBOL: DIVIDE WS-AMOUNT-CHECK BY 20 GIVING WS-DISPENSE-20
        //        REMAINDER WS-DISPENSE-REMAINDER
        int notes20 = static_cast<int>(amountInDollars / 20);
        int64_t remainder = amountInDollars % 20;

        // Remaining amount in 10s
        // COBOL: IF WS-DISPENSE-REMAINDER >= 10
        //        DIVIDE WS-DISPENSE-REMAINDER BY 10 GIVING WS-DISPENSE-10
        int notes10 = 0;
        if (remainder >= 10) {
            notes10 = static_cast<int>(remainder / 10);
            remainder = remainder % 10;
        }

        // If we can't make exact amount, adjust
        // COBOL: IF WS-DISPENSE-REMAINDER > 0 AND < 10
        //        SUBTRACT 1 FROM WS-DISPENSE-20
        //        ADD 3 TO WS-DISPENSE-10
        if (remainder > 0 && notes20 > 0) {
            notes20--;
            notes10 += 2;  // 20 = 2 x 10
        }

        response.dispenseDetail.notes20 = notes20;
        response.dispenseDetail.notes10 = notes10;
    }
};

} // namespace atm

#endif // ATM_WITHDRAWAL_SERVICE_HPP
