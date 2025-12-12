# CMakeLists.txt for ATM Banking System
# C++ translation of COBOL ATM system

cmake_minimum_required(VERSION 3.16)
project(ATMBankingSystem VERSION 1.0.0 LANGUAGES CXX)

# Require C++17 for std::optional, structured bindings, etc.
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Compiler warnings
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic)
elseif(MSVC)
    add_compile_options(/W4)
endif()

# Include directories
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)

# Main executable
add_executable(atm_system
    src/main.cpp
)

# Header files (for IDE support)
target_sources(atm_system PRIVATE
    include/Decimal.hpp
    include/Types.hpp
    include/Account.hpp
    include/Card.hpp
    include/Transaction.hpp
    include/DataStore.hpp
    include/PinValidator.hpp
    include/WithdrawalService.hpp
    include/TransactionLogger.hpp
    include/ATMController.hpp
)

# Platform-specific settings
if(WIN32)
    # Windows-specific
    target_compile_definitions(atm_system PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

# Install target
install(TARGETS atm_system DESTINATION bin)

# Print configuration summary
message(STATUS "")
message(STATUS "ATM Banking System Configuration:")
message(STATUS "  Version:      ${PROJECT_VERSION}")
message(STATUS "  C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "  Compiler:     ${CMAKE_CXX_COMPILER_ID}")
message(STATUS "  Build Type:   ${CMAKE_BUILD_TYPE}")
message(STATUS "")
