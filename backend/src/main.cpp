/*
 * ============================================================
 *  main.cpp
 *  Textile Production and Defect Monitoring System
 * ------------------------------------------------------------
 *  Entry point of the console application.
 *  Displays a unified menu and routes the user to the
 *  appropriate module: Production, Defect, Quality, Machine,
 *  Inventory, Analytics, or Report Generation.
 *
 *  Exception Handling:
 *    - Top-level try/catch in main() prevents uncaught
 *      exceptions from crashing the application.
 *    - Each load call is wrapped in try/catch with a clear
 *      error message so that one corrupted file does not
 *      prevent the other modules from loading.
 *    - Each save-on-exit call is wrapped in try/catch so
 *      that a failure saving one module does not prevent
 *      saving the others.
 *    - Menu input uses std::stoi with specific exception
 *      types (std::invalid_argument, std::out_of_range).
 *    - std::cin stream state is recovered after EOF or
 *      bad input using cin.clear() + cin.ignore().
 *    - Each menu action is wrapped in try/catch so that
 *      an error in one operation does not exit the program.
 * ============================================================
 */

#include <iostream>
#include <string>
#include <vector>
#include <limits>
#include <stdexcept>  // std::invalid_argument, std::out_of_range, std::exception

// Include module headers
#include "Production.h"
#include "Defect.h"
#include "QualityAnalysis.h"
#include "Machine.h"
#include "Inventory.h"
#include "Analytics.h"
#include "ReportGenerator.h"

// Paths to CSV data files (relative to where the program runs)
const std::string PRODUCTION_FILE = "backend/data/production.csv";
const std::string DEFECT_FILE     = "backend/data/defects.csv";
const std::string MACHINE_FILE    = "backend/data/machines.csv";

// ── Helper: print the main menu ─────────────────────────────
void displayMenu() {
    std::cout << "\n================================================\n";
    std::cout << "    Textile Production & Defect Monitoring\n";
    std::cout << "================================================\n";
    std::cout << "    --- Production Management ---\n";
    std::cout << "     1. Add Production\n";
    std::cout << "     2. View Production\n";
    std::cout << "     3. Search Production\n";
    std::cout << "    --- Defect Monitoring ---\n";
    std::cout << "     4. Add Defect\n";
    std::cout << "     5. View Defects\n";
    std::cout << "     6. Search Defects\n";
    std::cout << "    --- Quality Analysis ---\n";
    std::cout << "     7. Analyze Quality by Batch ID\n";
    std::cout << "     8. View Overall Quality Analysis\n";
    std::cout << "    --- Machine Management ---\n";
    std::cout << "     9. Add Machine\n";
    std::cout << "    10. View Machines\n";
    std::cout << "    11. Search Machine\n";
    std::cout << "    12. Update Machine Status\n";
    std::cout << "    13. Update Operating Hours\n";
    std::cout << "    --- Inventory Management ---\n";
    std::cout << "    14. View Total Inventory\n";
    std::cout << "    15. View Batch-wise Inventory\n";
    std::cout << "    16. Search Inventory by Batch ID\n";
    std::cout << "    --- Production Analytics ---\n";
    std::cout << "    17. View Production Analytics\n";
    std::cout << "    --- Report Generation ---\n";
    std::cout << "    18. Generate Production Report\n";
    std::cout << "    19. Generate Defect Report\n";
    std::cout << "    20. Generate Quality Report\n";
    std::cout << "    21. Generate Inventory Report\n";
    std::cout << "    22. Generate Machine Report\n";
    std::cout << "    23. Generate Overall Summary Report\n";
    std::cout << "    ---\n";
    std::cout << "    24. Exit\n";
    std::cout << "================================================\n";
    std::cout << "    Enter your choice: ";
}

