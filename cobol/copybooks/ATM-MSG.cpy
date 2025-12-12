      *================================================================*
      * COPYBOOK: ATM-MSG                                             *
      * PURPOSE:  ATM Response Messages and Codes                     *
      * SYSTEM:   ATM Banking System                                  *
      * AUTHOR:   ATM Development Team                                *
      * DATE:     2008-03-15                                          *
      *================================================================*

       01  ATM-RESPONSE-CODES.
           05  RESP-SUCCESS                PIC X(04) VALUE '0000'.
           05  RESP-INVALID-CARD           PIC X(04) VALUE '1001'.
           05  RESP-CARD-EXPIRED           PIC X(04) VALUE '1002'.
           05  RESP-CARD-BLOCKED           PIC X(04) VALUE '1003'.
           05  RESP-INVALID-PIN            PIC X(04) VALUE '2001'.
           05  RESP-PIN-LOCKED             PIC X(04) VALUE '2002'.
           05  RESP-INSUFFICIENT-FUNDS     PIC X(04) VALUE '3001'.
           05  RESP-EXCEEDS-LIMIT          PIC X(04) VALUE '3002'.
           05  RESP-ACCOUNT-FROZEN         PIC X(04) VALUE '3003'.
           05  RESP-ACCOUNT-CLOSED         PIC X(04) VALUE '3004'.
           05  RESP-INVALID-AMOUNT         PIC X(04) VALUE '3005'.
           05  RESP-SYSTEM-ERROR           PIC X(04) VALUE '9001'.
           05  RESP-DB-ERROR               PIC X(04) VALUE '9002'.
           05  RESP-TIMEOUT                PIC X(04) VALUE '9003'.

       01  ATM-MESSAGES.
           05  MSG-SUCCESS                 PIC X(40)
               VALUE 'TRANSACTION COMPLETED SUCCESSFULLY'.
           05  MSG-INVALID-CARD            PIC X(40)
               VALUE 'CARD NOT RECOGNIZED'.
           05  MSG-CARD-EXPIRED            PIC X(40)
               VALUE 'CARD HAS EXPIRED'.
           05  MSG-CARD-BLOCKED            PIC X(40)
               VALUE 'CARD IS BLOCKED - CONTACT BANK'.
           05  MSG-INVALID-PIN             PIC X(40)
               VALUE 'INCORRECT PIN ENTERED'.
           05  MSG-PIN-LOCKED              PIC X(40)
               VALUE 'PIN LOCKED - CONTACT BANK'.
           05  MSG-INSUFFICIENT-FUNDS      PIC X(40)
               VALUE 'INSUFFICIENT FUNDS'.
           05  MSG-EXCEEDS-LIMIT           PIC X(40)
               VALUE 'AMOUNT EXCEEDS DAILY LIMIT'.
           05  MSG-ACCOUNT-FROZEN          PIC X(40)
               VALUE 'ACCOUNT FROZEN - CONTACT BANK'.
           05  MSG-ACCOUNT-CLOSED          PIC X(40)
               VALUE 'ACCOUNT IS CLOSED'.
           05  MSG-INVALID-AMOUNT          PIC X(40)
               VALUE 'INVALID AMOUNT ENTERED'.
           05  MSG-SYSTEM-ERROR            PIC X(40)
               VALUE 'SYSTEM ERROR - TRY AGAIN LATER'.
