       IDENTIFICATION DIVISION.
       PROGRAM-ID. ACCT-INQ.
      *================================================================*
      * PROGRAM:  ACCT-INQ                                             *
      * PURPOSE:  Account Inquiry Subprogram                           *
      * SYSTEM:   ATM Banking System                                   *
      * AUTHOR:   ATM Development Team                                 *
      * DATE:     2008-03-15                                           *
      *----------------------------------------------------------------*
      * DESCRIPTION:                                                   *
      *   Retrieves account information for display or processing.     *
      *   Supports multiple inquiry types:                             *
      *   - Balance inquiry                                            *
      *   - Account details                                            *
      *   - Transaction history (recent)                               *
      *   - Daily limits status                                        *
      *----------------------------------------------------------------*
      * CALLING INTERFACE:                                             *
      *   CALL 'ACCT-INQ' USING ACCT-INQ-REQUEST                       *
      *                         ACCT-INQ-RESPONSE                      *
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

           SELECT TRANSACTION-FILE
               ASSIGN TO TRANFILE
               ORGANIZATION IS INDEXED
               ACCESS MODE IS DYNAMIC
               RECORD KEY IS TRAN-ID
               ALTERNATE RECORD KEY IS TRAN-ACCOUNT
                   WITH DUPLICATES
               FILE STATUS IS WS-TRAN-STATUS.

       DATA DIVISION.
       FILE SECTION.

       FD  ACCOUNT-FILE.
           COPY ACCT-REC.

       FD  TRANSACTION-FILE.
           COPY TRAN-REC.

       WORKING-STORAGE SECTION.

      *----------------------------------------------------------------*
      * FILE STATUS                                                    *
      *----------------------------------------------------------------*
       01  WS-FILE-STATUSES.
           05  WS-FILE-STATUS              PIC X(02).
               88  WS-FILE-OK              VALUE '00'.
               88  WS-FILE-NOT-FOUND       VALUE '23'.
               88  WS-FILE-EOF             VALUE '10'.
           05  WS-TRAN-STATUS              PIC X(02).
               88  WS-TRAN-OK              VALUE '00'.
               88  WS-TRAN-NOT-FOUND       VALUE '23'.
               88  WS-TRAN-EOF             VALUE '10'.

      *----------------------------------------------------------------*
      * WORKING FIELDS                                                 *
      *----------------------------------------------------------------*
       01  WS-WORK-FIELDS.
           05  WS-TRAN-COUNT               PIC 9(03) VALUE 0.
           05  WS-MAX-TRANSACTIONS         PIC 9(03) VALUE 10.
           05  WS-FILES-OPEN               PIC X(01) VALUE 'N'.
               88  FILES-ARE-OPEN          VALUE 'Y'.
           05  WS-CURRENT-DATE             PIC 9(08).
           05  WS-DAYS-DIFF                PIC S9(05) COMP-3.

       LINKAGE SECTION.

      *----------------------------------------------------------------*
      * INPUT REQUEST                                                  *
      *----------------------------------------------------------------*
       01  ACCT-INQ-REQUEST.
           05  AIR-ACCOUNT-NUMBER          PIC X(16).
           05  AIR-INQUIRY-TYPE            PIC X(01).
               88  AIR-BALANCE-ONLY        VALUE 'B'.
               88  AIR-FULL-DETAILS        VALUE 'D'.
               88  AIR-RECENT-TRANS        VALUE 'T'.
               88  AIR-LIMITS-STATUS       VALUE 'L'.
               88  AIR-ALL-INFO            VALUE 'A'.
           05  AIR-TRANS-COUNT             PIC 9(03).

      *----------------------------------------------------------------*
      * OUTPUT RESPONSE                                                *
      *----------------------------------------------------------------*
       01  ACCT-INQ-RESPONSE.
           05  AIS-RESULT-CODE             PIC X(04).
               88  AIS-SUCCESS             VALUE '0000'.
               88  AIS-NOT-FOUND           VALUE '3006'.
               88  AIS-SYSTEM-ERROR        VALUE '9001'.
           05  AIS-RESULT-MESSAGE          PIC X(40).
           05  AIS-ACCOUNT-INFO.
               10  AIS-ACCOUNT-NUMBER      PIC X(16).
               10  AIS-ACCOUNT-TYPE        PIC X(02).
               10  AIS-ACCOUNT-STATUS      PIC X(01).
               10  AIS-HOLDER-NAME         PIC X(40).
           05  AIS-BALANCE-INFO.
               10  AIS-CURRENT-BALANCE     PIC S9(13)V99 COMP-3.
               10  AIS-AVAILABLE-BALANCE   PIC S9(13)V99 COMP-3.
               10  AIS-HOLD-AMOUNT         PIC S9(13)V99 COMP-3.
           05  AIS-LIMITS-INFO.
               10  AIS-DAILY-LIMIT         PIC S9(09)V99 COMP-3.
               10  AIS-DAILY-USED          PIC S9(09)V99 COMP-3.
               10  AIS-DAILY-REMAINING     PIC S9(09)V99 COMP-3.
           05  AIS-DATES-INFO.
               10  AIS-OPEN-DATE           PIC 9(08).
               10  AIS-LAST-ACTIVITY       PIC 9(08).
           05  AIS-RECENT-TRANSACTIONS.
               10  AIS-TRANS-COUNT         PIC 9(03).
               10  AIS-TRANSACTION OCCURS 10 TIMES.
                   15  AIS-TRANS-DATE      PIC 9(08).
                   15  AIS-TRANS-TIME      PIC 9(06).
                   15  AIS-TRANS-TYPE      PIC X(03).
                   15  AIS-TRANS-AMOUNT    PIC S9(13)V99 COMP-3.
                   15  AIS-TRANS-STATUS    PIC X(02).
                   15  AIS-TRANS-BAL-AFTER PIC S9(13)V99 COMP-3.

       PROCEDURE DIVISION USING ACCT-INQ-REQUEST
                                ACCT-INQ-RESPONSE.

      *================================================================*
      * MAIN ENTRY POINT                                               *
      *================================================================*
       0000-MAIN.
           INITIALIZE ACCT-INQ-RESPONSE
           ACCEPT WS-CURRENT-DATE FROM DATE YYYYMMDD

           PERFORM 1000-OPEN-FILES

           IF AIS-SUCCESS
               PERFORM 2000-RETRIEVE-ACCOUNT

               IF AIS-SUCCESS
                   EVALUATE TRUE
                       WHEN AIR-BALANCE-ONLY
                           PERFORM 3000-GET-BALANCE
                       WHEN AIR-FULL-DETAILS
                           PERFORM 3000-GET-BALANCE
                           PERFORM 3100-GET-DETAILS
                       WHEN AIR-RECENT-TRANS
                           PERFORM 3000-GET-BALANCE
                           PERFORM 4000-GET-TRANSACTIONS
                       WHEN AIR-LIMITS-STATUS
                           PERFORM 3200-GET-LIMITS
                       WHEN AIR-ALL-INFO
                           PERFORM 3000-GET-BALANCE
                           PERFORM 3100-GET-DETAILS
                           PERFORM 3200-GET-LIMITS
                           PERFORM 4000-GET-TRANSACTIONS
                       WHEN OTHER
                           PERFORM 3000-GET-BALANCE
                   END-EVALUATE
               END-IF
           END-IF

           PERFORM 9000-CLOSE-FILES
           GOBACK.

      *================================================================*
      * FILE OPERATIONS                                                *
      *================================================================*
       1000-OPEN-FILES.
           OPEN INPUT ACCOUNT-FILE
           IF NOT WS-FILE-OK
               MOVE '9001' TO AIS-RESULT-CODE
               MOVE 'CANNOT OPEN ACCOUNT FILE' TO AIS-RESULT-MESSAGE
           ELSE
               IF AIR-RECENT-TRANS OR AIR-ALL-INFO
                   OPEN INPUT TRANSACTION-FILE
                   IF NOT WS-TRAN-OK
                       MOVE '9001' TO AIS-RESULT-CODE
                       MOVE 'CANNOT OPEN TRANSACTION FILE'
                           TO AIS-RESULT-MESSAGE
                       CLOSE ACCOUNT-FILE
                   ELSE
                       SET FILES-ARE-OPEN TO TRUE
                       MOVE '0000' TO AIS-RESULT-CODE
                   END-IF
               ELSE
                   SET FILES-ARE-OPEN TO TRUE
                   MOVE '0000' TO AIS-RESULT-CODE
               END-IF
           END-IF.

       9000-CLOSE-FILES.
           IF FILES-ARE-OPEN
               CLOSE ACCOUNT-FILE
               IF AIR-RECENT-TRANS OR AIR-ALL-INFO
                   CLOSE TRANSACTION-FILE
               END-IF
           END-IF.

      *================================================================*
      * ACCOUNT RETRIEVAL                                              *
      *================================================================*
       2000-RETRIEVE-ACCOUNT.
           MOVE AIR-ACCOUNT-NUMBER TO ACCT-NUMBER

           READ ACCOUNT-FILE
               INVALID KEY
                   MOVE '3006' TO AIS-RESULT-CODE
                   MOVE 'ACCOUNT NOT FOUND' TO AIS-RESULT-MESSAGE
               NOT INVALID KEY
                   MOVE '0000' TO AIS-RESULT-CODE
                   MOVE 'ACCOUNT RETRIEVED SUCCESSFULLY'
                       TO AIS-RESULT-MESSAGE
                   MOVE ACCT-NUMBER TO AIS-ACCOUNT-NUMBER
                   MOVE ACCT-TYPE TO AIS-ACCOUNT-TYPE
                   MOVE ACCT-STATUS TO AIS-ACCOUNT-STATUS
                   MOVE ACCT-HOLDER-NAME TO AIS-HOLDER-NAME
           END-READ.

      *================================================================*
      * BALANCE INFORMATION                                            *
      *================================================================*
       3000-GET-BALANCE.
           MOVE ACCT-CURRENT-BAL TO AIS-CURRENT-BALANCE
           MOVE ACCT-AVAILABLE-BAL TO AIS-AVAILABLE-BALANCE
           MOVE ACCT-HOLD-AMOUNT TO AIS-HOLD-AMOUNT.

      *================================================================*
      * ACCOUNT DETAILS                                                *
      *================================================================*
       3100-GET-DETAILS.
           MOVE ACCT-OPEN-DATE TO AIS-OPEN-DATE
           MOVE ACCT-LAST-ACTIVITY TO AIS-LAST-ACTIVITY.

      *================================================================*
      * LIMITS INFORMATION                                             *
      *================================================================*
       3200-GET-LIMITS.
           MOVE ACCT-DAILY-LIMIT TO AIS-DAILY-LIMIT
           MOVE ACCT-DAILY-WITHDRAWN TO AIS-DAILY-USED
           COMPUTE AIS-DAILY-REMAINING =
               ACCT-DAILY-LIMIT - ACCT-DAILY-WITHDRAWN.

      *================================================================*
      * RECENT TRANSACTIONS                                            *
      *================================================================*
       4000-GET-TRANSACTIONS.
           MOVE 0 TO WS-TRAN-COUNT
           MOVE 0 TO AIS-TRANS-COUNT

           IF AIR-TRANS-COUNT > 0 AND AIR-TRANS-COUNT <= 10
               MOVE AIR-TRANS-COUNT TO WS-MAX-TRANSACTIONS
           END-IF

      *    Position to first transaction for this account
           MOVE AIR-ACCOUNT-NUMBER TO TRAN-ACCOUNT
           START TRANSACTION-FILE
               KEY IS EQUAL TO TRAN-ACCOUNT
               INVALID KEY
                   CONTINUE
               NOT INVALID KEY
                   PERFORM 4100-READ-TRANSACTIONS
                       UNTIL WS-TRAN-EOF OR
                             WS-TRAN-COUNT >= WS-MAX-TRANSACTIONS
           END-START

           MOVE WS-TRAN-COUNT TO AIS-TRANS-COUNT.

       4100-READ-TRANSACTIONS.
           READ TRANSACTION-FILE NEXT
               AT END
                   SET WS-TRAN-EOF TO TRUE
               NOT AT END
                   IF TRAN-ACCOUNT = AIR-ACCOUNT-NUMBER
                       ADD 1 TO WS-TRAN-COUNT
                       MOVE TRAN-DATE
                           TO AIS-TRANS-DATE(WS-TRAN-COUNT)
                       MOVE TRAN-TIME
                           TO AIS-TRANS-TIME(WS-TRAN-COUNT)
                       MOVE TRAN-TYPE
                           TO AIS-TRANS-TYPE(WS-TRAN-COUNT)
                       MOVE TRAN-AMOUNT
                           TO AIS-TRANS-AMOUNT(WS-TRAN-COUNT)
                       MOVE TRAN-STATUS
                           TO AIS-TRANS-STATUS(WS-TRAN-COUNT)
                       MOVE TRAN-BALANCE-AFTER
                           TO AIS-TRANS-BAL-AFTER(WS-TRAN-COUNT)
                   ELSE
      *                Different account - we're done
                       SET WS-TRAN-EOF TO TRUE
                   END-IF
           END-READ.
