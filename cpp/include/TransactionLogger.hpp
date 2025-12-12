/**
 * @file TransactionLogger.hpp
 * @brief Transaction logging service
 *
 * Translation from COBOL program: TRAN-LOG.cbl
 *
 * COBOL CALL interface:
 *   CALL 'TRAN-LOG' USING TRAN-LOG-REQUEST
 *                         TRAN-LOG-RESPONSE
 */

#ifndef ATM_TRANSACTION_LOGGER_HPP
#define ATM_TRANSACTION_LOGGER_HPP

#include "Types.hpp"
#include "Decimal.hpp"
#include "Transaction.hpp"
#include "DataStore.hpp"
#include <string>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <atomic>

namespace atm {

/**
 * @struct TransactionLogRequest
 * @brief Translates COBOL 01 TRAN-LOG-REQUEST in LINKAGE SECTION
 */
struct TransactionLogRequest {
    enum class Operation {
        LogTransaction = 'T',  // TLR-LOG-TRANSACTION
        LogAudit = 'A',        // TLR-LOG-AUDIT
        GenerateId = 'G',      // TLR-GENERATE-ID
        QueryTransaction = 'Q' // TLR-QUERY-TRANS
    };

    Operation operation = Operation::LogTransaction;

    // Transaction data (TLR-TRANSACTION-DATA group)
    TransactionId transactionId;
    TransactionType transactionType = TransactionType::Inquiry;
    AccountNumber account;
    Decimal amount;
    AccountNumber targetAccount;
    std::string atmId;
    std::string atmLocation;
    CardNumber cardNumber;
    TransactionStatus status = TransactionStatus::Pending;
    ResponseCode responseCode = ResponseCode::Success;
    Decimal balanceBefore;
    Decimal balanceAfter;

    // Audit data (TLR-AUDIT-DATA group)
    std::string eventType;
    AuditSeverity severity = AuditSeverity::Info;
    std::string message;
};

/**
 * @struct TransactionLogResponse
 * @brief Translates COBOL 01 TRAN-LOG-RESPONSE in LINKAGE SECTION
 */
struct TransactionLogResponse {
    ResponseCode resultCode = ResponseCode::Success;
    std::string resultMessage;
    TransactionId generatedId;
    std::string timestamp;

    bool isSuccess() const {
        return resultCode == ResponseCode::Success;
    }
};

/**
 * @class TransactionLogger
 * @brief Transaction logging service - translates COBOL TRAN-LOG.cbl
 *
 * Translates COBOL PROCEDURE DIVISION paragraphs:
 *   - 0000-MAIN           -> process()
 *   - 0100-GET-TIMESTAMP  -> getTimestamp()
 *   - 1000-LOG-TRANSACTION -> logTransaction()
 *   - 2000-LOG-AUDIT      -> logAudit()
 *   - 3000-GENERATE-TRAN-ID -> generateTransactionId()
 *   - 4000-QUERY-TRANSACTION -> queryTransaction()
 */
class TransactionLogger {
public:
    /**
     * @brief Constructor with data store reference
     */
    explicit TransactionLogger(DataStore& dataStore,
                               const std::string& auditFilePath = "audit.log")
        : dataStore_(dataStore)
        , auditFilePath_(auditFilePath) {}

    /**
     * @brief Main entry point - translates COBOL 0000-MAIN
     */
    TransactionLogResponse process(const TransactionLogRequest& request) {
        TransactionLogResponse response;

        // 0100-GET-TIMESTAMP
        response.timestamp = getTimestamp();

        switch (request.operation) {
            case TransactionLogRequest::Operation::LogTransaction:
                return logTransaction(request, response);
            case TransactionLogRequest::Operation::LogAudit:
                return logAudit(request, response);
            case TransactionLogRequest::Operation::GenerateId:
                return generateTransactionId(response);
            case TransactionLogRequest::Operation::QueryTransaction:
                return queryTransaction(request, response);
            default:
                response.resultCode = ResponseCode::SystemError;
                response.resultMessage = "INVALID OPERATION CODE";
                return response;
        }
    }

