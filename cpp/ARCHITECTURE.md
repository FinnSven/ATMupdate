# COBOL-to-C++ ATM System - Modern Architecture

## Overview

This project demonstrates a COBOL ATM banking system translated to modern C++20, applying best practices from:
- **IBM Enterprise COBOL for z/OS 6.5** documentation (Language Reference, Programming Guide, Performance Tuning)
- **Industry-standard C++ reference books** for modern patterns

## Reference Materials

### COBOL References (IBM Enterprise COBOL 6.5)

| Document | Usage |
|----------|-------|
| **COB65 Language Reference** | Data type definitions, PIC clause syntax |
| **COB65 Programming Guide** | File handling, VSAM, structured programming |
| **COB65 Performance Tuning** | COMP-3/COMP-5 optimization, ARCH levels |
| **COB65 Migration Guide** | Legacy pattern modernization |

### C++ References

| Book | Key Patterns Applied |
|------|---------------------|
| **Hands-On Design Patterns with C++** | RAII, Policy pattern, Builder pattern |
| **Expert C++** | Modern C++20 features, concepts, memory management |
| **Software Architecture with C++** | Clean architecture, Repository pattern |
| **Building Low Latency Applications with C++** | No-exception error handling, constexpr |
| **Test-Driven Development with C++** | Testable design, dependency injection |

## Architecture Layers

```
include/
├── common/                  # Foundation layer - no dependencies
│   ├── Result.hpp           # Error handling (Result<T,E> pattern)
│   ├── Money.hpp            # Type-safe monetary values (COMP-3 translation)
│   ├── StrongTypes.hpp      # Phantom types for compile-time safety
│   └── ResponseCodes.hpp    # ATM-MSG.cpy translation
│
├── domain/                  # Business domain (COBOL copybook translations)
│   ├── Account.hpp          # ACCT-REC.cpy -> Account entity
│   ├── Transaction.hpp      # TRAN-REC.cpy -> Transaction entity
│   └── Card.hpp             # CARD-REC.cpy -> Card entity
│
├── services/                # Business logic services
│   ├── HashPolicy.hpp       # Policy-based hash algorithms
│   └── PinService.hpp       # PIN-VAL.cbl translation
│
├── repository/              # Data access layer (VSAM/INDEXED FILE replacement)
│   └── Repository.hpp       # Generic thread-safe repository
│
tests/
└── test_money.cpp           # Unit tests for Money class

src/
└── main_refactored.cpp      # Application entry point
```

## COBOL Copybook Translations

### Source Copybooks (cobol/copybooks/)

| COBOL Copybook | C++ Header | Description |
|----------------|------------|-------------|
| `ACCT-REC.cpy` | `domain/Account.hpp` | Account master record |
| `TRAN-REC.cpy` | `domain/Transaction.hpp` | Transaction record |
| `CARD-REC.cpy` | `domain/Card.hpp` | ATM card record |
| `ATM-MSG.cpy` | `common/ResponseCodes.hpp` | Response codes and messages |

## Key Design Patterns

### 1. Result<T,E> Pattern (Railway-Oriented Programming)

**Source**: Inspired by Rust's Result type and C++23 std::expected

**Purpose**: Explicit error handling without exceptions (critical for low-latency systems)

```cpp
// Before (exception-based)
try {
    account.withdraw(amount);
} catch (const InsufficientFundsException& e) {
    // handle error
}

// After (Result-based)
auto result = account.debit(amount);
result.match(
    [](const Account& updated) { /* success */ },
    [](const Error& error) { /* handle error */ }
);
```

**Benefits**:
- No hidden control flow
- Compiler forces error handling
- Zero-cost abstraction (no RTTI)
- Composable with `map()` and `andThen()`

### 2. Policy-Based Design (Compile-Time Strategy)

**Source**: "Hands-On Design Patterns with C++" Ch. 15

**Purpose**: Algorithm selection at compile time with zero runtime overhead

```cpp
// Policy concept (C++20)
template<typename T>
concept HashPolicyType = requires(std::string_view sv, const PinHash& ph) {
    { T::hash(sv, sv) } -> std::same_as<PinHash>;
    { T::verify(sv, sv, ph) } -> std::same_as<bool>;
};

// Service with policy template parameter
template<HashPolicyType HashPolicy = DefaultHashPolicy>
class PinService {
    // Uses HashPolicy::hash() and HashPolicy::verify()
};

// Usage
using ProductionPinService = PinService<SHA256StylePolicy>;
using TestPinService = PinService<TestHashPolicy>;
```

**Benefits**:
- Zero virtual dispatch overhead
- Compile-time algorithm selection
- Easy to add new algorithms
- Type-safe mock injection for testing

### 3. Builder Pattern

**Source**: "Hands-On Design Patterns with C++" Ch. 9

**Purpose**: Complex object construction with validation

