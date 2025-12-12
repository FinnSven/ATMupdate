# COBOL to C++ Translation Guide

## Overview

This document describes the translation patterns used to convert the COBOL ATM banking system to C++. It serves as a reference for understanding the mapping between COBOL constructs and their C++ equivalents.

## File Mapping

| COBOL File | C++ File | Description |
|------------|----------|-------------|
| `ACCT-REC.cpy` | `Account.hpp` | Account data structure |
| `CARD-REC.cpy` | `Card.hpp` | Card data structure |
| `TRAN-REC.cpy` | `Transaction.hpp` | Transaction data structure |
| `ATM-MSG.cpy` | `Types.hpp` | Response codes and enums |
| `ATM-MAIN.cbl` | `ATMController.hpp` | Main controller |
| `PIN-VAL.cbl` | `PinValidator.hpp` | PIN validation service |
| `CASH-WDR.cbl` | `WithdrawalService.hpp` | Withdrawal processing |
| `TRAN-LOG.cbl` | `TransactionLogger.hpp` | Transaction logging |
| `ACCT-INQ.cbl` | `DataStore.hpp` | Account inquiry (data access) |
| - | `Decimal.hpp` | Monetary value type |

## Data Type Translations

### Numeric Types

| COBOL PIC Clause | C++ Type | Notes |
|------------------|----------|-------|
| `PIC 9(n)` | `uint32_t` / `uint64_t` | Unsigned integer |
| `PIC S9(n)` | `int32_t` / `int64_t` | Signed integer |
| `PIC S9(13)V99 COMP-3` | `Decimal` | Custom class for money |
| `PIC 9(08)` (date) | `uint32_t` | YYYYMMDD format |
| `PIC 9(06)` (time) | `uint32_t` | HHMMSS format |

### COMP-3 (Packed Decimal) Translation

**COBOL:**
```cobol
05  ACCT-CURRENT-BAL  PIC S9(13)V99 COMP-3.
```

**C++ (Decimal class):**
```cpp
class Decimal {
    int64_t cents_;  // Store as integer cents
public:
    Decimal(int64_t dollars, int cents);
    Decimal operator+(const Decimal& other) const;
    // ... arithmetic operators
    std::string toFormattedString() const;
};
```

**Why not `double`?**
- Floating point cannot exactly represent 0.10
- Causes rounding errors in financial calculations
- `Decimal` stores cents as integer (like COMP-3 stores BCD)

### String Types

| COBOL PIC Clause | C++ Type |
|------------------|----------|
| `PIC X(n)` | `std::string` |
| `PIC A(n)` | `std::string` |

### Level 88 Conditions

**COBOL:**
```cobol
05  ACCT-STATUS           PIC X(01).
    88  ACCT-ACTIVE       VALUE 'A'.
    88  ACCT-FROZEN       VALUE 'F'.
    88  ACCT-CLOSED       VALUE 'C'.
```

**C++ (enum class):**
```cpp
enum class AccountStatus {
    Active = 'A',
    Frozen = 'F',
    Closed = 'C'
};

// Usage:
if (status == AccountStatus::Active) { ... }
```

## Structure Translations

### Record Groups

**COBOL:**
```cobol
01  ACCOUNT-RECORD.
    05  ACCT-NUMBER           PIC X(16).
    05  ACCT-HOLDER-INFO.
        10  ACCT-HOLDER-NAME  PIC X(40).
        10  ACCT-HOLDER-ID    PIC X(12).
    05  ACCT-BALANCES.
        10  ACCT-CURRENT-BAL  PIC S9(13)V99 COMP-3.
        10  ACCT-AVAILABLE-BAL PIC S9(13)V99 COMP-3.
```

**C++ (nested structs):**
```cpp
struct AccountHolderInfo {
    std::string name;
    std::string id;
};

struct AccountBalances {
    Decimal currentBalance;
    Decimal availableBalance;
};

class Account {
    std::string number_;
    AccountHolderInfo holderInfo_;
    AccountBalances balances_;
};
```

### Copybooks → Headers

**COBOL copybook usage:**
```cobol
FD  ACCOUNT-FILE.
    COPY ACCT-REC.
```

**C++ equivalent:**
```cpp
#include "Account.hpp"
```

## Control Flow Translations

### PERFORM → Function Call

**COBOL:**
```cobol
PERFORM 2100-READ-CARD.
PERFORM 3000-BALANCE-INQUIRY.
```

**C++:**
```cpp
readCard();
balanceInquiry();
```

### PERFORM UNTIL → while loop

**COBOL:**
```cobol
PERFORM 2300-PROCESS-TRANSACTIONS
    UNTIL SESSION-ENDED.
```

**C++:**
```cpp
while (session_.isActive) {
    processTransactions();
}
```

### PERFORM VARYING → for loop

**COBOL:**
```cobol
PERFORM VARYING WS-INDEX FROM 1 BY 1
    UNTIL WS-INDEX > 10
    ...
END-PERFORM.
```

**C++:**
```cpp
for (int i = 1; i <= 10; i++) {
    ...
}
```

### EVALUATE → switch