    /**
     * @brief Convenience method to log a transaction
     */
    TransactionLogResponse log(const Transaction& transaction) {
        TransactionLogRequest request;
        request.operation = TransactionLogRequest::Operation::LogTransaction;
        request.transactionId = transaction.getId();
        request.transactionType = transaction.getType();
        request.account = transaction.getAccount();
        request.amount = transaction.getAmount();
        request.targetAccount = transaction.getTargetAccount();
        request.atmId = transaction.getAtmInfo().id;
        request.atmLocation = transaction.getAtmInfo().location;
        request.cardNumber = transaction.getCardNumber();
        request.status = transaction.getStatus();
        request.responseCode = transaction.getResponseCode();
        request.balanceBefore = transaction.getBalanceBefore();
        request.balanceAfter = transaction.getBalanceAfter();

        return process(request);
    }

    /**
     * @brief Generate a new transaction ID
     *
     * Translates COBOL 3000-GENERATE-TRAN-ID paragraph
     */
    TransactionId generateId() {
        TransactionLogResponse response;
        generateTransactionId(response);
        return response.generatedId;
    }

private:
    DataStore& dataStore_;
    std::string auditFilePath_;
    std::atomic<uint32_t> sequenceNum_{0};  // WS-SEQUENCE-NUM
    static constexpr int MAX_RETRIES = 3;    // WS-MAX-RETRIES

    /**
     * @brief Get current timestamp string
     *
     * Translates COBOL 0100-GET-TIMESTAMP paragraph
     *
     * Format: YYYY-MM-DD HH:MM:SS.000000
     */
    std::string getTimestamp() {
        Date date = getCurrentDate();
        Time time = getCurrentTime();

        // COBOL: STRING WS-CURRENT-DATE(1:4) '-' ...
        std::ostringstream oss;
        oss << std::setfill('0')
            << std::setw(4) << (date / 10000) << "-"
            << std::setw(2) << ((date / 100) % 100) << "-"
            << std::setw(2) << (date % 100) << " "
            << std::setw(2) << (time / 10000) << ":"
            << std::setw(2) << ((time / 100) % 100) << ":"
            << std::setw(2) << (time % 100) << ".000000";

        return oss.str();
    }

    /**
     * @brief Log a transaction
     *
     * Translates COBOL 1000-LOG-TRANSACTION paragraph
     */
    TransactionLogResponse logTransaction(const TransactionLogRequest& request,
                                          TransactionLogResponse& response) {
        TransactionId transactionId = request.transactionId;

        // If no ID provided, generate one
        // COBOL: IF TLR-TRAN-ID = SPACES OR TLR-TRAN-ID = LOW-VALUES
        if (transactionId.empty()) {
            generateTransactionId(response);
            transactionId = response.generatedId;
        }

        // Build transaction record
        // COBOL: PERFORM 1100-BUILD-TRAN-RECORD
        Transaction transaction(transactionId,
                               request.transactionType,
                               request.account,
                               request.amount);
        transaction.setTargetAccount(request.targetAccount);
        transaction.setAtmInfo({request.atmId, request.atmLocation});
        transaction.setCardNumber(request.cardNumber);
        transaction.setStatus(request.status);
        transaction.setResponseCode(request.responseCode);
        transaction.setBalanceBefore(request.balanceBefore);
        transaction.setBalanceAfter(request.balanceAfter);

        // Write transaction with retry for duplicate key
        // COBOL: PERFORM 1200-WRITE-TRAN-RECORD
        int retryCount = 0;
        while (retryCount < MAX_RETRIES) {
            FileStatus status = dataStore_.transactions().insert(transaction);

            if (status == FileStatus::Ok) {
                response.resultCode = ResponseCode::Success;
                response.resultMessage = "TRANSACTION LOGGED SUCCESSFULLY";
                response.generatedId = transactionId;

                // Also log to audit trail
                // COBOL: PERFORM 2000-LOG-AUDIT
                TransactionLogRequest auditRequest;
                auditRequest.operation = TransactionLogRequest::Operation::LogAudit;
                auditRequest.transactionId = transactionId;
                auditRequest.eventType = "TRAN_LOG";
                auditRequest.severity = AuditSeverity::Info;
                auditRequest.message = "Transaction " +
                                      transactionTypeToString(request.transactionType) +
                                      " for amount " + request.amount.toString() +
                                      " - Status: " +
                                      transactionStatusToString(request.status);
                auditRequest.atmId = request.atmId;
                auditRequest.account = request.account;

                TransactionLogResponse auditResponse;
                logAudit(auditRequest, auditResponse);

                return response;
            } else if (status == FileStatus::DuplicateKey) {
                // Generate new ID and retry
                retryCount++;
                if (retryCount < MAX_RETRIES) {
                    generateTransactionId(response);
                    transactionId = response.generatedId;
                    transaction.setId(transactionId);
                }
            } else {
                response.resultCode = ResponseCode::SystemError;
                response.resultMessage = "WRITE ERROR";
                return response;
            }
        }

        response.resultCode = ResponseCode::DuplicateTransaction;
        response.resultMessage = "DUPLICATE TRANSACTION ID";
        return response;
    }

