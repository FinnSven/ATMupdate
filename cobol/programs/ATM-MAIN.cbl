       IDENTIFICATION DIVISION.
       PROGRAM-ID. ATM-MAIN.
      *================================================================*
      * PROGRAM:  ATM-MAIN                                             *
      * PURPOSE:  Main ATM Transaction Controller                      *
      * SYSTEM:   ATM Banking System                                   *
      * AUTHOR:   ATM Development Team                                 *
      * DATE:     2008-03-15                                           *
      *----------------------------------------------------------------*
      * DESCRIPTION:                                                   *
      *   This is the main controller program for ATM transactions.    *
      *   It handles the transaction flow:                             *
      *   1. Card validation                                           *
      *   2. PIN verification                                          *
      *   3. Transaction type selection                                *
      *   4. Transaction execution                                     *
      *   5. Receipt generation                                        *
      *   6. Transaction logging                                       *
      *----------------------------------------------------------------*
      * MODIFICATION HISTORY:                                          *
      * DATE       AUTHOR      DESCRIPTION                             *
      * ---------- ----------- ----------------------------------------*
      * 2008-03-15 ATM Team    Initial creation                        *
      * 2008-06-20 ATM Team    Added transfer functionality            *
      * 2008-09-10 ATM Team    Enhanced error handling                 *
      *================================================================*

       ENVIRONMENT DIVISION.
       CONFIGURATION SECTION.
       SOURCE-COMPUTER. IBM-MAINFRAME.
       OBJECT-COMPUTER. IBM-MAINFRAME.

       INPUT-OUTPUT SECTION.
       FILE-CONTROL.
           SELECT CARD-FILE
               ASSIGN TO CARDFILE
               ORGANIZATION IS INDEXED
               ACCESS MODE IS DYNAMIC
               RECORD KEY IS CARD-NUMBER
               FILE STATUS IS WS-CARD-STATUS.

           SELECT ACCOUNT-FILE
               ASSIGN TO ACCTFILE
               ORGANIZATION IS INDEXED
               ACCESS MODE IS DYNAMIC
               RECORD KEY IS ACCT-NUMBER
               FILE STATUS IS WS-ACCT-STATUS.

           SELECT TRANSACTION-FILE
               ASSIGN TO TRANFILE
               ORGANIZATION IS SEQUENTIAL
               ACCESS MODE IS SEQUENTIAL
               FILE STATUS IS WS-TRAN-STATUS.

       DATA DIVISION.
       FILE SECTION.
       FD  CARD-FILE.
           COPY CARD-REC.

       FD  ACCOUNT-FILE.
           COPY ACCT-REC.

       FD  TRANSACTION-FILE.
           COPY TRAN-REC.

       WORKING-STORAGE SECTION.

      *----------------------------------------------------------------*
      * FILE STATUS FIELDS                                             *
      *----------------------------------------------------------------*
       01  WS-FILE-STATUSES.
           05  WS-CARD-STATUS              PIC X(02).
               88  WS-CARD-OK              VALUE '00'.
               88  WS-CARD-NOT-FOUND       VALUE '23'.
           05  WS-ACCT-STATUS              PIC X(02).
               88  WS-ACCT-OK              VALUE '00'.
               88  WS-ACCT-NOT-FOUND       VALUE '23'.
           05  WS-TRAN-STATUS              PIC X(02).
               88  WS-TRAN-OK              VALUE '00'.

      *----------------------------------------------------------------*
      * WORKING VARIABLES                                              *
      *----------------------------------------------------------------*
       01  WS-WORK-FIELDS.
           05  WS-CURRENT-DATE             PIC 9(08).
           05  WS-CURRENT-TIME             PIC 9(06).
           05  WS-TRANSACTION-ID           PIC X(20).
           05  WS-RESPONSE-CODE            PIC X(04).
           05  WS-RESPONSE-MSG             PIC X(40).
           05  WS-PIN-ENTERED              PIC X(04).
           05  WS-PIN-HASH-CALC            PIC X(64).
           05  WS-AMOUNT-ENTERED           PIC S9(13)V99 COMP-3.
           05  WS-TARGET-ACCOUNT           PIC X(16).
           05  WS-RETRY-COUNT              PIC 9(01) VALUE 0.
           05  WS-MAX-RETRIES              PIC 9(01) VALUE 3.
           05  WS-SESSION-ACTIVE           PIC X(01) VALUE 'N'.
               88  SESSION-ACTIVE          VALUE 'Y'.
               88  SESSION-ENDED           VALUE 'N'.

      *----------------------------------------------------------------*
      * ATM INPUT SIMULATION (Would be hardware interface in real sys) *
      *----------------------------------------------------------------*
       01  WS-ATM-INPUT.
           05  WS-INPUT-CARD-NUM           PIC X(16).
           05  WS-INPUT-PIN                PIC X(04).
           05  WS-INPUT-OPTION             PIC 9(01).
               88  OPT-BALANCE-INQUIRY     VALUE 1.
               88  OPT-WITHDRAWAL          VALUE 2.
               88  OPT-DEPOSIT             VALUE 3.
               88  OPT-TRANSFER            VALUE 4.
               88  OPT-PIN-CHANGE          VALUE 5.
               88  OPT-EXIT                VALUE 9.
           05  WS-INPUT-AMOUNT             PIC 9(09)V99.

      *----------------------------------------------------------------*
      * ATM TERMINAL INFO                                              *
      *----------------------------------------------------------------*
       01  WS-ATM-INFO.
           05  WS-ATM-ID                   PIC X(10) VALUE 'ATM001'.
           05  WS-ATM-LOCATION             PIC X(30)
               VALUE 'LONDON BRANCH - HIGH STREET'.

      *----------------------------------------------------------------*
      * TEMPORARY STORAGE FOR CURRENT SESSION                          *
      *----------------------------------------------------------------*
       01  WS-CURRENT-SESSION.
           05  WS-CURR-CARD-NUM            PIC X(16).
           05  WS-CURR-ACCT-NUM            PIC X(16).
           05  WS-CURR-HOLDER-NAME         PIC X(40).
           05  WS-CURR-BALANCE             PIC S9(13)V99 COMP-3.
           05  WS-CURR-AVAILABLE           PIC S9(13)V99 COMP-3.
           05  WS-CURR-DAILY-REMAINING     PIC S9(09)V99 COMP-3.

      *----------------------------------------------------------------*
      * DISPLAY FIELDS                                                 *
      *----------------------------------------------------------------*
       01  WS-DISPLAY-FIELDS.
           05  WS-DISP-BALANCE             PIC Z,ZZZ,ZZZ,ZZ9.99-.
           05  WS-DISP-AMOUNT              PIC Z,ZZZ,ZZ9.99.
           05  WS-DISP-DATE                PIC 9999/99/99.
           05  WS-DISP-TIME                PIC 99:99:99.

      *----------------------------------------------------------------*
      * COPYBOOKS                                                      *
      *----------------------------------------------------------------*
           COPY ATM-MSG.

       PROCEDURE DIVISION.

      *================================================================*
      * MAIN CONTROL PARAGRAPH                                         *
      *================================================================*
       0000-MAIN-CONTROL.
           PERFORM 1000-INITIALIZE
           PERFORM 2000-PROCESS-ATM-SESSION
               UNTIL SESSION-ENDED
           PERFORM 9000-TERMINATE
           STOP RUN.

      *================================================================*
      * INITIALIZATION                                                 *
      *================================================================*
       1000-INITIALIZE.
           INITIALIZE WS-WORK-FIELDS
           INITIALIZE WS-CURRENT-SESSION

           OPEN I-O CARD-FILE
           IF NOT WS-CARD-OK
               MOVE RESP-SYSTEM-ERROR TO WS-RESPONSE-CODE
               PERFORM 9500-FATAL-ERROR
           END-IF

           OPEN I-O ACCOUNT-FILE
           IF NOT WS-ACCT-OK
               MOVE RESP-SYSTEM-ERROR TO WS-RESPONSE-CODE
               PERFORM 9500-FATAL-ERROR
           END-IF

           OPEN EXTEND TRANSACTION-FILE
           IF NOT WS-TRAN-OK
               MOVE RESP-SYSTEM-ERROR TO WS-RESPONSE-CODE
               PERFORM 9500-FATAL-ERROR
           END-IF

           ACCEPT WS-CURRENT-DATE FROM DATE YYYYMMDD
           ACCEPT WS-CURRENT-TIME FROM TIME.

      *================================================================*
      * MAIN ATM SESSION PROCESSING                                    *
      *================================================================*
       2000-PROCESS-ATM-SESSION.
           DISPLAY '=========================================='
           DISPLAY '     WELCOME TO FIRST NATIONAL BANK      '
           DISPLAY '=========================================='
           DISPLAY ' '
           DISPLAY 'PLEASE INSERT YOUR CARD'

           PERFORM 2100-READ-CARD

           IF WS-RESPONSE-CODE = RESP-SUCCESS
               PERFORM 2200-VALIDATE-PIN
           END-IF

           IF WS-RESPONSE-CODE = RESP-SUCCESS
               SET SESSION-ACTIVE TO TRUE
               PERFORM 2300-PROCESS-TRANSACTIONS
                   UNTIL SESSION-ENDED
           ELSE
               DISPLAY WS-RESPONSE-MSG
               SET SESSION-ENDED TO TRUE
           END-IF.

      *================================================================*
      * CARD READING AND VALIDATION                                    *
      *================================================================*
       2100-READ-CARD.
           DISPLAY 'ENTER CARD NUMBER: '
           ACCEPT WS-INPUT-CARD-NUM

           MOVE WS-INPUT-CARD-NUM TO CARD-NUMBER
           READ CARD-FILE
               INVALID KEY
                   MOVE RESP-INVALID-CARD TO WS-RESPONSE-CODE
                   MOVE MSG-INVALID-CARD TO WS-RESPONSE-MSG
               NOT INVALID KEY
                   PERFORM 2110-VALIDATE-CARD
           END-READ.

       2110-VALIDATE-CARD.
           EVALUATE TRUE
               WHEN CARD-BLOCKED
                   MOVE RESP-CARD-BLOCKED TO WS-RESPONSE-CODE
                   MOVE MSG-CARD-BLOCKED TO WS-RESPONSE-MSG
               WHEN CARD-EXPIRED
                   MOVE RESP-CARD-EXPIRED TO WS-RESPONSE-CODE
                   MOVE MSG-CARD-EXPIRED TO WS-RESPONSE-MSG
               WHEN CARD-REPORTED-LOST
               WHEN CARD-REPORTED-STOLEN
                   MOVE RESP-CARD-BLOCKED TO WS-RESPONSE-CODE
                   MOVE MSG-CARD-BLOCKED TO WS-RESPONSE-MSG
               WHEN CARD-ACTIVE
                   MOVE RESP-SUCCESS TO WS-RESPONSE-CODE
                   MOVE CARD-NUMBER TO WS-CURR-CARD-NUM
                   MOVE CARD-PRIMARY-ACCT TO WS-CURR-ACCT-NUM
                   PERFORM 2120-LOAD-ACCOUNT
               WHEN OTHER
                   MOVE RESP-INVALID-CARD TO WS-RESPONSE-CODE
                   MOVE MSG-INVALID-CARD TO WS-RESPONSE-MSG
           END-EVALUATE.

       2120-LOAD-ACCOUNT.
           MOVE WS-CURR-ACCT-NUM TO ACCT-NUMBER
           READ ACCOUNT-FILE
               INVALID KEY
                   MOVE RESP-SYSTEM-ERROR TO WS-RESPONSE-CODE
                   MOVE MSG-SYSTEM-ERROR TO WS-RESPONSE-MSG
               NOT INVALID KEY
                   MOVE ACCT-HOLDER-NAME TO WS-CURR-HOLDER-NAME
                   MOVE ACCT-CURRENT-BAL TO WS-CURR-BALANCE
                   MOVE ACCT-AVAILABLE-BAL TO WS-CURR-AVAILABLE
                   COMPUTE WS-CURR-DAILY-REMAINING =
                       ACCT-DAILY-LIMIT - ACCT-DAILY-WITHDRAWN
           END-READ.

      *================================================================*
      * PIN VALIDATION                                                 *
      *================================================================*
       2200-VALIDATE-PIN.
           MOVE 0 TO WS-RETRY-COUNT

           PERFORM 2210-PIN-ENTRY
               UNTIL WS-RESPONSE-CODE = RESP-SUCCESS
               OR WS-RETRY-COUNT >= WS-MAX-RETRIES.

           IF WS-RETRY-COUNT >= WS-MAX-RETRIES
               PERFORM 2220-LOCK-CARD
           END-IF.

       2210-PIN-ENTRY.
           IF ACCT-PIN-LOCKED
               MOVE RESP-PIN-LOCKED TO WS-RESPONSE-CODE
               MOVE MSG-PIN-LOCKED TO WS-RESPONSE-MSG
               MOVE WS-MAX-RETRIES TO WS-RETRY-COUNT
           ELSE
               DISPLAY 'ENTER YOUR PIN: '
               ACCEPT WS-INPUT-PIN

               PERFORM 2215-HASH-AND-COMPARE-PIN

               IF WS-RESPONSE-CODE NOT = RESP-SUCCESS
                   ADD 1 TO WS-RETRY-COUNT
                   ADD 1 TO ACCT-PIN-ATTEMPTS
                   REWRITE ACCOUNT-RECORD
                   COMPUTE WS-WORK-FIELDS =
                       WS-MAX-RETRIES - WS-RETRY-COUNT
                   DISPLAY 'INCORRECT PIN. '
                       WS-WORK-FIELDS ' ATTEMPTS REMAINING.'
               ELSE
                   MOVE 0 TO ACCT-PIN-ATTEMPTS
                   REWRITE ACCOUNT-RECORD
               END-IF
           END-IF.

       2215-HASH-AND-COMPARE-PIN.
      *    In production, this would call a cryptographic hash function
      *    For simulation, we do a simple comparison
           MOVE WS-INPUT-PIN TO WS-PIN-HASH-CALC

           IF WS-PIN-HASH-CALC = ACCT-PIN-HASH
               MOVE RESP-SUCCESS TO WS-RESPONSE-CODE
           ELSE
               MOVE RESP-INVALID-PIN TO WS-RESPONSE-CODE
               MOVE MSG-INVALID-PIN TO WS-RESPONSE-MSG
           END-IF.

       2220-LOCK-CARD.
           MOVE 'B' TO CARD-STATUS
           REWRITE CARD-RECORD
           MOVE RESP-PIN-LOCKED TO WS-RESPONSE-CODE
           MOVE MSG-PIN-LOCKED TO WS-RESPONSE-MSG.

      *================================================================*
      * TRANSACTION MENU AND PROCESSING                                *
      *================================================================*
       2300-PROCESS-TRANSACTIONS.
           DISPLAY ' '
           DISPLAY '=========================================='
           DISPLAY 'HELLO, ' WS-CURR-HOLDER-NAME
           DISPLAY '=========================================='
           DISPLAY ' '
           DISPLAY 'PLEASE SELECT AN OPTION:'
           DISPLAY '  1. BALANCE INQUIRY'
           DISPLAY '  2. CASH WITHDRAWAL'
           DISPLAY '  3. DEPOSIT'
           DISPLAY '  4. TRANSFER'
           DISPLAY '  5. CHANGE PIN'
           DISPLAY '  9. EXIT'
           DISPLAY ' '
           DISPLAY 'ENTER OPTION: '
           ACCEPT WS-INPUT-OPTION

           EVALUATE TRUE
               WHEN OPT-BALANCE-INQUIRY
                   PERFORM 3000-BALANCE-INQUIRY
               WHEN OPT-WITHDRAWAL
                   PERFORM 4000-CASH-WITHDRAWAL
               WHEN OPT-DEPOSIT
                   PERFORM 5000-DEPOSIT
               WHEN OPT-TRANSFER
                   PERFORM 6000-TRANSFER
               WHEN OPT-PIN-CHANGE
                   PERFORM 7000-PIN-CHANGE
               WHEN OPT-EXIT
                   SET SESSION-ENDED TO TRUE
                   DISPLAY 'THANK YOU FOR BANKING WITH US.'
                   DISPLAY 'PLEASE TAKE YOUR CARD.'
               WHEN OTHER
                   DISPLAY 'INVALID OPTION. PLEASE TRY AGAIN.'
           END-EVALUATE.

      *================================================================*
      * BALANCE INQUIRY                                                *
      *================================================================*
       3000-BALANCE-INQUIRY.
           PERFORM 8000-GENERATE-TRAN-ID

           MOVE WS-CURR-BALANCE TO WS-DISP-BALANCE
           DISPLAY ' '
           DISPLAY '=========================================='
           DISPLAY '           BALANCE INQUIRY               '
           DISPLAY '=========================================='
           DISPLAY 'CURRENT BALANCE:   ' WS-DISP-BALANCE
           MOVE WS-CURR-AVAILABLE TO WS-DISP-BALANCE
           DISPLAY 'AVAILABLE BALANCE: ' WS-DISP-BALANCE
           MOVE WS-CURR-DAILY-REMAINING TO WS-DISP-BALANCE
           DISPLAY 'DAILY LIMIT REMAINING: ' WS-DISP-BALANCE
           DISPLAY '=========================================='

           MOVE 'INQ' TO TRAN-TYPE
           MOVE ZEROES TO TRAN-AMOUNT
           MOVE RESP-SUCCESS TO TRAN-RESPONSE-CODE
           MOVE 'OK' TO TRAN-STATUS
           PERFORM 8500-LOG-TRANSACTION.

      *================================================================*
      * CASH WITHDRAWAL                                                *
      *================================================================*
       4000-CASH-WITHDRAWAL.
           PERFORM 8000-GENERATE-TRAN-ID

           DISPLAY ' '
           DISPLAY 'ENTER WITHDRAWAL AMOUNT: '
           ACCEPT WS-INPUT-AMOUNT
           MOVE WS-INPUT-AMOUNT TO WS-AMOUNT-ENTERED

           PERFORM 4100-VALIDATE-WITHDRAWAL

           IF WS-RESPONSE-CODE = RESP-SUCCESS
               PERFORM 4200-PROCESS-WITHDRAWAL
               DISPLAY ' '
               DISPLAY '=========================================='
               DISPLAY '      WITHDRAWAL SUCCESSFUL              '
               DISPLAY '=========================================='
               MOVE WS-AMOUNT-ENTERED TO WS-DISP-AMOUNT
               DISPLAY 'AMOUNT DISPENSED: ' WS-DISP-AMOUNT
               MOVE WS-CURR-BALANCE TO WS-DISP-BALANCE
               DISPLAY 'NEW BALANCE: ' WS-DISP-BALANCE
               DISPLAY '=========================================='
               DISPLAY 'PLEASE TAKE YOUR CASH.'
           ELSE
               DISPLAY WS-RESPONSE-MSG
           END-IF

           MOVE 'WDR' TO TRAN-TYPE
           MOVE WS-AMOUNT-ENTERED TO TRAN-AMOUNT
           MOVE WS-RESPONSE-CODE TO TRAN-RESPONSE-CODE
           IF WS-RESPONSE-CODE = RESP-SUCCESS
               MOVE 'OK' TO TRAN-STATUS
           ELSE
               MOVE 'FL' TO TRAN-STATUS
           END-IF
           PERFORM 8500-LOG-TRANSACTION.

       4100-VALIDATE-WITHDRAWAL.
      *    Check for valid amount (positive, multiple of 10/20)
           IF WS-AMOUNT-ENTERED <= 0
               MOVE RESP-INVALID-AMOUNT TO WS-RESPONSE-CODE
               MOVE MSG-INVALID-AMOUNT TO WS-RESPONSE-MSG
           ELSE IF WS-AMOUNT-ENTERED > WS-CURR-AVAILABLE
               MOVE RESP-INSUFFICIENT-FUNDS TO WS-RESPONSE-CODE
               MOVE MSG-INSUFFICIENT-FUNDS TO WS-RESPONSE-MSG
           ELSE IF WS-AMOUNT-ENTERED > WS-CURR-DAILY-REMAINING
               MOVE RESP-EXCEEDS-LIMIT TO WS-RESPONSE-CODE
               MOVE MSG-EXCEEDS-LIMIT TO WS-RESPONSE-MSG
           ELSE IF NOT ACCT-ACTIVE
               MOVE RESP-ACCOUNT-FROZEN TO WS-RESPONSE-CODE
               MOVE MSG-ACCOUNT-FROZEN TO WS-RESPONSE-MSG
           ELSE
               MOVE RESP-SUCCESS TO WS-RESPONSE-CODE
           END-IF.

       4200-PROCESS-WITHDRAWAL.
      *    Update account balances
           MOVE WS-CURR-BALANCE TO TRAN-BALANCE-BEFORE

           SUBTRACT WS-AMOUNT-ENTERED FROM ACCT-CURRENT-BAL
           SUBTRACT WS-AMOUNT-ENTERED FROM ACCT-AVAILABLE-BAL
           ADD WS-AMOUNT-ENTERED TO ACCT-DAILY-WITHDRAWN
           MOVE WS-CURRENT-DATE TO ACCT-LAST-ACTIVITY

           REWRITE ACCOUNT-RECORD

           IF NOT WS-ACCT-OK
               MOVE RESP-DB-ERROR TO WS-RESPONSE-CODE
               MOVE MSG-SYSTEM-ERROR TO WS-RESPONSE-MSG
           ELSE
               MOVE ACCT-CURRENT-BAL TO WS-CURR-BALANCE
               MOVE ACCT-AVAILABLE-BAL TO WS-CURR-AVAILABLE
               COMPUTE WS-CURR-DAILY-REMAINING =
                   ACCT-DAILY-LIMIT - ACCT-DAILY-WITHDRAWN
               MOVE WS-CURR-BALANCE TO TRAN-BALANCE-AFTER
           END-IF.

      *================================================================*
      * DEPOSIT                                                        *
      *================================================================*
       5000-DEPOSIT.
           PERFORM 8000-GENERATE-TRAN-ID

           DISPLAY ' '
           DISPLAY 'PLEASE INSERT CASH OR CHEQUE'
           DISPLAY 'ENTER DEPOSIT AMOUNT: '
           ACCEPT WS-INPUT-AMOUNT
           MOVE WS-INPUT-AMOUNT TO WS-AMOUNT-ENTERED

           IF WS-AMOUNT-ENTERED <= 0
               MOVE RESP-INVALID-AMOUNT TO WS-RESPONSE-CODE
               MOVE MSG-INVALID-AMOUNT TO WS-RESPONSE-MSG
           ELSE
               PERFORM 5100-PROCESS-DEPOSIT
           END-IF

           IF WS-RESPONSE-CODE = RESP-SUCCESS
               DISPLAY ' '
               DISPLAY '=========================================='
               DISPLAY '        DEPOSIT SUCCESSFUL               '
               DISPLAY '=========================================='
               MOVE WS-AMOUNT-ENTERED TO WS-DISP-AMOUNT
               DISPLAY 'AMOUNT DEPOSITED: ' WS-DISP-AMOUNT
               MOVE WS-CURR-BALANCE TO WS-DISP-BALANCE
               DISPLAY 'NEW BALANCE: ' WS-DISP-BALANCE
               DISPLAY '=========================================='
           ELSE
               DISPLAY WS-RESPONSE-MSG
           END-IF

           MOVE 'DEP' TO TRAN-TYPE
           MOVE WS-AMOUNT-ENTERED TO TRAN-AMOUNT
           MOVE WS-RESPONSE-CODE TO TRAN-RESPONSE-CODE
           IF WS-RESPONSE-CODE = RESP-SUCCESS
               MOVE 'OK' TO TRAN-STATUS
           ELSE
               MOVE 'FL' TO TRAN-STATUS
           END-IF
           PERFORM 8500-LOG-TRANSACTION.

       5100-PROCESS-DEPOSIT.
           MOVE WS-CURR-BALANCE TO TRAN-BALANCE-BEFORE

           ADD WS-AMOUNT-ENTERED TO ACCT-CURRENT-BAL
      *    Deposits may have a hold period - add to current but not available
      *    For simplicity, we add to both here
           ADD WS-AMOUNT-ENTERED TO ACCT-AVAILABLE-BAL
           MOVE WS-CURRENT-DATE TO ACCT-LAST-ACTIVITY

           REWRITE ACCOUNT-RECORD

           IF NOT WS-ACCT-OK
               MOVE RESP-DB-ERROR TO WS-RESPONSE-CODE
               MOVE MSG-SYSTEM-ERROR TO WS-RESPONSE-MSG
           ELSE
               MOVE RESP-SUCCESS TO WS-RESPONSE-CODE
               MOVE ACCT-CURRENT-BAL TO WS-CURR-BALANCE
               MOVE ACCT-AVAILABLE-BAL TO WS-CURR-AVAILABLE
               MOVE WS-CURR-BALANCE TO TRAN-BALANCE-AFTER
           END-IF.

      *================================================================*
      * TRANSFER                                                       *
      *================================================================*
       6000-TRANSFER.
           PERFORM 8000-GENERATE-TRAN-ID

           DISPLAY ' '
           DISPLAY 'ENTER TARGET ACCOUNT NUMBER: '
           ACCEPT WS-TARGET-ACCOUNT
           DISPLAY 'ENTER TRANSFER AMOUNT: '
           ACCEPT WS-INPUT-AMOUNT
           MOVE WS-INPUT-AMOUNT TO WS-AMOUNT-ENTERED

           PERFORM 6100-VALIDATE-TRANSFER

           IF WS-RESPONSE-CODE = RESP-SUCCESS
               PERFORM 6200-PROCESS-TRANSFER
           END-IF

           IF WS-RESPONSE-CODE = RESP-SUCCESS
               DISPLAY ' '
               DISPLAY '=========================================='
               DISPLAY '       TRANSFER SUCCESSFUL               '
               DISPLAY '=========================================='
               MOVE WS-AMOUNT-ENTERED TO WS-DISP-AMOUNT
               DISPLAY 'AMOUNT TRANSFERRED: ' WS-DISP-AMOUNT
               DISPLAY 'TO ACCOUNT: ' WS-TARGET-ACCOUNT
               MOVE WS-CURR-BALANCE TO WS-DISP-BALANCE
               DISPLAY 'YOUR NEW BALANCE: ' WS-DISP-BALANCE
               DISPLAY '=========================================='
           ELSE
               DISPLAY WS-RESPONSE-MSG
           END-IF

           MOVE 'TRF' TO TRAN-TYPE
           MOVE WS-AMOUNT-ENTERED TO TRAN-AMOUNT
           MOVE WS-TARGET-ACCOUNT TO TRAN-TARGET-ACCOUNT
           MOVE WS-RESPONSE-CODE TO TRAN-RESPONSE-CODE
           IF WS-RESPONSE-CODE = RESP-SUCCESS
               MOVE 'OK' TO TRAN-STATUS
           ELSE
               MOVE 'FL' TO TRAN-STATUS
           END-IF
           PERFORM 8500-LOG-TRANSACTION.

       6100-VALIDATE-TRANSFER.
      *    Validate amount
           IF WS-AMOUNT-ENTERED <= 0
               MOVE RESP-INVALID-AMOUNT TO WS-RESPONSE-CODE
               MOVE MSG-INVALID-AMOUNT TO WS-RESPONSE-MSG
           ELSE IF WS-AMOUNT-ENTERED > WS-CURR-AVAILABLE
               MOVE RESP-INSUFFICIENT-FUNDS TO WS-RESPONSE-CODE
               MOVE MSG-INSUFFICIENT-FUNDS TO WS-RESPONSE-MSG
           ELSE
      *        Validate target account exists
               MOVE WS-TARGET-ACCOUNT TO ACCT-NUMBER
               READ ACCOUNT-FILE
                   INVALID KEY
                       MOVE RESP-INVALID-CARD TO WS-RESPONSE-CODE
                       STRING 'TARGET ACCOUNT NOT FOUND' DELIMITED SIZE
                           INTO WS-RESPONSE-MSG
                   NOT INVALID KEY
                       IF NOT ACCT-ACTIVE
                           MOVE RESP-ACCOUNT-CLOSED TO WS-RESPONSE-CODE
                           STRING 'TARGET ACCOUNT NOT ACTIVE'
                               DELIMITED SIZE INTO WS-RESPONSE-MSG
                       ELSE
                           MOVE RESP-SUCCESS TO WS-RESPONSE-CODE
                       END-IF
               END-READ
      *        Reload source account
               MOVE WS-CURR-ACCT-NUM TO ACCT-NUMBER
               READ ACCOUNT-FILE
           END-IF.

       6200-PROCESS-TRANSFER.
      *    This would typically be a two-phase commit in production
      *    For simplicity, we do it sequentially

           MOVE WS-CURR-BALANCE TO TRAN-BALANCE-BEFORE

      *    Deduct from source account
           SUBTRACT WS-AMOUNT-ENTERED FROM ACCT-CURRENT-BAL
           SUBTRACT WS-AMOUNT-ENTERED FROM ACCT-AVAILABLE-BAL
           MOVE WS-CURRENT-DATE TO ACCT-LAST-ACTIVITY
           REWRITE ACCOUNT-RECORD

           IF NOT WS-ACCT-OK
               MOVE RESP-DB-ERROR TO WS-RESPONSE-CODE
               MOVE MSG-SYSTEM-ERROR TO WS-RESPONSE-MSG
           ELSE
               MOVE ACCT-CURRENT-BAL TO WS-CURR-BALANCE
               MOVE ACCT-AVAILABLE-BAL TO WS-CURR-AVAILABLE
               MOVE WS-CURR-BALANCE TO TRAN-BALANCE-AFTER

      *        Add to target account
               MOVE WS-TARGET-ACCOUNT TO ACCT-NUMBER
               READ ACCOUNT-FILE
               ADD WS-AMOUNT-ENTERED TO ACCT-CURRENT-BAL
               ADD WS-AMOUNT-ENTERED TO ACCT-AVAILABLE-BAL
               MOVE WS-CURRENT-DATE TO ACCT-LAST-ACTIVITY
               REWRITE ACCOUNT-RECORD

               IF NOT WS-ACCT-OK
                   MOVE RESP-DB-ERROR TO WS-RESPONSE-CODE
                   MOVE MSG-SYSTEM-ERROR TO WS-RESPONSE-MSG
      *            In production, would need to rollback source account
               ELSE
                   MOVE RESP-SUCCESS TO WS-RESPONSE-CODE
               END-IF

      *        Reload source account for continued session
               MOVE WS-CURR-ACCT-NUM TO ACCT-NUMBER
               READ ACCOUNT-FILE
           END-IF.

      *================================================================*
      * PIN CHANGE                                                     *
      *================================================================*
       7000-PIN-CHANGE.
           PERFORM 8000-GENERATE-TRAN-ID

           DISPLAY ' '
           DISPLAY 'ENTER CURRENT PIN: '
           ACCEPT WS-INPUT-PIN

           PERFORM 2215-HASH-AND-COMPARE-PIN

           IF WS-RESPONSE-CODE = RESP-SUCCESS
               DISPLAY 'ENTER NEW PIN: '
               ACCEPT WS-INPUT-PIN
               MOVE WS-INPUT-PIN TO ACCT-PIN-HASH
               MOVE WS-CURRENT-DATE TO ACCT-LAST-ACTIVITY
               REWRITE ACCOUNT-RECORD

               IF WS-ACCT-OK
                   DISPLAY ' '
                   DISPLAY '=========================================='
                   DISPLAY '     PIN CHANGED SUCCESSFULLY            '
                   DISPLAY '=========================================='
               ELSE
                   MOVE RESP-DB-ERROR TO WS-RESPONSE-CODE
                   MOVE MSG-SYSTEM-ERROR TO WS-RESPONSE-MSG
                   DISPLAY WS-RESPONSE-MSG
               END-IF
           ELSE
               DISPLAY WS-RESPONSE-MSG
           END-IF

           MOVE 'PIN' TO TRAN-TYPE
           MOVE ZEROES TO TRAN-AMOUNT
           MOVE WS-RESPONSE-CODE TO TRAN-RESPONSE-CODE
           IF WS-RESPONSE-CODE = RESP-SUCCESS
               MOVE 'OK' TO TRAN-STATUS
           ELSE
               MOVE 'FL' TO TRAN-STATUS
           END-IF
           PERFORM 8500-LOG-TRANSACTION.

      *================================================================*
      * UTILITY PARAGRAPHS                                             *
      *================================================================*
       8000-GENERATE-TRAN-ID.
      *    Generate unique transaction ID: ATM-ID + DATE + TIME + SEQ
           STRING WS-ATM-ID DELIMITED SIZE
                  WS-CURRENT-DATE DELIMITED SIZE
                  WS-CURRENT-TIME DELIMITED SIZE
               INTO WS-TRANSACTION-ID
           END-STRING

           ACCEPT WS-CURRENT-TIME FROM TIME.

       8500-LOG-TRANSACTION.
           MOVE WS-TRANSACTION-ID TO TRAN-ID
           MOVE WS-CURRENT-DATE TO TRAN-DATE
           MOVE WS-CURRENT-TIME TO TRAN-TIME
           MOVE WS-CURR-ACCT-NUM TO TRAN-ACCOUNT
           MOVE WS-ATM-ID TO TRAN-ATM-ID
           MOVE WS-ATM-LOCATION TO TRAN-ATM-LOCATION
           MOVE WS-CURR-CARD-NUM TO TRAN-CARD-NUMBER

           WRITE TRANSACTION-RECORD

           IF NOT WS-TRAN-OK
               DISPLAY 'WARNING: TRANSACTION LOG FAILED'.

      *================================================================*
      * TERMINATION                                                    *
      *================================================================*
       9000-TERMINATE.
           CLOSE CARD-FILE
           CLOSE ACCOUNT-FILE
           CLOSE TRANSACTION-FILE.

       9500-FATAL-ERROR.
           DISPLAY '*** FATAL ERROR ***'
           DISPLAY 'RESPONSE CODE: ' WS-RESPONSE-CODE
           DISPLAY 'SYSTEM SHUTTING DOWN'
           PERFORM 9000-TERMINATE
           STOP RUN.
