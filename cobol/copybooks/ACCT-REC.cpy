      *================================================================*
      * COPYBOOK: ACCT-REC                                            *
      * PURPOSE:  Account Master Record Layout                        *
      * SYSTEM:   ATM Banking System                                  *
      * AUTHOR:   ATM Development Team                                *
      * DATE:     2008-03-15                                          *
      *================================================================*

       01  ACCOUNT-RECORD.
           05  ACCT-NUMBER                 PIC X(16).
           05  ACCT-TYPE                   PIC X(02).
               88  ACCT-CHECKING           VALUE 'CH'.
               88  ACCT-SAVINGS            VALUE 'SV'.
               88  ACCT-MONEY-MARKET       VALUE 'MM'.
           05  ACCT-STATUS                 PIC X(01).
               88  ACCT-ACTIVE             VALUE 'A'.
               88  ACCT-FROZEN             VALUE 'F'.
               88  ACCT-CLOSED             VALUE 'C'.
           05  ACCT-HOLDER-INFO.
               10  ACCT-HOLDER-NAME        PIC X(40).
               10  ACCT-HOLDER-ID          PIC X(12).
           05  ACCT-BALANCES.
               10  ACCT-CURRENT-BAL        PIC S9(13)V99 COMP-3.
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
               88  ACCT-PIN-LOCKED         VALUE 3 THRU 9.
           05  ACCT-FILLER                 PIC X(50).