**COBOL:**
```cobol
EVALUATE TRUE
    WHEN OPT-BALANCE-INQUIRY
        PERFORM 3000-BALANCE-INQUIRY
    WHEN OPT-WITHDRAWAL
        PERFORM 4000-CASH-WITHDRAWAL
    WHEN OPT-EXIT
        SET SESSION-ENDED TO TRUE
    WHEN OTHER
        DISPLAY 'INVALID OPTION'
END-EVALUATE.
```

**C++:**
```cpp
switch (static_cast<MenuOption>(option)) {
    case MenuOption::BalanceInquiry:
        balanceInquiry();
        break;
    case MenuOption::Withdrawal:
        cashWithdrawal();
        break;
    case MenuOption::Exit:
        session_.isActive = false;
        break;
    default:
        std::cout << "INVALID OPTION\n";
}
```

### IF with Level 88 → if with enum/method

**COBOL:**
```cobol
IF ACCT-ACTIVE
    PERFORM PROCESS-TRANSACTION
END-IF.
```

**C++:**
```cpp
if (account.isActive()) {
    processTransaction();
}
```

## File I/O Translations

### File Declarations

**COBOL:**
```cobol
SELECT ACCOUNT-FILE
    ASSIGN TO ACCTFILE
    ORGANIZATION IS INDEXED
    ACCESS MODE IS DYNAMIC
    RECORD KEY IS ACCT-NUMBER
    FILE STATUS IS WS-FILE-STATUS.
```

**C++ (DataStore class):**
```cpp
class AccountStore {
    std::map<AccountNumber, Account> accounts_;
    FileStatus lastStatus_;
public:
    std::optional<Account> get(const AccountNumber& num);
    FileStatus insert(const Account& account);
    FileStatus update(const Account& account);
};
```

### READ Operations

**COBOL:**
```cobol
MOVE WS-ACCT-NUM TO ACCT-NUMBER
READ ACCOUNT-FILE
    INVALID KEY
        MOVE RESP-NOT-FOUND TO WS-RESPONSE
    NOT INVALID KEY
        PERFORM PROCESS-ACCOUNT
END-READ.
```

**C++:**
```cpp
auto accountOpt = dataStore_.accounts().get(accountNumber);
if (!accountOpt) {
    response.code = ResponseCode::NotFound;
} else {
    processAccount(*accountOpt);
}
```

### REWRITE Operations

**COBOL:**
```cobol
SUBTRACT WS-AMOUNT FROM ACCT-CURRENT-BAL
REWRITE ACCOUNT-RECORD
IF NOT WS-FILE-OK
    MOVE RESP-DB-ERROR TO WS-RESPONSE
END-IF.
```

**C++:**
```cpp
account.debit(amount);
FileStatus status = dataStore_.accounts().update(account);
if (status != FileStatus::Ok) {
    response.code = ResponseCode::DatabaseError;
}
```

## CALL Statement Translation

### Subprogram Call

**COBOL:**
```cobol
CALL 'PIN-VAL' USING PIN-VALIDATE-REQUEST
                     PIN-VALIDATE-RESPONSE.
```

**C++ (Class method):**
```cpp
PinValidateRequest request;
request.pinEntered = pin;
request.storedHash = account.getPinData().hash;

PinValidateResponse response = pinValidator_.process(request);
```

### Linkage Section → Parameters/Return Types

**COBOL:**
```cobol
LINKAGE SECTION.
01  PIN-VALIDATE-REQUEST.
    05  PVR-PIN-ENTERED      PIC X(06).
    05  PVR-STORED-HASH      PIC X(64).

01  PIN-VALIDATE-RESPONSE.
    05  PVS-RESULT-CODE      PIC X(04).
    05  PVS-RESULT-MESSAGE   PIC X(40).

PROCEDURE DIVISION USING PIN-VALIDATE-REQUEST
                         PIN-VALIDATE-RESPONSE.
```

**C++:**
```cpp
struct PinValidateRequest {
    std::string pinEntered;
    std::string storedHash;
};

struct PinValidateResponse {
    ResponseCode resultCode;
    std::string resultMessage;
};

class PinValidator {
public:
    PinValidateResponse process(const PinValidateRequest& request);
};
```

## String Operations

### STRING Statement

**COBOL:**
```cobol
STRING WS-ATM-ID DELIMITED SIZE
       WS-CURRENT-DATE DELIMITED SIZE
       WS-CURRENT-TIME DELIMITED SIZE
    INTO WS-TRANSACTION-ID
END-STRING.
```

**C++:**
```cpp
std::ostringstream oss;
oss << atmId << currentDate << currentTime;
transactionId = oss.str();
```

### INSPECT TALLYING

**COBOL:**
```cobol
INSPECT PVR-PIN-ENTERED TALLYING WS-COUNT
    FOR ALL '0' '1' '2' '3' '4' '5' '6' '7' '8' '9'.
```

**C++:**
```cpp
int count = std::count_if(pin.begin(), pin.end(), ::isdigit);
```

## Date/Time Operations

### ACCEPT FROM DATE

