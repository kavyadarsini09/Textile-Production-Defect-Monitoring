/*
 * ============================================================
 *  Production.cpp
 *  Textile Production and Defect Monitoring System
 * ------------------------------------------------------------
 *  Implements all member functions of the Production class
 *  and the free helper functions declared in Production.h.
 *
 *  Exception Handling:
 *    - std::invalid_argument / std::out_of_range for stod/stoi
 *    - try/catch around file-write operations
 *    - std::cin stream-state recovery after failed input
 *    - Clear, specific error messages for every failure
 * ============================================================
 */

#include "Production.h"

#include <iostream>
#include <iomanip>   // std::setw, std::left, std::fixed
#include <fstream>   // File read / write
#include <sstream>   // String stream for CSV parsing
#include <algorithm>  // std::any_of
#include <stdexcept>  // std::invalid_argument, std::out_of_range

// ════════════════════════════════════════════════════════════
//  CONSTRUCTORS
// ════════════════════════════════════════════════════════════

// Default constructor — initialises every field to safe defaults.
Production::Production()
    : batchId(""), fabricType(""), machineId(""),
      quantityMetres(0.0), productionDate("") {}

// Parameterised constructor — sets every field at once.
Production::Production(const std::string& batchId,
                       const std::string& fabricType,
                       const std::string& machineId,
                       double quantityMetres,
                       const std::string& productionDate)
    : batchId(batchId), fabricType(fabricType), machineId(machineId),
      quantityMetres(quantityMetres), productionDate(productionDate) {}

// ════════════════════════════════════════════════════════════
//  GETTERS
// ════════════════════════════════════════════════════════════

std::string Production::getBatchId()        const { return batchId; }
std::string Production::getFabricType()     const { return fabricType; }
std::string Production::getMachineId()      const { return machineId; }
double      Production::getQuantityMetres() const { return quantityMetres; }
std::string Production::getProductionDate() const { return productionDate; }

// ════════════════════════════════════════════════════════════
//  SETTERS
// ════════════════════════════════════════════════════════════

void Production::setBatchId(const std::string& id)    { batchId = id; }
void Production::setFabricType(const std::string& type){ fabricType = type; }
void Production::setMachineId(const std::string& id)   { machineId = id; }
void Production::setQuantityMetres(double qty)         { quantityMetres = qty; }
void Production::setProductionDate(const std::string& date) { productionDate = date; }

// ════════════════════════════════════════════════════════════
//  DISPLAY HELPER
// ════════════════════════════════════════════════════════════

// Prints one record as a neatly aligned table row.
void Production::displayRow() const {
    std::cout << "| " << std::left << std::setw(12) << batchId
              << "| " << std::left << std::setw(16) << fabricType
              << "| " << std::left << std::setw(12) << machineId
              << "| " << std::right << std::setw(10) << std::fixed
              << std::setprecision(2) << quantityMetres << " m"
              << " | " << std::left << std::setw(14) << productionDate
              << "|" << std::endl;
}

// ════════════════════════════════════════════════════════════
//  FILE I/O — SAVE
// ════════════════════════════════════════════════════════════

// Writes ALL records to the CSV file (overwrites previous contents).
// Format: BatchID,FabricType,MachineID,Quantity,Date
//
// Exception handling:
//   - Checks if the file opened successfully.
//   - Wraps write operations in try/catch to handle
//     unexpected I/O errors (e.g., disk full, permissions).
void saveToFile(const std::vector<Production>& records,
                const std::string& filename) {

    try {
        std::ofstream file(filename); // Open file for writing

        if (!file.is_open()) {
            std::cerr << "[Error] Could not open file for writing: "
                      << filename << std::endl;
            return;
        }

        // Write the CSV header row
        file << "BatchID,FabricType,MachineID,Quantity,Date\n";

        // Write each record as a comma-separated line
        for (const auto& rec : records) {
            file << rec.getBatchId()        << ","
                 << rec.getFabricType()     << ","
                 << rec.getMachineId()      << ","
                 << std::fixed << std::setprecision(2)
                 << rec.getQuantityMetres() << ","
                 << rec.getProductionDate() << "\n";
        }

        file.close();

    } catch (const std::exception& e) {
        // Catches any standard library exception during file write
        std::cerr << "[Error] Failed to save production records: "
                  << e.what() << std::endl;
    }
}

