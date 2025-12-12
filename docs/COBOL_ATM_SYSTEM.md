# COBOL ATM Banking System Documentation

## System Overview

This COBOL-based ATM (Automatic Teller Machine) banking system represents a typical mainframe banking application from the 2000s era. It was designed to run on IBM mainframes and handle core ATM operations for a retail bank.

## Architecture

```
┌─────────────────────────────────────────────────────────────┐
│                      ATM TERMINAL                           │
│                    (Hardware Interface)                     │
└─────────────────────────────┬───────────────────────────────┘
                              │
┌─────────────────────────────┴───────────────────────────────┐
│                       ATM-MAIN.cbl                          │
│                  (Main Controller Program)                  │
│                                                             │
│  ┌──────────┐  ┌──────────┐  ┌──────────┐  ┌──────────┐   │
│  │ PIN-VAL  │  │ ACCT-INQ │  │ CASH-WDR │  │ TRAN-LOG │   │
│  │  (.cbl)  │  │  (.cbl)  │  │  (.cbl)  │  │  (.cbl)  │   │
│  └──────────┘  └──────────┘  └──────────┘  └──────────┘   │
└─────────────────────────────┬───────────────────────────────┘
                              │
┌─────────────────────────────┴───────────────────────────────┐
│                      FILE SYSTEM                            │
│  ┌───────────┐  ┌───────────┐  ┌───────────┐              │
│  │  CARDFILE │  │  ACCTFILE │  │  TRANFILE │              │
│  │ (Indexed) │  │ (Indexed) │  │(Sequential)│              │
│  └───────────┘  └───────────┘  └───────────┘              │
└─────────────────────────────────────────────────────────────┘
```

## Program Inventory

### Main Program

| Program | File | Description | LOC |
|---------|------|-------------|-----|
| ATM-MAIN | ATM-MAIN.cbl | Main transaction controller | ~700 |

### Subprograms

| Program | File | Description | LOC |
|---------|------|-------------|-----|
| PIN-VAL | PIN-VAL.cbl | PIN validation and hashing | ~250 |
| ACCT-INQ | ACCT-INQ.cbl | Account balance/details inquiry | ~300 |
| CASH-WDR | CASH-WDR.cbl | Cash withdrawal processing | ~350 |
| TRAN-LOG | TRAN-LOG.cbl | Transaction logging and audit | ~350 |

### Copybooks (Data Structures)

| Copybook | File | Purpose |
|----------|------|---------|
| ACCT-REC | ACCT-REC.cpy | Account master record layout |
| CARD-REC | CARD-REC.cpy | ATM card record layout |
| TRAN-REC | TRAN-REC.cpy | Transaction record layout |
| ATM-MSG | ATM-MSG.cpy | Response codes and messages |

## Data Structures

### Account Record (ACCT-REC)

```cobol
01  ACCOUNT-RECORD.
    05  ACCT-NUMBER                 PIC X(16).      * Account number
    05  ACCT-TYPE                   PIC X(02).      * CH/SV/MM
    05  ACCT-STATUS                 PIC X(01).      * A/F/C
    05  ACCT-HOLDER-INFO.
        10  ACCT-HOLDER-NAME        PIC X(40).
        10  ACCT-HOLDER-ID          PIC X(12).
    05  ACCT-BALANCES.
        10  ACCT-CURRENT-BAL        PIC S9(13)V99 COMP-3.  * Up to 9,999,999,999,999.99
        10  ACCT-AVAILABLE-BAL      PIC S9(13)V99 COMP-3.
        10  ACCT-HOLD-AMOUNT        PIC S9(13)V99 COMP-3.
    05  ACCT-LIMITS.
        10  ACCT-DAILY-LIMIT        PIC S9(09)V99 COMP-3.
        10  ACCT-DAILY-WITHDRAWN    PIC S9(09)V99 COMP-3.
    05  ACCT-DATES.
        10  ACCT-OPEN-DATE          PIC 9(08).
        10  ACCT-LAST-ACTIVITY      PIC 9(08).
    05  ACCT-PIN-DATA.
        10  ACCT-PIN-HASH           PIC X(64).
        10  ACCT-PIN-ATTEMPTS       PIC 9(01).
```

### Key COBOL Concepts Used

#### 1. COMP-3 (Packed Decimal)
Used for all monetary values to ensure exact decimal arithmetic:
```cobol
PIC S9(13)V99 COMP-3
```
- S = Signed
- 9(13) = 13 digits before decimal
- V = Implied decimal point
- 99 = 2 digits after decimal
- COMP-3 = Packed decimal format (2 digits per byte)

#### 2. Level 88 Condition Names
Provides readable condition testing:
```cobol
05  ACCT-STATUS                 PIC X(01).
    88  ACCT-ACTIVE             VALUE 'A'.
    88  ACCT-FROZEN             VALUE 'F'.
    88  ACCT-CLOSED             VALUE 'C'.

* Usage:
IF ACCT-ACTIVE
    PERFORM PROCESS-TRANSACTION
END-IF
```

#### 3. Indexed File Organization
Provides keyed access to records:
```cobol
SELECT ACCOUNT-FILE
    ASSIGN TO ACCTFILE
    ORGANIZATION IS INDEXED
    ACCESS MODE IS DYNAMIC
    RECORD KEY IS ACCT-NUMBER
    FILE STATUS IS WS-FILE-STATUS.
```

#### 4. CALL Statement (Subprogram Calls)
```cobol
CALL 'PIN-VAL' USING PIN-VALIDATE-REQUEST
                     PIN-VALIDATE-RESPONSE
```

## Response Codes