**COBOL:**
```cobol
ACCEPT WS-CURRENT-DATE FROM DATE YYYYMMDD.
ACCEPT WS-CURRENT-TIME FROM TIME.
```

**C++:**
```cpp
Date getCurrentDate() {
    auto now = std::chrono::system_clock::now();
    auto time_t_now = std::chrono::system_clock::to_time_t(now);
    auto* tm = std::localtime(&time_t_now);

    return (tm->tm_year + 1900) * 10000 +
           (tm->tm_mon + 1) * 100 +
           tm->tm_mday;
}
```

## Working Storage → Member Variables

**COBOL:**
```cobol
WORKING-STORAGE SECTION.
01  WS-WORK-FIELDS.
    05  WS-CURRENT-DATE        PIC 9(08).
    05  WS-RESPONSE-CODE       PIC X(04).
    05  WS-RETRY-COUNT         PIC 9(01) VALUE 0.
    05  WS-MAX-RETRIES         PIC 9(01) VALUE 3.
```

**C++:**
```cpp
class ATMController {
private:
    Date currentDate_ = 0;
    ResponseCode responseCode_ = ResponseCode::Success;
    int retryCount_ = 0;
    static constexpr int MAX_RETRIES = 3;
};
```

## Display Statements

### DISPLAY

**COBOL:**
```cobol
DISPLAY '=========================================='
DISPLAY '     WELCOME TO FIRST NATIONAL BANK      '
DISPLAY '=========================================='
DISPLAY 'CURRENT BALANCE: ' WS-DISP-BALANCE.
```

**C++:**
```cpp
std::cout << "==========================================\n";
std::cout << "     WELCOME TO FIRST NATIONAL BANK      \n";
std::cout << "==========================================\n";
std::cout << "CURRENT BALANCE: " << balance.toFormattedString() << "\n";
```

### ACCEPT

**COBOL:**
```cobol
DISPLAY 'ENTER CARD NUMBER: '
ACCEPT WS-INPUT-CARD-NUM.
```

**C++:**
```cpp
std::cout << "ENTER CARD NUMBER: ";
std::string cardNum;
std::cin >> cardNum;
```

## Error Handling

### File Status Checking

**COBOL:**
```cobol
OPEN I-O ACCOUNT-FILE
IF NOT WS-FILE-OK
    MOVE RESP-SYSTEM-ERROR TO WS-RESPONSE-CODE
    PERFORM 9500-FATAL-ERROR
END-IF.
```

**C++:**
```cpp
try {
    // Operations...
} catch (const std::exception& e) {
    response.code = ResponseCode::SystemError;
    handleFatalError(e.what());
}
```

## Architecture Comparison

### COBOL Structure

```
ATM-MAIN.cbl (Main Program)
    │
    ├── CALL 'PIN-VAL' (Subprogram)
    ├── CALL 'ACCT-INQ' (Subprogram)
    ├── CALL 'CASH-WDR' (Subprogram)
    └── CALL 'TRAN-LOG' (Subprogram)
```

### C++ Structure

```
ATMController (Main Class)
    │
    ├── PinValidator (Service Class)
    ├── DataStore (Data Access)
    │   ├── AccountStore
    │   ├── CardStore
    │   └── TransactionStore
    ├── WithdrawalService (Service Class)
    └── TransactionLogger (Service Class)
```

## Key Differences Summary

| Aspect | COBOL | C++ |
|--------|-------|-----|
| Program Structure | Divisions, Sections, Paragraphs | Classes, Methods |
| Data | Record layouts with PIC clauses | Classes/Structs with types |
| Decimal | COMP-3 packed decimal | Custom Decimal class |
| Conditions | Level 88 | Enum classes |
| Flow Control | PERFORM, EVALUATE | Functions, switch |
| File I/O | SELECT, READ, WRITE | STL containers or DB |
| Subprograms | CALL with USING | Object methods |
| Memory | Static allocation | Dynamic with RAII |

## Testing the Translation

### Build
```bash
cd cpp
g++ -std=c++17 -Wall -Wextra -I include -o atm_system src/main.cpp
```

### Run
```bash
./atm_system
```

### Test Cards
| Card Number | PIN | Account | Status |
|-------------|-----|---------|--------|
| 4111111111111111 | 1234 | 1234567890123456 | Active |
| 4222222222222222 | 2345 | 2345678901234567 | Active |
| 4333333333333333 | 3456 | 3456789012345678 | Blocked |
| 4444444444444444 | 4567 | 4567890123456789 | Active |

## Conclusion

This translation demonstrates how COBOL's procedural, record-oriented paradigm maps to C++'s object-oriented approach. Key principles:

1. **COMP-3 → Decimal class**: Never use floating-point for money
2. **Level 88 → Enums**: Type-safe condition codes
3. **Copybooks → Headers**: Shared data structures
4. **CALL → Method calls**: Subprogram invocation
5. **File I/O → Data access layer**: Abstract storage mechanism
6. **Paragraphs → Methods**: Procedural organization

The C++ version maintains the same business logic while gaining modern language features like type safety, exception handling, and object encapsulation.