// ════════════════════════════════════════════════════════════
//  FILE I/O — LOAD
// ════════════════════════════════════════════════════════════

// Reads production.csv and returns a vector of Production objects.
// Skips the first line (header).  Silently returns an empty vector
// if the file does not exist yet.
//
// Exception handling:
//   - Uses specific catch blocks for std::invalid_argument
//     (non-numeric input) and std::out_of_range (number too large).
//   - Skips invalid rows with a warning instead of crashing.
std::vector<Production> loadFromFile(const std::string& filename) {

    std::vector<Production> records;
    std::ifstream file(filename); // Open file for reading

    if (!file.is_open()) {
        // File may not exist on first run — that is fine.
        return records;
    }

    std::string line;
    bool isHeader = true; // Flag to skip the first (header) line

    while (std::getline(file, line)) {
        // Skip the header row
        if (isHeader) {
            isHeader = false;
            continue;
        }

        // Skip empty lines
        if (line.empty()) continue;

        // Parse each comma-separated field using a stringstream
        std::stringstream ss(line);
        std::string batchId, fabricType, machineId, qtyStr, date;

        std::getline(ss, batchId,    ',');
        std::getline(ss, fabricType, ',');
        std::getline(ss, machineId,  ',');
        std::getline(ss, qtyStr,     ',');
        std::getline(ss, date,       ',');

        // Convert quantity string to double with specific exception types
        double qty = 0.0;
        try {
            qty = std::stod(qtyStr);
        } catch (const std::invalid_argument& e) {
            // The string could not be converted to a number at all
            std::cerr << "[Warning] Non-numeric quantity in CSV row — skipped. "
                      << "(Detail: " << e.what() << ")\n";
            continue;
        } catch (const std::out_of_range& e) {
            // The number is too large or too small for a double
            std::cerr << "[Warning] Quantity out of range in CSV row — skipped. "
                      << "(Detail: " << e.what() << ")\n";
            continue;
        }

        // Create a Production object and add it to the vector
        records.emplace_back(batchId, fabricType, machineId, qty, date);
    }

    file.close();
    return records;
}

// ════════════════════════════════════════════════════════════
//  ADD PRODUCTION
// ════════════════════════════════════════════════════════════

// Interactively collects production details from the user,
// validates input, and appends the new record to the vector
// and to the CSV file.
//
// Exception handling:
//   - Wraps the entire function body in try/catch so that
//     any unexpected error is caught and reported cleanly.
//   - Uses specific catch blocks for stod conversion.
//   - Recovers from std::cin failures (EOF, bad stream state).
void addProduction(std::vector<Production>& records,
                   const std::string& filename) {

    try {
        std::string batchId, fabricType, machineId, date;
        double quantity = 0.0;

        std::cout << "\n===== Add New Production Record =====\n\n";

        // ── Batch ID ──────────────────────────────────────────
        std::cout << "  Enter Batch ID    : ";
        std::getline(std::cin, batchId);

        // Check for cin failure (e.g., EOF reached)
        if (std::cin.fail()) {
            std::cin.clear();   // Reset the stream error state
            std::cout << "\n  [Error] Input stream failure. Operation cancelled.\n";
            return;
        }

        // Check for empty input
        if (batchId.empty()) {
            std::cout << "\n  [Error] Batch ID cannot be empty.\n";
            return;
        }

        // Check for duplicate Batch ID
        bool duplicate = std::any_of(
            records.begin(), records.end(),
            [&batchId](const Production& rec) {
                return rec.getBatchId() == batchId;
            }
        );

        if (duplicate) {
            std::cout << "\n  [Error] Batch ID \"" << batchId
                      << "\" already exists. Duplicate entries are not allowed.\n";
            return;
        }

        // ── Fabric Type ───────────────────────────────────────
        std::cout << "  Enter Fabric Type : ";
        std::getline(std::cin, fabricType);

        if (fabricType.empty()) {
            std::cout << "\n  [Error] Fabric Type cannot be empty.\n";
            return;
        }

        // ── Machine ID ────────────────────────────────────────
        std::cout << "  Enter Machine ID  : ";
        std::getline(std::cin, machineId);

        if (machineId.empty()) {
            std::cout << "\n  [Error] Machine ID cannot be empty.\n";
            return;
        }

        // ── Quantity (metres) ─────────────────────────────────
        std::cout << "  Enter Quantity (m): ";
        std::string qtyInput;
        std::getline(std::cin, qtyInput);

        try {
            quantity = std::stod(qtyInput);
        } catch (const std::invalid_argument&) {
            std::cout << "\n  [Error] Invalid number entered for quantity.\n";
            return;
        } catch (const std::out_of_range&) {
            std::cout << "\n  [Error] Quantity value is out of range.\n";
            return;
        }

        // Validate: quantity must be greater than zero
        if (quantity <= 0) {
            std::cout << "\n  [Error] Quantity must be greater than zero.\n";
            return;
        }

        // ── Production Date ───────────────────────────────────
        std::cout << "  Enter Date (YYYY-MM-DD): ";
        std::getline(std::cin, date);

        if (date.empty()) {
            std::cout << "\n  [Error] Production Date cannot be empty.\n";
            return;
        }

        // ── Create the record and persist ─────────────────────
        Production newRecord(batchId, fabricType, machineId, quantity, date);
        records.push_back(newRecord);

        // Save the entire vector to the CSV (keeps data consistent)
        saveToFile(records, filename);

        std::cout << "\n  [Success] Production record added and saved.\n";

    } catch (const std::exception& e) {
        // Top-level safety net: catches any unexpected standard exception
        std::cerr << "\n  [Error] Unexpected error in addProduction: "
                  << e.what() << "\n";
    }
}