```cpp
auto accountResult = Account::builder()
    .number(AccountNumber("1234567890123456"))
    .type(AccountType::Checking)
    .holder("JOHN SMITH", "NS123456")
    .initialBalance(GBP::fromMajor(2500))
    .dailyLimit(GBP::fromMajor(500))
    .pinHash(PinHash("1234"))
    .build();  // Returns Result<Account>
```

**Benefits**:
- Clear, readable construction
- Validation at build time
- Immutable objects after construction
- Impossible to create invalid objects

### 4. Strong Types (Phantom Types)

**Source**: "Expert C++" - Type Safety chapter

**Purpose**: Prevent mixing of semantically different strings

```cpp
// Without strong types
void transfer(std::string from, std::string to, double amount);
transfer("123", "456", 100.0);  // Which is from? Which is to?

// With strong types
void transfer(AccountNumber from, AccountNumber to, GBP amount);
transfer(AccountNumber("123"), AccountNumber("456"), 100_gbp);
// Cannot accidentally swap parameters - compile error!
```

**Types Defined**:
- `AccountNumber` - 16-digit account identifier
- `CardNumber` - Credit card with Luhn validation
- `TransactionId` - UUID-style transaction identifier
- `PinHash` - Secure PIN hash storage
- `Pin` - Secure PIN with auto-clearing

### 5. Repository Pattern with RAII

**Source**: "Software Architecture with C++"

**Purpose**: Abstracted data access with thread safety

```cpp
template<RepositoryKey K, typename V, typename KeyExtractor>
class Repository {
    // Thread-safe with shared_mutex
    std::optional<V> find(const K& key) const;  // Shared lock
    Result<void> insert(const V& value);        // Exclusive lock
    Result<void> atomicUpdate(const K& key, UpdateFn&& fn);  // Exclusive lock
};
```

**Features**:
- Concept constraints for key types
- Reader-writer locking (multiple readers, single writer)
- RAII lock management
- Result<T> for error handling

### 6. Immutable Value Objects

**Source**: "Expert C++" - Value Semantics

**Purpose**: Thread safety and predictable behavior

```cpp
class Account {
    // Modification returns new object
    [[nodiscard]] Account withStatus(AccountStatus s) const;
    [[nodiscard]] Account withBalances(AccountBalances b) const;

    // Operations return Result with new state
    [[nodiscard]] Result<Account> debit(GBP amount) const;
    [[nodiscard]] Result<Account> credit(GBP amount) const;
};
```

**Benefits**:
- Thread-safe by design
- Easy to reason about
- Simple undo/redo (just keep old object)
- Copy-on-write semantics

## C++20 Features Used

| Feature | Usage |
|---------|-------|
| **Concepts** | `RepositoryKey`, `HashPolicyType` for compile-time constraints |
| **Spaceship operator** | `Money` comparison with `<=>` |
| **constexpr everything** | `Money` arithmetic, `assessStrength()` |
| **User-defined literals** | `99.99_gbp`, `50_gbp` |
| **`[[nodiscard]]`** | All functions returning values |
| **`noexcept`** | All non-allocating functions |

## Build Instructions

### Requirements
- C++20 compatible compiler (GCC 10+, Clang 10+, MSVC 2019+)
- CMake 3.16+ (optional)

### Command Line Build

```bash
cd cpp

# Build refactored version
g++ -std=c++20 -Wall -Wextra -I include -o atm_system src/main_refactored.cpp

# Run
./atm_system

# Test card: 4111111111111111 (PIN: 1234)
```

### Run Unit Tests

```bash
g++ -std=c++20 -Wall -Wextra -I include -o test_money tests/test_money.cpp
./test_money
```

## COBOL-to-C++ Translation Reference

### Data Type Mapping (IBM Enterprise COBOL 6.5)

| COBOL PIC Clause | Storage | C++ Type | Notes |
|------------------|---------|----------|-------|
| `PIC S9(13)V99 COMP-3` | Packed decimal | `Money<2>` (GBP) | 15 digits, 2 decimal places |
| `PIC S9(09)V99 COMP-3` | Packed decimal | `Money<2>` (GBP) | 11 digits, 2 decimal places |
| `PIC 9(08)` | Zoned decimal | `uint32_t` | YYYYMMDD date format |
| `PIC 9(06)` | Zoned decimal | `uint32_t` | HHMMSS time format |
| `PIC 9(04)` | Zoned decimal | `uint16_t` | MMYY expiry format |
| `PIC X(n)` | Alphanumeric | `std::string` | Max length n |
| `PIC X(01)` with 88s | Single char | `enum class : char` | Status codes |
| `PIC X(02)` with 88s | Two chars | `enum class` | Type codes |

### Level 88 Condition Translation

COBOL level 88 conditions are translated to C++ predicates:

