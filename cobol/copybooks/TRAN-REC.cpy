      *================================================================*
      * COPYBOOK: TRAN-REC                                            *
      * PURPOSE:  Transaction Record Layout                           *
      * SYSTEM:   ATM Banking System                                  *
      * AUTHOR:   ATM Development Team                                *
      * DATE:     2008-03-15                                          *
      *================================================================*

       01  TRANSACTION-RECORD.
           05  TRAN-ID                     PIC X(20).
           05  TRAN-DATETIME.
               10  TRAN-DATE               PIC 9(08).
               10  TRAN-TIME               PIC 9(06).
           05  TRAN-TYPE                   PIC X(03).
               88  TRAN-WITHDRAWAL         VALUE 'WDR'.
               88  TRAN-DEPOSIT            VALUE 'DEP'.
               88  TRAN-TRANSFER           VALUE 'TRF'.
               88  TRAN-INQUIRY            VALUE 'INQ'.
               88  TRAN-PIN-CHANGE         VALUE 'PIN'.
           05  TRAN-ACCOUNT                PIC X(16).
           05  TRAN-AMOUNT                 PIC S9(13)V99 COMP-3.
           05  TRAN-TARGET-ACCOUNT         PIC X(16).
           05  TRAN-ATM-INFO.
               10  TRAN-ATM-ID             PIC X(10).
               10  TRAN-ATM-LOCATION       PIC X(30).
           05  TRAN-CARD-NUMBER            PIC X(16).
           05  TRAN-STATUS                 PIC X(02).
               88  TRAN-SUCCESS            VALUE 'OK'.
               88  TRAN-FAILED             VALUE 'FL'.
               88  TRAN-PENDING            VALUE 'PN'.
               88  TRAN-REVERSED           VALUE 'RV'.
           05  TRAN-RESPONSE-CODE          PIC X(04).
           05  TRAN-BALANCE-BEFORE         PIC S9(13)V99 COMP-3.
           05  TRAN-BALANCE-AFTER          PIC S9(13)V99 COMP-3.
           05  TRAN-FILLER                 PIC X(30).