// ════════════════════════════════════════════════════════════
//  VIEW ALL PRODUCTION RECORDS
// ════════════════════════════════════════════════════════════

// Prints every record in the vector as a formatted table.
void viewProduction(const std::vector<Production>& records) {

    std::cout << "\n===== All Production Records =====\n\n";

    if (records.empty()) {
        std::cout << "  No records found.\n";
        return;
    }

    // Table header
    std::string separator(74, '-');
    std::cout << separator << std::endl;
    std::cout << "| " << std::left << std::setw(12) << "Batch ID"
              << "| " << std::left << std::setw(16) << "Fabric Type"
              << "| " << std::left << std::setw(12) << "Machine ID"
              << "| " << std::right << std::setw(13) << "Quantity"
              << " | " << std::left << std::setw(14) << "Date"
              << "|" << std::endl;
    std::cout << separator << std::endl;

    // Print each record row
    for (const auto& rec : records) {
        rec.displayRow();
    }

    std::cout << separator << std::endl;
    std::cout << "  Total records: " << records.size() << std::endl;
}

// ════════════════════════════════════════════════════════════
//  SEARCH PRODUCTION BY BATCH ID
// ════════════════════════════════════════════════════════════

// Asks the user for a Batch ID, then searches the vector.
// Displays the matching record if found, or an error message.
void searchProduction(const std::vector<Production>& records) {

    std::cout << "\n===== Search Production Record =====\n\n";

    std::string searchId;
    std::cout << "  Enter Batch ID to search: ";
    std::getline(std::cin, searchId);

    if (searchId.empty()) {
        std::cout << "\n  [Error] Batch ID cannot be empty.\n";
        return;
    }

    // Linear search through the vector
    bool found = false;
    for (const auto& rec : records) {
        if (rec.getBatchId() == searchId) {
            // Print a mini-table with just the matching record
            std::string separator(74, '-');
            std::cout << "\n  [Found] Record details:\n\n";
            std::cout << separator << std::endl;
            std::cout << "| " << std::left << std::setw(12) << "Batch ID"
                      << "| " << std::left << std::setw(16) << "Fabric Type"
                      << "| " << std::left << std::setw(12) << "Machine ID"
                      << "| " << std::right << std::setw(13) << "Quantity"
                      << " | " << std::left << std::setw(14) << "Date"
                      << "|" << std::endl;
            std::cout << separator << std::endl;
            rec.displayRow();
            std::cout << separator << std::endl;
            found = true;
            break; // Batch IDs are unique, so stop after first match
        }
    }

    if (!found) {
        std::cout << "\n  [Not Found] No record with Batch ID \""
                  << searchId << "\".\n";
    }
}
