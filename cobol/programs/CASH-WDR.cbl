       IDENTIFICATION DIVISION.
       PROGRAM-ID. CASH-WDR.
      *================================================================*
      * PROGRAM:  CASH-WDR                                             *
      * PURPOSE:  Cash Withdrawal Processing Subprogram                *
      * SYSTEM:   ATM Banking System                                   *
      * AUTHOR:   ATM Development Team                                 *
      * DATE:     2008-03-15                                           *
      *----------------------------------------------------------------*
      * DESCRIPTION:                                                   *
      *   Processes ATM cash withdrawal requests including:            *
      *   - Amount validation                                          *
      *   - Balance verification                                       *
      *   - Daily limit checking                                       *
      *   - Account update                                             *
      *   - Dispensing authorization                                   *
      *----------------------------------------------------------------*
      * CALLING INTERFACE:                                             *
      *   CALL 'CASH-WDR' USING WITHDRAWAL-REQUEST                     *
      *                         WITHDRAWAL-RESPONSE                    *
      *================================================================*

       ENVIRONMENT DIVISION.
       CONFIGURATION SECTION.
       SOURCE-COMPUTER. IBM-MAINFRAME.
       OBJECT-COMPUTER. IBM-MAINFRAME.

       INPUT-OUTPUT SECTION.
       FILE-CONTROL.
           SELECT ACCOUNT-FILE
               ASSIGN TO ACCTFILE
               ORGANIZATION IS INDEXED
               ACCESS MODE IS RANDOM
               RECORD KEY IS ACCT-NUMBER
               FILE STATUS IS WS-FILE-STATUS.

       DATA DIVISION.
       FILE SECTION.

       FD  ACCOUNT-FILE.
           COPY ACCT-REC.

       WORKING-STORAGE SECTION.

      *----------------------------------------------------------------*
      * FILE STATUS                                                    *
      *----------------------------------------------------------------*
       01  WS-FILE-STATUS                  PIC X(02).
           88  WS-FILE-OK                  VALUE '00'.
           88  WS-FILE-NOT-FOUND           VALUE '23'.

      *----------------------------------------------------------------*
      * WORKING FIELDS                                                 *
      *----------------------------------------------------------------*
       01  WS-WORK-FIELDS.
           05  WS-CURRENT-DATE             PIC 9(08).
           05  WS-DAILY-REMAINING          PIC S9(09)V99 COMP-3.
           05  WS-NEW-BALANCE              PIC S9(13)V99 COMP-3.
           05  WS-NEW-AVAILABLE            PIC S9(13)V99 COMP-3.
           05  WS-AMOUNT-CHECK             PIC 9(09)V99.
           05  WS-DISPENSE-20              PIC 9(03).
           05  WS-DISPENSE-10              PIC 9(03).
           05  WS-DISPENSE-REMAINDER       PIC 9(09)V99.

      *----------------------------------------------------------------*
      * ATM CONFIGURATION                                              *
      *----------------------------------------------------------------*
       01  WS-ATM-CONFIG.
           05  WS-MIN-WITHDRAWAL           PIC 9(05)V99 VALUE 10.00.
           05  WS-MAX-WITHDRAWAL           PIC 9(05)V99 VALUE 500.00.
           05  WS-DISPENSE-MULTIPLE        PIC 9(03) VALUE 10.
           05  WS-ATM-CASH-AVAILABLE       PIC 9(09)V99
               VALUE 50000.00.

      *----------------------------------------------------------------*
      * COPYBOOKS                                                      *
      *----------------------------------------------------------------*
           COPY ATM-MSG.

       LINKAGE SECTION.

      *----------------------------------------------------------------*
      * INPUT REQUEST                                                  *
      *----------------------------------------------------------------*
       01  WITHDRAWAL-REQUEST.
           05  WDR-ACCOUNT-NUMBER          PIC X(16).
           05  WDR-AMOUNT                  PIC S9(09)V99 COMP-3.
           05  WDR-ATM-ID                  PIC X(10).
           05  WDR-CARD-NUMBER             PIC X(16).
           05  WDR-TRANSACTION-ID          PIC X(20).
           05  WDR-FAST-CASH               PIC X(01).
               88  WDR-IS-FAST-CASH        VALUE 'Y'.
           05  WDR-RECEIPT-REQUIRED        PIC X(01).
               88  WDR-PRINT-RECEIPT       VALUE 'Y'.

      *----------------------------------------------------------------*
      * OUTPUT RESPONSE                                                *
      *----------------------------------------------------------------*
       01  WITHDRAWAL-RESPONSE.
           05  WDS-RESULT-CODE             PIC X(04).
               88  WDS-SUCCESS             VALUE '0000'.
               88  WDS-INSUFFICIENT-FUNDS  VALUE '3001'.
               88  WDS-EXCEEDS-LIMIT       VALUE '3002'.
               88  WDS-ACCOUNT-PROBLEM     VALUE '3003'.
               88  WDS-INVALID-AMOUNT      VALUE '3005'.
               88  WDS-ATM-EMPTY           VALUE '4001'.
               88  WDS-SYSTEM-ERROR        VALUE '9001'.
           05  WDS-RESULT-MESSAGE          PIC X(40).
           05  WDS-AMOUNT-DISPENSED        PIC S9(09)V99 COMP-3.
           05  WDS-BALANCE-BEFORE          PIC S9(13)V99 COMP-3.
           05  WDS-BALANCE-AFTER           PIC S9(13)V99 COMP-3.
           05  WDS-AVAILABLE-AFTER         PIC S9(13)V99 COMP-3.
           05  WDS-DAILY-REMAINING         PIC S9(09)V99 COMP-3.
           05  WDS-DISPENSE-DETAIL.
               10  WDS-NOTES-20            PIC 9(03).
               10  WDS-NOTES-10            PIC 9(03).
           05  WDS-AUTHORIZATION-CODE      PIC X(12).

       PROCEDURE DIVISION USING WITHDRAWAL-REQUEST
                                WITHDRAWAL-RESPONSE.

      *================================================================*
      * MAIN ENTRY POINT                                               *
      *================================================================*
       0000-MAIN.
           INITIALIZE WITHDRAWAL-RESPONSE
           ACCEPT WS-CURRENT-DATE FROM DATE YYYYMMDD

           PERFORM 1000-VALIDATE-REQUEST
           IF WDS-SUCCESS
               PERFORM 2000-OPEN-ACCOUNT-FILE
           END-IF
           IF WDS-SUCCESS
               PERFORM 3000-RETRIEVE-ACCOUNT
           END-IF
           IF WDS-SUCCESS
               PERFORM 4000-VALIDATE-WITHDRAWAL
           END-IF
           IF WDS-SUCCESS
               PERFORM 5000-PROCESS-WITHDRAWAL
           END-IF
           IF WDS-SUCCESS
               PERFORM 6000-CALCULATE-DISPENSE
           END-IF

           PERFORM 9000-CLOSE-FILES
           GOBACK.

      *================================================================*
      * REQUEST VALIDATION                                             *
      *================================================================*
       1000-VALIDATE-REQUEST.
           MOVE '0000' TO WDS-RESULT-CODE

      *    Check amount is positive
           IF WDR-AMOUNT <= 0
               MOVE '3005' TO WDS-RESULT-CODE
               MOVE MSG-INVALID-AMOUNT TO WDS-RESULT-MESSAGE
           END-IF

      *    Check minimum withdrawal
           IF WDS-SUCCESS
               IF WDR-AMOUNT < WS-MIN-WITHDRAWAL
                   MOVE '3005' TO WDS-RESULT-CODE
                   STRING 'MINIMUM WITHDRAWAL IS $'
                          WS-MIN-WITHDRAWAL DELIMITED SIZE
                       INTO WDS-RESULT-MESSAGE
               END-IF
           END-IF

      *    Check maximum withdrawal
           IF WDS-SUCCESS
               IF WDR-AMOUNT > WS-MAX-WITHDRAWAL
                   MOVE '3005' TO WDS-RESULT-CODE
                   STRING 'MAXIMUM WITHDRAWAL IS $'
                          WS-MAX-WITHDRAWAL DELIMITED SIZE
                       INTO WDS-RESULT-MESSAGE
               END-IF
           END-IF

      *    Check dispense multiple (must be multiple of 10)
           IF WDS-SUCCESS
               MOVE WDR-AMOUNT TO WS-AMOUNT-CHECK
               DIVIDE WS-AMOUNT-CHECK BY WS-DISPENSE-MULTIPLE
                   GIVING WS-AMOUNT-CHECK
                   REMAINDER WS-DISPENSE-REMAINDER
               IF WS-DISPENSE-REMAINDER > 0
                   MOVE '3005' TO WDS-RESULT-CODE
                   MOVE 'AMOUNT MUST BE MULTIPLE OF 10'
                       TO WDS-RESULT-MESSAGE
               END-IF
           END-IF

      *    Check ATM has cash
           IF WDS-SUCCESS
               IF WDR-AMOUNT > WS-ATM-CASH-AVAILABLE
                   MOVE '4001' TO WDS-RESULT-CODE
                   MOVE 'ATM CANNOT DISPENSE THIS AMOUNT'
                       TO WDS-RESULT-MESSAGE
               END-IF
           END-IF.

      *================================================================*
      * FILE OPERATIONS                                                *
      *================================================================*
       2000-OPEN-ACCOUNT-FILE.
           OPEN I-O ACCOUNT-FILE
           IF NOT WS-FILE-OK
               MOVE '9001' TO WDS-RESULT-CODE
               MOVE MSG-SYSTEM-ERROR TO WDS-RESULT-MESSAGE
           END-IF.

       9000-CLOSE-FILES.
           CLOSE ACCOUNT-FILE.

      *================================================================*
      * ACCOUNT RETRIEVAL                                              *
      *================================================================*
       3000-RETRIEVE-ACCOUNT.
           MOVE WDR-ACCOUNT-NUMBER TO ACCT-NUMBER

           READ ACCOUNT-FILE
               INVALID KEY
                   MOVE '3003' TO WDS-RESULT-CODE
                   MOVE 'ACCOUNT NOT FOUND' TO WDS-RESULT-MESSAGE
               NOT INVALID KEY
                   CONTINUE
           END-READ.

      *================================================================*
      * WITHDRAWAL VALIDATION                                          *
      *================================================================*
       4000-VALIDATE-WITHDRAWAL.
      *    Check account status
           IF NOT ACCT-ACTIVE
               EVALUATE TRUE
                   WHEN ACCT-FROZEN
                       MOVE '3003' TO WDS-RESULT-CODE
                       MOVE MSG-ACCOUNT-FROZEN TO WDS-RESULT-MESSAGE
                   WHEN ACCT-CLOSED
                       MOVE '3003' TO WDS-RESULT-CODE
                       MOVE MSG-ACCOUNT-CLOSED TO WDS-RESULT-MESSAGE
                   WHEN OTHER
                       MOVE '3003' TO WDS-RESULT-CODE
                       MOVE 'ACCOUNT NOT AVAILABLE' TO WDS-RESULT-MESSAGE
               END-EVALUATE
           END-IF

      *    Check available balance
           IF WDS-SUCCESS
               IF WDR-AMOUNT > ACCT-AVAILABLE-BAL
                   MOVE '3001' TO WDS-RESULT-CODE
                   MOVE MSG-INSUFFICIENT-FUNDS TO WDS-RESULT-MESSAGE
               END-IF
           END-IF

      *    Check daily limit
           IF WDS-SUCCESS
               COMPUTE WS-DAILY-REMAINING =
                   ACCT-DAILY-LIMIT - ACCT-DAILY-WITHDRAWN
               IF WDR-AMOUNT > WS-DAILY-REMAINING
                   MOVE '3002' TO WDS-RESULT-CODE
                   MOVE MSG-EXCEEDS-LIMIT TO WDS-RESULT-MESSAGE
               END-IF
           END-IF.

      *================================================================*
      * WITHDRAWAL PROCESSING                                          *
      *================================================================*
       5000-PROCESS-WITHDRAWAL.
      *    Store balance before
           MOVE ACCT-CURRENT-BAL TO WDS-BALANCE-BEFORE

      *    Calculate new balances
           COMPUTE WS-NEW-BALANCE =
               ACCT-CURRENT-BAL - WDR-AMOUNT
           COMPUTE WS-NEW-AVAILABLE =
               ACCT-AVAILABLE-BAL - WDR-AMOUNT

      *    Update account
           MOVE WS-NEW-BALANCE TO ACCT-CURRENT-BAL
           MOVE WS-NEW-AVAILABLE TO ACCT-AVAILABLE-BAL
           ADD WDR-AMOUNT TO ACCT-DAILY-WITHDRAWN
           MOVE WS-CURRENT-DATE TO ACCT-LAST-ACTIVITY

           REWRITE ACCOUNT-RECORD
           IF NOT WS-FILE-OK
               MOVE '9001' TO WDS-RESULT-CODE
               MOVE MSG-SYSTEM-ERROR TO WDS-RESULT-MESSAGE
           ELSE
               MOVE '0000' TO WDS-RESULT-CODE
               MOVE MSG-SUCCESS TO WDS-RESULT-MESSAGE
               MOVE WDR-AMOUNT TO WDS-AMOUNT-DISPENSED
               MOVE WS-NEW-BALANCE TO WDS-BALANCE-AFTER
               MOVE WS-NEW-AVAILABLE TO WDS-AVAILABLE-AFTER
               COMPUTE WDS-DAILY-REMAINING =
                   ACCT-DAILY-LIMIT - ACCT-DAILY-WITHDRAWN
               PERFORM 5100-GENERATE-AUTH-CODE
           END-IF.

       5100-GENERATE-AUTH-CODE.
      *    Generate authorization code for audit trail
           STRING WDR-ATM-ID DELIMITED SIZE
                  WS-CURRENT-DATE(5:4) DELIMITED SIZE
               INTO WDS-AUTHORIZATION-CODE
           END-STRING.

      *================================================================*
      * DISPENSE CALCULATION                                           *
      *================================================================*
       6000-CALCULATE-DISPENSE.
      *    Calculate optimal note combination
      *    Prefer 20s, then 10s
           MOVE WDR-AMOUNT TO WS-AMOUNT-CHECK

      *    Calculate 20s
           DIVIDE WS-AMOUNT-CHECK BY 20
               GIVING WS-DISPENSE-20
               REMAINDER WS-DISPENSE-REMAINDER

      *    Remaining amount in 10s
           IF WS-DISPENSE-REMAINDER >= 10
               DIVIDE WS-DISPENSE-REMAINDER BY 10
                   GIVING WS-DISPENSE-10
           ELSE
               MOVE 0 TO WS-DISPENSE-10
           END-IF

      *    If we can't make exact amount, adjust
           IF WS-DISPENSE-REMAINDER > 0
               AND WS-DISPENSE-REMAINDER < 10
      *        Need to use fewer 20s and more 10s
               IF WS-DISPENSE-20 > 0
                   SUBTRACT 1 FROM WS-DISPENSE-20
                   ADD 3 TO WS-DISPENSE-10
               END-IF
           END-IF

           MOVE WS-DISPENSE-20 TO WDS-NOTES-20
           MOVE WS-DISPENSE-10 TO WDS-NOTES-10

      *    Update ATM cash available (for simulation)
           SUBTRACT WDR-AMOUNT FROM WS-ATM-CASH-AVAILABLE.