    /**
     * @brief Log an audit record
     *
     * Translates COBOL 2000-LOG-AUDIT paragraph
     */
    TransactionLogResponse logAudit(const TransactionLogRequest& request,
                                    TransactionLogResponse& response) {
        // Open audit file in append mode
        // COBOL: OPEN EXTEND AUDIT-FILE
        std::ofstream auditFile(auditFilePath_, std::ios::app);

        if (!auditFile.is_open()) {
            // Audit logging failure should not fail the transaction
            // COBOL: Just set a warning
            response.resultCode = ResponseCode::Success;
            response.resultMessage = "TRANSACTION OK - AUDIT LOG WARNING";
            return response;
        }

        // Build audit record
        // COBOL: INITIALIZE AUDIT-RECORD, MOVE fields...
        std::string timestamp = getTimestamp();
        char severityChar = static_cast<char>(request.severity);

        // Write audit record
        // Format: TIMESTAMP|TRAN_ID|EVENT|SEV|ATM|ACCOUNT|MESSAGE
        auditFile << timestamp << "|"
                  << request.transactionId << "|"
                  << request.eventType << "|"
                  << severityChar << "|"
                  << request.atmId << "|"
                  << request.account << "|"
                  << request.message << "\n";

        auditFile.close();

        if (response.resultCode == ResponseCode::Success ||
            static_cast<int>(response.resultCode) == 0) {
            response.resultCode = ResponseCode::Success;
            response.resultMessage = "AUDIT RECORD LOGGED";
        }

        return response;
    }

    /**
     * @brief Generate a unique transaction ID
     *
     * Translates COBOL 3000-GENERATE-TRAN-ID paragraph
     *
     * Format: YYYYMMDD-HHMMSS-NNNNNN
     */
    TransactionLogResponse& generateTransactionId(TransactionLogResponse& response) {
        Date date = getCurrentDate();
        Time time = getCurrentTime();

        // Increment sequence number
        // COBOL: ADD 1 TO WS-SEQUENCE-NUM
        //        IF WS-SEQUENCE-NUM > 999999 MOVE 1 TO WS-SEQUENCE-NUM
        uint32_t seq = ++sequenceNum_;
        if (seq > 999999) {
            sequenceNum_ = 1;
            seq = 1;
        }

        // Build ID string
        // COBOL: STRING WS-CURRENT-DATE '-' WS-CURRENT-TIME '-' INTO TLS-GENERATED-ID
        std::ostringstream oss;
        oss << date << "-"
            << std::setfill('0') << std::setw(6) << time << "-"
            << std::setw(6) << seq;

        response.generatedId = oss.str();
        response.resultCode = ResponseCode::Success;

        return response;
    }

    /**
     * @brief Query a transaction by ID
     *
     * Translates COBOL 4000-QUERY-TRANSACTION paragraph
     */
    TransactionLogResponse queryTransaction(const TransactionLogRequest& request,
                                            TransactionLogResponse& response) {
        auto transactionOpt = dataStore_.transactions().getById(request.transactionId);

        if (transactionOpt) {
            response.resultCode = ResponseCode::Success;
            response.resultMessage = "TRANSACTION FOUND";
            response.generatedId = transactionOpt->getId();
            response.timestamp = transactionOpt->getDateTime().toString();
        } else {
            response.resultCode = ResponseCode::TransactionNotFound;
            response.resultMessage = "TRANSACTION NOT FOUND";
        }

        return response;
    }
};

} // namespace atm

#endif // ATM_TRANSACTION_LOGGER_HPP
