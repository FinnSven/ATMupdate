       IDENTIFICATION DIVISION.
       PROGRAM-ID. TRAN-LOG.
      *================================================================*
      * PROGRAM:  TRAN-LOG                                             *
      * PURPOSE:  Transaction Logging Subprogram                       *
      * SYSTEM:   ATM Banking System                                   *
      * AUTHOR:   ATM Development Team                                 *
      * DATE:     2008-03-15                                           *
      *----------------------------------------------------------------*
      * DESCRIPTION:                                                   *
      *   Handles all transaction logging for audit and compliance:    *
      *   - Write transaction records                                  *
      *   - Generate transaction IDs                                   *
      *   - Maintain audit trail                                       *
      *   - Support regulatory reporting                               *
      *----------------------------------------------------------------*
      * CALLING INTERFACE:                                             *
      *   CALL 'TRAN-LOG' USING TRAN-LOG-REQUEST                       *
      *                         TRAN-LOG-RESPONSE                      *
      *================================================================*

       ENVIRONMENT DIVISION.
       CONFIGURATION SECTION.
       SOURCE-COMPUTER. IBM-MAINFRAME.
       OBJECT-COMPUTER. IBM-MAINFRAME.

       INPUT-OUTPUT SECTION.
       FILE-CONTROL.
           SELECT TRANSACTION-FILE
               ASSIGN TO TRANFILE
               ORGANIZATION IS INDEXED
               ACCESS MODE IS DYNAMIC
               RECORD KEY IS TRAN-ID
               ALTERNATE RECORD KEY IS TRAN-ACCOUNT
                   WITH DUPLICATES
               FILE STATUS IS WS-FILE-STATUS.

           SELECT AUDIT-FILE
               ASSIGN TO AUDITLOG
               ORGANIZATION IS SEQUENTIAL
               ACCESS MODE IS SEQUENTIAL
               FILE STATUS IS WS-AUDIT-STATUS.

       DATA DIVISION.
       FILE SECTION.

       FD  TRANSACTION-FILE.
           COPY TRAN-REC.

       FD  AUDIT-FILE.
       01  AUDIT-RECORD.
           05  AUD-TIMESTAMP               PIC X(26).
           05  AUD-TRANSACTION-ID          PIC X(20).
           05  AUD-EVENT-TYPE              PIC X(10).
           05  AUD-SEVERITY                PIC X(01).
               88  AUD-INFO                VALUE 'I'.
               88  AUD-WARNING             VALUE 'W'.
               88  AUD-ERROR               VALUE 'E'.
               88  AUD-CRITICAL            VALUE 'C'.
           05  AUD-ATM-ID                  PIC X(10).
           05  AUD-ACCOUNT                 PIC X(16).
           05  AUD-MESSAGE                 PIC X(100).
           05  AUD-FILLER                  PIC X(17).

       WORKING-STORAGE SECTION.

      *----------------------------------------------------------------*
      * FILE STATUS                                                    *
      *----------------------------------------------------------------*
       01  WS-FILE-STATUSES.
           05  WS-FILE-STATUS              PIC X(02).
               88  WS-FILE-OK              VALUE '00'.
               88  WS-DUPLICATE-KEY        VALUE '22'.
           05  WS-AUDIT-STATUS             PIC X(02).
               88  WS-AUDIT-OK             VALUE '00'.

      *----------------------------------------------------------------*
      * WORKING FIELDS                                                 *
      *----------------------------------------------------------------*
       01  WS-WORK-FIELDS.
           05  WS-CURRENT-DATE             PIC 9(08).
           05  WS-CURRENT-TIME             PIC 9(06).
           05  WS-CURRENT-TIMESTAMP        PIC X(26).
           05  WS-SEQUENCE-NUM             PIC 9(06) VALUE 0.
           05  WS-RETRY-COUNT              PIC 9(02) VALUE 0.
           05  WS-MAX-RETRIES              PIC 9(02) VALUE 3.

       LINKAGE SECTION.

      *----------------------------------------------------------------*
      * INPUT REQUEST                                                  *
      *----------------------------------------------------------------*
       01  TRAN-LOG-REQUEST.
           05  TLR-OPERATION               PIC X(01).
               88  TLR-LOG-TRANSACTION     VALUE 'T'.
               88  TLR-LOG-AUDIT           VALUE 'A'.
               88  TLR-GENERATE-ID         VALUE 'G'.
               88  TLR-QUERY-TRANS         VALUE 'Q'.
           05  TLR-TRANSACTION-DATA.
               10  TLR-TRAN-ID             PIC X(20).
               10  TLR-TRAN-TYPE           PIC X(03).
               10  TLR-ACCOUNT             PIC X(16).
               10  TLR-AMOUNT              PIC S9(13)V99 COMP-3.
               10  TLR-TARGET-ACCOUNT      PIC X(16).
               10  TLR-ATM-ID              PIC X(10).
               10  TLR-ATM-LOCATION        PIC X(30).
               10  TLR-CARD-NUMBER         PIC X(16).
               10  TLR-STATUS              PIC X(02).
               10  TLR-RESPONSE-CODE       PIC X(04).
               10  TLR-BALANCE-BEFORE      PIC S9(13)V99 COMP-3.
               10  TLR-BALANCE-AFTER       PIC S9(13)V99 COMP-3.
           05  TLR-AUDIT-DATA.
               10  TLR-EVENT-TYPE          PIC X(10).
               10  TLR-SEVERITY            PIC X(01).
               10  TLR-MESSAGE             PIC X(100).

      *----------------------------------------------------------------*
      * OUTPUT RESPONSE                                                *
      *----------------------------------------------------------------*
       01  TRAN-LOG-RESPONSE.
           05  TLS-RESULT-CODE             PIC X(04).
               88  TLS-SUCCESS             VALUE '0000'.
               88  TLS-DUPLICATE           VALUE '5001'.
               88  TLS-NOT-FOUND           VALUE '5002'.
               88  TLS-SYSTEM-ERROR        VALUE '9001'.
           05  TLS-RESULT-MESSAGE          PIC X(40).
           05  TLS-GENERATED-ID            PIC X(20).
           05  TLS-TIMESTAMP               PIC X(26).

       PROCEDURE DIVISION USING TRAN-LOG-REQUEST
                                TRAN-LOG-RESPONSE.

      *================================================================*
      * MAIN ENTRY POINT                                               *
      *================================================================*
       0000-MAIN.
           INITIALIZE TRAN-LOG-RESPONSE
           PERFORM 0100-GET-TIMESTAMP

           EVALUATE TRUE
               WHEN TLR-LOG-TRANSACTION
                   PERFORM 1000-LOG-TRANSACTION
               WHEN TLR-LOG-AUDIT
                   PERFORM 2000-LOG-AUDIT
               WHEN TLR-GENERATE-ID
                   PERFORM 3000-GENERATE-TRAN-ID
               WHEN TLR-QUERY-TRANS
                   PERFORM 4000-QUERY-TRANSACTION
               WHEN OTHER
                   MOVE '9001' TO TLS-RESULT-CODE
                   MOVE 'INVALID OPERATION CODE' TO TLS-RESULT-MESSAGE
           END-EVALUATE

           GOBACK.

      *================================================================*
      * GET CURRENT TIMESTAMP                                          *
      *================================================================*
       0100-GET-TIMESTAMP.
           ACCEPT WS-CURRENT-DATE FROM DATE YYYYMMDD
           ACCEPT WS-CURRENT-TIME FROM TIME

           STRING WS-CURRENT-DATE(1:4) '-'
                  WS-CURRENT-DATE(5:2) '-'
                  WS-CURRENT-DATE(7:2) ' '
                  WS-CURRENT-TIME(1:2) ':'
                  WS-CURRENT-TIME(3:2) ':'
                  WS-CURRENT-TIME(5:2) '.000000'
               DELIMITED SIZE
               INTO WS-CURRENT-TIMESTAMP
           END-STRING

           MOVE WS-CURRENT-TIMESTAMP TO TLS-TIMESTAMP.

      *================================================================*
      * LOG TRANSACTION                                                *
      *================================================================*
       1000-LOG-TRANSACTION.
           OPEN I-O TRANSACTION-FILE
           IF NOT WS-FILE-OK
               MOVE '9001' TO TLS-RESULT-CODE
               MOVE 'CANNOT OPEN TRANSACTION FILE' TO TLS-RESULT-MESSAGE
               GOBACK
           END-IF

      *    If no ID provided, generate one
           IF TLR-TRAN-ID = SPACES OR TLR-TRAN-ID = LOW-VALUES
               PERFORM 3000-GENERATE-TRAN-ID
               MOVE TLS-GENERATED-ID TO TLR-TRAN-ID
           END-IF

           PERFORM 1100-BUILD-TRAN-RECORD
           PERFORM 1200-WRITE-TRAN-RECORD

           CLOSE TRANSACTION-FILE

      *    Also log to audit trail
           MOVE 'TRAN_LOG' TO TLR-EVENT-TYPE
           MOVE 'I' TO TLR-SEVERITY
           STRING 'Transaction ' TLR-TRAN-TYPE
                  ' for amount ' TLR-AMOUNT
                  ' - Status: ' TLR-STATUS
               DELIMITED SIZE INTO TLR-MESSAGE
           PERFORM 2000-LOG-AUDIT.

       1100-BUILD-TRAN-RECORD.
           INITIALIZE TRANSACTION-RECORD
           MOVE TLR-TRAN-ID TO TRAN-ID
           MOVE WS-CURRENT-DATE TO TRAN-DATE
           MOVE WS-CURRENT-TIME TO TRAN-TIME
           MOVE TLR-TRAN-TYPE TO TRAN-TYPE
           MOVE TLR-ACCOUNT TO TRAN-ACCOUNT
           MOVE TLR-AMOUNT TO TRAN-AMOUNT
           MOVE TLR-TARGET-ACCOUNT TO TRAN-TARGET-ACCOUNT
           MOVE TLR-ATM-ID TO TRAN-ATM-ID
           MOVE TLR-ATM-LOCATION TO TRAN-ATM-LOCATION
           MOVE TLR-CARD-NUMBER TO TRAN-CARD-NUMBER
           MOVE TLR-STATUS TO TRAN-STATUS
           MOVE TLR-RESPONSE-CODE TO TRAN-RESPONSE-CODE
           MOVE TLR-BALANCE-BEFORE TO TRAN-BALANCE-BEFORE
           MOVE TLR-BALANCE-AFTER TO TRAN-BALANCE-AFTER.

       1200-WRITE-TRAN-RECORD.
           MOVE 0 TO WS-RETRY-COUNT

           PERFORM UNTIL WS-RETRY-COUNT >= WS-MAX-RETRIES
               WRITE TRANSACTION-RECORD
               EVALUATE TRUE
                   WHEN WS-FILE-OK
                       MOVE '0000' TO TLS-RESULT-CODE
                       MOVE 'TRANSACTION LOGGED SUCCESSFULLY'
                           TO TLS-RESULT-MESSAGE
                       MOVE TLR-TRAN-ID TO TLS-GENERATED-ID
                       SET WS-RETRY-COUNT TO WS-MAX-RETRIES
                   WHEN WS-DUPLICATE-KEY
      *                Generate new ID and retry
                       ADD 1 TO WS-RETRY-COUNT
                       IF WS-RETRY-COUNT < WS-MAX-RETRIES
                           PERFORM 3000-GENERATE-TRAN-ID
                           MOVE TLS-GENERATED-ID TO TRAN-ID
                           MOVE TLS-GENERATED-ID TO TLR-TRAN-ID
                       ELSE
                           MOVE '5001' TO TLS-RESULT-CODE
                           MOVE 'DUPLICATE TRANSACTION ID'
                               TO TLS-RESULT-MESSAGE
                       END-IF
                   WHEN OTHER
                       MOVE '9001' TO TLS-RESULT-CODE
                       MOVE 'WRITE ERROR' TO TLS-RESULT-MESSAGE
                       SET WS-RETRY-COUNT TO WS-MAX-RETRIES
               END-EVALUATE
           END-PERFORM.

      *================================================================*
      * LOG AUDIT RECORD                                               *
      *================================================================*
       2000-LOG-AUDIT.
           OPEN EXTEND AUDIT-FILE
           IF NOT WS-AUDIT-OK
      *        Audit logging failure should not fail the transaction
      *        Just set a warning
               MOVE '0000' TO TLS-RESULT-CODE
               STRING 'TRANSACTION OK - AUDIT LOG WARNING'
                   DELIMITED SIZE INTO TLS-RESULT-MESSAGE
               CLOSE AUDIT-FILE
               GOBACK
           END-IF

           INITIALIZE AUDIT-RECORD
           MOVE WS-CURRENT-TIMESTAMP TO AUD-TIMESTAMP
           MOVE TLR-TRAN-ID TO AUD-TRANSACTION-ID
           MOVE TLR-EVENT-TYPE TO AUD-EVENT-TYPE
           MOVE TLR-SEVERITY TO AUD-SEVERITY
           MOVE TLR-ATM-ID TO AUD-ATM-ID
           MOVE TLR-ACCOUNT TO AUD-ACCOUNT
           MOVE TLR-MESSAGE TO AUD-MESSAGE

           WRITE AUDIT-RECORD
           IF WS-AUDIT-OK
               IF TLS-RESULT-CODE = SPACES
                   MOVE '0000' TO TLS-RESULT-CODE
                   MOVE 'AUDIT RECORD LOGGED' TO TLS-RESULT-MESSAGE
               END-IF
           END-IF

           CLOSE AUDIT-FILE.

      *================================================================*
      * GENERATE TRANSACTION ID                                        *
      *================================================================*
       3000-GENERATE-TRAN-ID.
      *    Format: YYYYMMDD-HHMMSS-NNNNNN
      *    Where NNNNNN is a sequence number
           ADD 1 TO WS-SEQUENCE-NUM
           IF WS-SEQUENCE-NUM > 999999
               MOVE 1 TO WS-SEQUENCE-NUM
           END-IF

           STRING WS-CURRENT-DATE DELIMITED SIZE
                  '-' DELIMITED SIZE
                  WS-CURRENT-TIME DELIMITED SIZE
                  '-' DELIMITED SIZE
               INTO TLS-GENERATED-ID
           END-STRING

      *    Add sequence at end
           MOVE WS-SEQUENCE-NUM TO TLS-GENERATED-ID(17:4)

           MOVE '0000' TO TLS-RESULT-CODE.

      *================================================================*
      * QUERY TRANSACTION                                              *
      *================================================================*
       4000-QUERY-TRANSACTION.
           OPEN INPUT TRANSACTION-FILE
           IF NOT WS-FILE-OK
               MOVE '9001' TO TLS-RESULT-CODE
               MOVE 'CANNOT OPEN TRANSACTION FILE' TO TLS-RESULT-MESSAGE
               GOBACK
           END-IF

           MOVE TLR-TRAN-ID TO TRAN-ID
           READ TRANSACTION-FILE
               INVALID KEY
                   MOVE '5002' TO TLS-RESULT-CODE
                   MOVE 'TRANSACTION NOT FOUND' TO TLS-RESULT-MESSAGE
               NOT INVALID KEY
                   MOVE '0000' TO TLS-RESULT-CODE
                   MOVE 'TRANSACTION FOUND' TO TLS-RESULT-MESSAGE
      *            Copy transaction data back to response area
                   MOVE TRAN-ID TO TLS-GENERATED-ID
                   STRING TRAN-DATE '-' TRAN-TIME
                       DELIMITED SIZE INTO TLS-TIMESTAMP
           END-READ

           CLOSE TRANSACTION-FILE.