```cobol
*  COBOL (CARD-REC.cpy)
   05  CARD-STATUS                 PIC X(01).
       88  CARD-ACTIVE             VALUE 'A'.
       88  CARD-BLOCKED            VALUE 'B'.
       88  CARD-EXPIRED            VALUE 'E'.
```

```cpp
// C++ Translation
enum class CardStatus : char {
    Active  = 'A',  // CARD-ACTIVE
    Blocked = 'B',  // CARD-BLOCKED
    Expired = 'E'   // CARD-EXPIRED
};

// Level 88 conditions become predicates
[[nodiscard]] bool isActive() const noexcept {
    return status_ == CardStatus::Active;
}
```

### Group Item Translation

COBOL group items (05, 10 levels) become nested structs:

```cobol
*  COBOL (TRAN-REC.cpy)
   05  TRAN-DATETIME.
       10  TRAN-DATE               PIC 9(08).
       10  TRAN-TIME               PIC 9(06).
```

```cpp
// C++ Translation
struct TransactionDateTime {
    uint32_t date;  // PIC 9(08) - YYYYMMDD
    uint32_t time;  // PIC 9(06) - HHMMSS

    [[nodiscard]] int year() const noexcept { return date / 10000; }
    [[nodiscard]] int month() const noexcept { return (date % 10000) / 100; }
    [[nodiscard]] int day() const noexcept { return date % 100; }
};
```

### Structural Pattern Mapping

| COBOL Concept | C++ Pattern | Example |
|---------------|-------------|---------|
| `01 record` copybook | Immutable class with Builder | `Account::builder().build()` |
| `INDEXED FILE` | `Repository<K, V>` | Thread-safe CRUD operations |
| Level 88 conditions | `enum class` + predicates | `isActive()`, `isBlocked()` |
| `CALL 'subprogram'` | Policy template parameter | `PinService<HashPolicy>` |
| `FILE STATUS` | `Result<T, Error>` | Railway-oriented error handling |
| `EVALUATE TRUE` | `switch` with enum class | Pattern matching |
| `PERFORM ... UNTIL` | Range-based for / while | Iterating repositories |
| `COPY copybook` | `#include` header | Shared data structures |
| `SET condition TO TRUE` | `withStatus()` method | Immutable state updates |

### COMP-3 (Packed Decimal) Handling

From IBM COBOL 6.5 Performance Tuning Guide:
- COMP-3 stores 2 digits per byte + sign nibble
- `PIC S9(13)V99 COMP-3` = 8 bytes (15 digits)

C++ translation uses scaled integers for precision:

```cpp
// Money<2> stores cents internally (scaled by 100)
// £1,234.56 stored as 123456
template<unsigned DecimalPlaces = 2>
class Money {
    int64_t raw_;  // Scaled integer representation
    static constexpr int64_t scale = 100;  // 10^DecimalPlaces
};
```

### Response Code Structure

COBOL ATM-MSG.cpy defines parallel code/message structures:

```cobol
   01  ATM-RESPONSE-CODES.
       05  RESP-SUCCESS            PIC X(04) VALUE '0000'.
       05  RESP-INVALID-CARD       PIC X(04) VALUE '1001'.

   01  ATM-MESSAGES.
       05  MSG-SUCCESS             PIC X(40)
           VALUE 'TRANSACTION COMPLETED SUCCESSFULLY'.
```

C++ uses constexpr namespaces and lookup tables:

```cpp
namespace ResponseCode {
    constexpr std::string_view SUCCESS = "0000";
    constexpr std::string_view INVALID_CARD = "1001";
}

constexpr std::array<ResponseEntry, 14> RESPONSE_TABLE = {{
    {ResponseCode::SUCCESS, ResponseMessage::SUCCESS},
    // ...
}};
```

## Test Card Numbers

| Card | Account | Holder | Status |
|------|---------|--------|--------|
| 4111111111111111 | 1234567890123456 | JOHN SMITH | Active |
| 4222222222222222 | 2345678901234567 | MARY JOHNSON | Active |
| 4333333333333333 | 3456789012345678 | ROBERT WILLIAMS | Blocked |
| 4444444444444444 | 4567890123456789 | EMILY BROWN | Active |

Default PIN: First 4 digits of account number (e.g., 1234 for John Smith)

## Performance Considerations

From "Building Low Latency Applications with C++":

1. **No exceptions in hot path** - Result<T> pattern
2. **No virtual dispatch** - Policy-based design
3. **constexpr where possible** - Compile-time computation
4. **Move semantics** - Avoid unnecessary copies
5. **noexcept specifications** - Compiler optimizations
6. **Reader-writer locks** - Better concurrency

## Future Enhancements

- [ ] Add `TransactionService` with Builder pattern
- [ ] Implement `WithdrawalService` using Strategy pattern
- [ ] Add persistent storage (SQLite/PostgreSQL)
- [ ] Implement audit logging with RAII
- [ ] Add integration tests with mocked repositories
- [ ] CMake build system with Conan packages
