      *================================================================*
      * COPYBOOK: CARD-REC                                            *
      * PURPOSE:  ATM Card Record Layout                              *
      * SYSTEM:   ATM Banking System                                  *
      * AUTHOR:   ATM Development Team                                *
      * DATE:     2008-03-15                                          *
      *================================================================*

       01  CARD-RECORD.
           05  CARD-NUMBER                 PIC X(16).
           05  CARD-STATUS                 PIC X(01).
               88  CARD-ACTIVE             VALUE 'A'.
               88  CARD-BLOCKED            VALUE 'B'.
               88  CARD-EXPIRED            VALUE 'E'.
               88  CARD-REPORTED-LOST      VALUE 'L'.
               88  CARD-REPORTED-STOLEN    VALUE 'S'.
           05  CARD-TYPE                   PIC X(02).
               88  CARD-DEBIT              VALUE 'DB'.
               88  CARD-CREDIT             VALUE 'CR'.
           05  CARD-LINKED-ACCOUNTS.
               10  CARD-PRIMARY-ACCT       PIC X(16).
               10  CARD-SECONDARY-ACCT     PIC X(16).
           05  CARD-HOLDER-NAME            PIC X(26).
           05  CARD-EXPIRY-DATE            PIC 9(04).
           05  CARD-ISSUE-DATE             PIC 9(08).
           05  CARD-CVV-HASH               PIC X(64).
           05  CARD-DAILY-LIMIT            PIC S9(09)V99 COMP-3.
           05  CARD-FILLER                 PIC X(40).
