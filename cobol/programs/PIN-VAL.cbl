       IDENTIFICATION DIVISION.
       PROGRAM-ID. PIN-VAL.
      *================================================================*
      * PROGRAM:  PIN-VAL                                              *
      * PURPOSE:  PIN Validation Subprogram                            *
      * SYSTEM:   ATM Banking System                                   *
      * AUTHOR:   ATM Development Team                                 *
      * DATE:     2008-03-15                                           *
      *----------------------------------------------------------------*
      * DESCRIPTION:                                                   *
      *   Validates PIN entered by customer against stored hash.       *
      *   This subprogram is called by ATM-MAIN and other programs.    *
      *   Uses SHA-256 hashing (simulated in this version).            *
      *----------------------------------------------------------------*
      * CALLING INTERFACE:                                             *
      *   CALL 'PIN-VAL' USING PIN-VALIDATE-REQUEST                    *
      *                        PIN-VALIDATE-RESPONSE                   *
      *----------------------------------------------------------------*
      * MODIFICATION HISTORY:                                          *
      * DATE       AUTHOR      DESCRIPTION                             *
      * ---------- ----------- ----------------------------------------*
      * 2008-03-15 ATM Team    Initial creation                        *
      * 2008-08-22 ATM Team    Added encryption support                *
      *================================================================*

       ENVIRONMENT DIVISION.
       CONFIGURATION SECTION.
       SOURCE-COMPUTER. IBM-MAINFRAME.
       OBJECT-COMPUTER. IBM-MAINFRAME.

       DATA DIVISION.

       WORKING-STORAGE SECTION.

      *----------------------------------------------------------------*
      * INTERNAL WORKING FIELDS                                        *
      *----------------------------------------------------------------*
       01  WS-WORK-FIELDS.
           05  WS-HASH-WORK               PIC X(64).
           05  WS-SALT                    PIC X(16).
           05  WS-COMBINED                PIC X(80).
           05  WS-INDEX                   PIC 9(02).
           05  WS-CHAR-VAL                PIC 9(03).
           05  WS-HASH-ACCUM              PIC 9(18) COMP.

      *----------------------------------------------------------------*
      * CONSTANTS                                                      *
      *----------------------------------------------------------------*
       01  WS-CONSTANTS.
           05  WS-MAX-PIN-LENGTH          PIC 9(02) VALUE 06.
           05  WS-MIN-PIN-LENGTH          PIC 9(02) VALUE 04.
           05  WS-HASH-LENGTH             PIC 9(02) VALUE 64.

       LINKAGE SECTION.

      *----------------------------------------------------------------*
      * INPUT PARAMETERS                                               *
      *----------------------------------------------------------------*
       01  PIN-VALIDATE-REQUEST.
           05  PVR-PIN-ENTERED            PIC X(06).
           05  PVR-STORED-HASH            PIC X(64).
           05  PVR-ACCOUNT-NUMBER         PIC X(16).
           05  PVR-OPERATION              PIC X(01).
               88  PVR-VALIDATE           VALUE 'V'.
               88  PVR-GENERATE-HASH      VALUE 'G'.
               88  PVR-CHECK-FORMAT       VALUE 'C'.

      *----------------------------------------------------------------*
      * OUTPUT PARAMETERS                                              *
      *----------------------------------------------------------------*
       01  PIN-VALIDATE-RESPONSE.
           05  PVS-RESULT-CODE            PIC X(04).
               88  PVS-SUCCESS            VALUE '0000'.
               88  PVS-INVALID-PIN        VALUE '2001'.
               88  PVS-PIN-FORMAT-ERR     VALUE '2003'.
               88  PVS-SYSTEM-ERROR       VALUE '9001'.
           05  PVS-RESULT-MESSAGE         PIC X(40).
           05  PVS-GENERATED-HASH         PIC X(64).
           05  PVS-PIN-STRENGTH           PIC 9(01).
               88  PVS-STRENGTH-WEAK      VALUE 1.
               88  PVS-STRENGTH-MEDIUM    VALUE 2.
               88  PVS-STRENGTH-STRONG    VALUE 3.

       PROCEDURE DIVISION USING PIN-VALIDATE-REQUEST
                                PIN-VALIDATE-RESPONSE.

      *================================================================*
      * MAIN ENTRY POINT                                               *
      *================================================================*
       0000-MAIN.
           INITIALIZE PIN-VALIDATE-RESPONSE

           EVALUATE TRUE
               WHEN PVR-VALIDATE
                   PERFORM 1000-VALIDATE-PIN
               WHEN PVR-GENERATE-HASH
                   PERFORM 2000-GENERATE-HASH
               WHEN PVR-CHECK-FORMAT
                   PERFORM 3000-CHECK-FORMAT
               WHEN OTHER
                   MOVE '9001' TO PVS-RESULT-CODE
                   MOVE 'INVALID OPERATION CODE' TO PVS-RESULT-MESSAGE
           END-EVALUATE

           GOBACK.

      *================================================================*
      * PIN VALIDATION                                                 *
      *================================================================*
       1000-VALIDATE-PIN.
      *    First check PIN format
           PERFORM 3000-CHECK-FORMAT

           IF PVS-SUCCESS
      *        Generate hash of entered PIN
               PERFORM 2100-COMPUTE-HASH

      *        Compare with stored hash
               IF WS-HASH-WORK = PVR-STORED-HASH
                   MOVE '0000' TO PVS-RESULT-CODE
                   MOVE 'PIN VALIDATED SUCCESSFULLY' TO PVS-RESULT-MESSAGE
               ELSE
                   MOVE '2001' TO PVS-RESULT-CODE
                   MOVE 'INVALID PIN' TO PVS-RESULT-MESSAGE
               END-IF
           END-IF.

      *================================================================*
      * HASH GENERATION                                                *
      *================================================================*
       2000-GENERATE-HASH.
      *    First check PIN format
           PERFORM 3000-CHECK-FORMAT

           IF PVS-SUCCESS
               PERFORM 2100-COMPUTE-HASH
               MOVE WS-HASH-WORK TO PVS-GENERATED-HASH
               PERFORM 2200-ASSESS-STRENGTH
               MOVE '0000' TO PVS-RESULT-CODE
               MOVE 'HASH GENERATED SUCCESSFULLY' TO PVS-RESULT-MESSAGE
           END-IF.

       2100-COMPUTE-HASH.
      *----------------------------------------------------------------*
      * SIMULATED HASH COMPUTATION                                     *
      * In production, this would call IBM's Integrated Cryptographic  *
      * Service Facility (ICSF) for SHA-256 hashing                    *
      *----------------------------------------------------------------*
      *    Create salt from account number (first 16 chars)
           MOVE PVR-ACCOUNT-NUMBER TO WS-SALT

      *    Combine PIN with salt
           STRING PVR-PIN-ENTERED DELIMITED SPACE
                  WS-SALT DELIMITED SIZE
               INTO WS-COMBINED
           END-STRING

      *    Simulated hash calculation
      *    Real implementation would use ICSF CSNBOWH (One-Way Hash)
           INITIALIZE WS-HASH-ACCUM
           PERFORM VARYING WS-INDEX FROM 1 BY 1
               UNTIL WS-INDEX > 22
               MOVE FUNCTION ORD(WS-COMBINED(WS-INDEX:1))
                   TO WS-CHAR-VAL
               COMPUTE WS-HASH-ACCUM =
                   WS-HASH-ACCUM + (WS-CHAR-VAL * WS-INDEX * 31)
           END-PERFORM

      *    Convert to hex-like string (simplified)
           MOVE SPACES TO WS-HASH-WORK
           STRING WS-HASH-ACCUM DELIMITED SIZE
                  WS-HASH-ACCUM DELIMITED SIZE
                  WS-HASH-ACCUM DELIMITED SIZE
                  PVR-ACCOUNT-NUMBER DELIMITED SIZE
               INTO WS-HASH-WORK
           END-STRING.

       2200-ASSESS-STRENGTH.
      *    Assess PIN strength based on patterns
           MOVE 2 TO PVS-PIN-STRENGTH

      *    Check for sequential digits (weak)
           IF PVR-PIN-ENTERED = '1234' OR '2345' OR '3456'
              OR '4567' OR '5678' OR '6789' OR '0123'
               MOVE 1 TO PVS-PIN-STRENGTH
           END-IF

      *    Check for repeated digits (weak)
           IF PVR-PIN-ENTERED = '0000' OR '1111' OR '2222'
              OR '3333' OR '4444' OR '5555' OR '6666'
              OR '7777' OR '8888' OR '9999'
               MOVE 1 TO PVS-PIN-STRENGTH
           END-IF

      *    Check for longer PINs (stronger)
           IF FUNCTION LENGTH(FUNCTION TRIM(PVR-PIN-ENTERED)) > 4
               ADD 1 TO PVS-PIN-STRENGTH
               IF PVS-PIN-STRENGTH > 3
                   MOVE 3 TO PVS-PIN-STRENGTH
               END-IF
           END-IF.

      *================================================================*
      * PIN FORMAT VALIDATION                                          *
      *================================================================*
       3000-CHECK-FORMAT.
           MOVE '0000' TO PVS-RESULT-CODE
           MOVE SPACES TO PVS-RESULT-MESSAGE

      *    Check minimum length
           IF FUNCTION LENGTH(FUNCTION TRIM(PVR-PIN-ENTERED)) <
              WS-MIN-PIN-LENGTH
               MOVE '2003' TO PVS-RESULT-CODE
               MOVE 'PIN TOO SHORT - MINIMUM 4 DIGITS'
                   TO PVS-RESULT-MESSAGE
           END-IF

      *    Check maximum length
           IF PVS-SUCCESS
               IF FUNCTION LENGTH(FUNCTION TRIM(PVR-PIN-ENTERED)) >
                  WS-MAX-PIN-LENGTH
                   MOVE '2003' TO PVS-RESULT-CODE
                   MOVE 'PIN TOO LONG - MAXIMUM 6 DIGITS'
                       TO PVS-RESULT-MESSAGE
               END-IF
           END-IF

      *    Check for numeric only
           IF PVS-SUCCESS
               INSPECT PVR-PIN-ENTERED TALLYING WS-INDEX
                   FOR ALL '0' '1' '2' '3' '4' '5' '6' '7' '8' '9'
               IF WS-INDEX <
                  FUNCTION LENGTH(FUNCTION TRIM(PVR-PIN-ENTERED))
                   MOVE '2003' TO PVS-RESULT-CODE
                   MOVE 'PIN MUST CONTAIN ONLY DIGITS'
                       TO PVS-RESULT-MESSAGE
               END-IF
           END-IF.