| Code | Meaning | Message |
|------|---------|---------|
| 0000 | Success | TRANSACTION COMPLETED SUCCESSFULLY |
| 1001 | Invalid Card | CARD NOT RECOGNIZED |
| 1002 | Card Expired | CARD HAS EXPIRED |
| 1003 | Card Blocked | CARD IS BLOCKED - CONTACT BANK |
| 2001 | Invalid PIN | INCORRECT PIN ENTERED |
| 2002 | PIN Locked | PIN LOCKED - CONTACT BANK |
| 3001 | Insufficient Funds | INSUFFICIENT FUNDS |
| 3002 | Exceeds Limit | AMOUNT EXCEEDS DAILY LIMIT |
| 3003 | Account Frozen | ACCOUNT FROZEN - CONTACT BANK |
| 3004 | Account Closed | ACCOUNT IS CLOSED |
| 3005 | Invalid Amount | INVALID AMOUNT ENTERED |
| 9001 | System Error | SYSTEM ERROR - TRY AGAIN LATER |
| 9002 | Database Error | SYSTEM ERROR - TRY AGAIN LATER |

## Transaction Flow

### 1. Cash Withdrawal

```
START
  │
  ▼
┌─────────────────┐
│  Insert Card    │
└────────┬────────┘
         │
         ▼
┌─────────────────┐     ┌─────────────────┐
│ Validate Card   │────▶│  Card Invalid   │
└────────┬────────┘ NO  │  Eject & End    │
         │              └─────────────────┘
         │ YES
         ▼
┌─────────────────┐     ┌─────────────────┐
│   Enter PIN     │────▶│  Invalid PIN    │
│ (max 3 attempts)│ NO  │ (retry or lock) │
└────────┬────────┘     └─────────────────┘
         │ YES
         ▼
┌─────────────────┐
│  Select Amount  │
└────────┬────────┘
         │
         ▼
┌─────────────────┐     ┌─────────────────┐
│ Check Balance   │────▶│  Insufficient   │
│ & Daily Limit   │ NO  │  Funds Message  │
└────────┬────────┘     └─────────────────┘
         │ YES
         ▼
┌─────────────────┐
│ Update Account  │
│ Dispense Cash   │
│ Log Transaction │
└────────┬────────┘
         │
         ▼
┌─────────────────┐
│ Print Receipt   │
│ Eject Card      │
└─────────────────┘
```

## Security Considerations

### PIN Handling
- PIN is never stored in clear text
- SHA-256 hash comparison (simulated in this version)
- Account locked after 3 failed attempts
- Card physically captured after lockout

### Daily Limits
- Per-account withdrawal limits
- Per-card transaction limits
- Limits reset at midnight

### Audit Trail
- All transactions logged with timestamps
- Separate audit file for compliance
- Transaction IDs generated for tracking

## File Layouts

### Physical File Assignments

| Logical Name | Physical Name | Organization |
|--------------|---------------|--------------|
| CARDFILE | Cards.dat | VSAM KSDS |
| ACCTFILE | Accounts.dat | VSAM KSDS |
| TRANFILE | Transactions.dat | VSAM ESDS |
| AUDITLOG | Audit.log | Sequential |

## JCL for Batch Processing

```jcl
//ATMBATCH JOB (ACCT),'ATM BATCH',CLASS=A
//STEP01   EXEC PGM=ATM-MAIN
//CARDFILE DD DSN=PROD.ATM.CARDS,DISP=SHR
//ACCTFILE DD DSN=PROD.ATM.ACCOUNTS,DISP=OLD
//TRANFILE DD DSN=PROD.ATM.TRANS,DISP=MOD
//AUDITLOG DD DSN=PROD.ATM.AUDIT,DISP=MOD
//SYSOUT   DD SYSOUT=*
//SYSPRINT DD SYSOUT=*
```

## Compilation

### IBM Enterprise COBOL

```
PROCESS RENT,APOST,TRUNC(OPT)
```

Key compiler options:
- RENT: Reentrant code for CICS
- APOST: Use apostrophes for literals
- TRUNC(OPT): Optimal truncation for performance

## Testing

### Test Account Data

| Card Number | Account | Balance | Status | PIN |
|-------------|---------|---------|--------|-----|
| 4111111111111111 | 1234567890123456 | 2,500.00 | Active | 1234 |
| 4222222222222222 | 2345678901234567 | 15,000.00 | Active | 2345 |
| 4333333333333333 | 3456789012345678 | 500.00 | Frozen | 3456 |
| 4444444444444444 | 4567890123456789 | 50,000.00 | Active | 4567 |

## Migration Considerations for C++

### Key Translation Challenges

1. **COMP-3 to C++ decimal types**
   - Use `boost::multiprecision` or custom decimal class
   - Avoid `double` for monetary values

2. **File handling**
   - Indexed files → SQLite or custom B-tree
   - VSAM → Modern database or file abstraction

3. **PERFORM VARYING → for loops**
   ```cobol
   PERFORM VARYING I FROM 1 BY 1 UNTIL I > 10
   ```
   becomes
   ```cpp
   for (int i = 1; i <= 10; i++)
   ```

4. **Level 88 conditions → enums or constants**
   ```cpp
   enum class AccountStatus { Active = 'A', Frozen = 'F', Closed = 'C' };
   ```

5. **CALL statements → function calls or classes**
   ```cpp
   PinValidator validator;
   PinValidateResponse response = validator.validate(request);
   ```

## Version History

| Version | Date | Author | Changes |
|---------|------|--------|---------|
| 1.0 | 2008-03-15 | ATM Team | Initial release |
| 1.1 | 2008-06-20 | ATM Team | Added transfer functionality |
| 1.2 | 2008-09-10 | ATM Team | Enhanced error handling |
| 2.0 | 2025-xx-xx | Migration | C++ translation |