// ── Main function ───────────────────────────────────────────
int main() {

    // ── Top-level try/catch — prevents any uncaught exception
    //    from terminating the application without a message.
    try {

        // ── Load saved data from CSV files ────────────────────
        // Each load call is wrapped individually so that a
        // corrupted file does not prevent the others from loading.

        std::vector<Production> productions;
        try {
            productions = loadFromFile(PRODUCTION_FILE);
        } catch (const std::exception& e) {
            std::cerr << "  [Warning] Could not load production records: "
                      << e.what() << "\n";
            std::cerr << "  Starting with empty production data.\n";
        }

        std::vector<Defect> defects;
        try {
            defects = loadDefectsFromFile(DEFECT_FILE);
        } catch (const std::exception& e) {
            std::cerr << "  [Warning] Could not load defect records: "
                      << e.what() << "\n";
            std::cerr << "  Starting with empty defect data.\n";
        }

        std::vector<Machine> machines;
        try {
            machines = loadMachinesFromFile(MACHINE_FILE);
        } catch (const std::exception& e) {
            std::cerr << "  [Warning] Could not load machine records: "
                      << e.what() << "\n";
            std::cerr << "  Starting with empty machine data.\n";
        }

        std::cout << "\n  [Info] Loaded " << productions.size()
                  << " production record(s), "
                  << defects.size() << " defect record(s), "
                  << machines.size() << " machine record(s).\n";

        // ── Main application loop ─────────────────────────────
        bool running = true;

        while (running) {
            displayMenu();

            std::string choiceStr;
            std::getline(std::cin, choiceStr);

            // Check for cin failure (e.g., EOF reached via Ctrl+Z/D)
            if (std::cin.fail()) {
                std::cin.clear();   // Reset the stream error state
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                std::cout << "\n  [Error] Input failure detected. Try again.\n";
                continue;
            }

            // Convert the user's input to an integer safely
            int choice = 0;
            try {
                choice = std::stoi(choiceStr);
            } catch (const std::invalid_argument&) {
                // The input string was not a number at all
                std::cout << "\n  [Error] \"" << choiceStr
                          << "\" is not a valid number. Please enter 1-24.\n";
                continue;
            } catch (const std::out_of_range&) {
                // The number was too large or small for an int
                std::cout << "\n  [Error] Number out of range. Please enter 1-24.\n";
                continue;
            }

            // ── Route to the selected action ──────────────────
            // Each case is wrapped in try/catch so that an error
            // in one operation does not crash the program — the
            // user is shown an error message and can try again.
            try {
                switch (choice) {

                    // ── Production Management ─────────────────────
                    case 1:
                        addProduction(productions, PRODUCTION_FILE);
                        break;

                    case 2:
                        viewProduction(productions);
                        break;

                    case 3:
                        searchProduction(productions);
                        break;

                    // ── Defect Monitoring ─────────────────────────
                    case 4:
                        addDefect(defects, productions, DEFECT_FILE);
                        break;

                    case 5:
                        viewDefects(defects);
                        break;

                    case 6:
                        searchDefects(defects);
                        break;

                    // ── Quality Analysis ──────────────────────────
                    case 7:
                        analyzeQualityByBatch(productions, defects);
                        break;

                    case 8:
                        viewOverallQuality(productions, defects);
                        break;

                    // ── Machine Management ────────────────────────
                    case 9:
                        addMachine(machines, MACHINE_FILE);
                        break;

                    case 10:
                        viewMachines(machines);
                        break;

                    case 11:
                        searchMachine(machines);
                        break;

                    case 12:
                        updateMachineStatus(machines, MACHINE_FILE);
                        break;

                    case 13:
                        updateOperatingHours(machines, MACHINE_FILE);
                        break;

                    // ── Inventory Management ──────────────────────
                    case 14:
                        viewTotalInventory(productions, defects);
                        break;

                    case 15:
                        viewBatchInventory(productions, defects);
                        break;

                    case 16:
                        searchInventoryByBatch(productions, defects);
                        break;

                    // ── Production Analytics ──────────────────────
                    case 17:
                        viewProductionAnalytics(productions, defects);
                        break;

                    // ── Report Generation ─────────────────────────
                    case 18:
                        generateProductionReport(productions);
                        break;

                    case 19:
                        generateDefectReport(defects);
                        break;

                    case 20:
                        generateQualityReport(productions, defects);
                        break;

                    case 21:
                        generateInventoryReport(productions, defects);
                        break;

                    case 22:
                        generateMachineReport(machines);
                        break;

                    case 23:
                        generateOverallSummary(productions, defects, machines);
                        break;

                    // ── Exit ──────────────────────────────────────
                    case 24: {
                        // Save all modules one last time before exiting.
                        // Each save is in its own try/catch so that a failure
                        // saving one module does not prevent the others.

                        try {
                            saveToFile(productions, PRODUCTION_FILE);
                        } catch (const std::exception& e) {
                            std::cerr << "  [Error] Failed to save production data: "
                                      << e.what() << "\n";
                        }

                        try {
                            saveDefectsToFile(defects, DEFECT_FILE);
                        } catch (const std::exception& e) {
                            std::cerr << "  [Error] Failed to save defect data: "
                                      << e.what() << "\n";
                        }

                        try {
                            saveMachinesToFile(machines, MACHINE_FILE);
                        } catch (const std::exception& e) {
                            std::cerr << "  [Error] Failed to save machine data: "
                                      << e.what() << "\n";
                        }

                        std::cout << "\n  Data saved. Goodbye!\n\n";
                        running = false;
                        break;
                    }

                    default:
                        std::cout << "\n  [Error] Invalid choice. "
                                  << "Please select 1 to 24.\n";
                        break;
                }

            } catch (const std::exception& e) {
                // Catches any exception that escaped from a module function.
                // The application continues running — the user can try again.
                std::cerr << "\n  [Error] An unexpected error occurred: "
                          << e.what() << "\n"
                          << "  The application will continue. Please try again.\n";
            } catch (...) {
                // Catches absolutely anything else (non-standard exceptions).
                std::cerr << "\n  [Error] An unknown error occurred.\n"
                          << "  The application will continue. Please try again.\n";
            }

        } // end while

    } catch (const std::exception& e) {
        // Top-level safety net: catches any exception that escaped
        // from the main loop itself (e.g., during initialisation).
        std::cerr << "\n  [Fatal Error] " << e.what() << "\n"
                  << "  The application must exit.\n";
        return 1;

    } catch (...) {
        // Final fallback for non-standard exceptions.
        std::cerr << "\n  [Fatal Error] An unknown error occurred.\n"
                  << "  The application must exit.\n";
        return 1;
    }

    return 0;
}
