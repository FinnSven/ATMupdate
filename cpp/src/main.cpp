/**
 * @file main.cpp
 * @brief ATM System Entry Point
 *
 * This is the C++ equivalent of the COBOL ATM-MAIN.cbl program.
 * It creates and runs the ATM controller.
 *
 * Translation from COBOL:
 *   IDENTIFICATION DIVISION.
 *   PROGRAM-ID. ATM-MAIN.
 *   ...
 *   PROCEDURE DIVISION.
 *       PERFORM 0000-MAIN-CONTROL.
 *       STOP RUN.
 *
 * Build and run:
 *   mkdir build && cd build
 *   cmake ..
 *   make
 *   ./atm_system
 */

#include "ATMController.hpp"
#include <iostream>
#include <exception>

int main() {
    try {
        std::cout << "ATM System Starting...\n";
        std::cout << "======================\n\n";

        // Create and run ATM controller
        // This is equivalent to COBOL's CALL 'ATM-MAIN'
        atm::ATMController controller;
        controller.run();

        return 0;

    } catch (const std::exception& e) {
        // COBOL equivalent: 9500-FATAL-ERROR paragraph
        std::cerr << "\n*** FATAL ERROR ***\n";
        std::cerr << "Error: " << e.what() << "\n";
        std::cerr << "SYSTEM SHUTTING DOWN\n";
        return 1;
    }
}
