/*
 * ============================================================
 *  Defect.cpp
 *  Textile Production and Defect Monitoring System
 * ------------------------------------------------------------
 *  Implements all member functions of the Defect class
 *  and the free helper functions declared in Defect.h.
 *
 *  Validation rules enforced here:
 *    - Defect ID must be unique.
 *    - Batch ID must exist in the production records.
 *    - Defective metres must be > 0.
 *    - Total defective metres for a batch must not exceed
 *      that batch's production quantity.
 *    - Severity must be "Low", "Medium" or "High".
 *    - No field may be empty.
 *
 *  Exception Handling:
 *    - std::invalid_argument / std::out_of_range for stod
 *    - try/catch around file-write operations
 *    - std::cin stream-state recovery after failed input
 *    - Top-level safety net in addDefect()
 * ============================================================
 */

#include "Defect.h"

#include <iostream>
#include <iomanip>   // std::setw, std::left, std::fixed
#include <fstream>   // File read / write
#include <sstream>   // String stream for CSV parsing
#include <algorithm>  // std::any_of, std::find_if
#include <stdexcept>  // std::invalid_argument, std::out_of_range

// ════════════════════════════════════════════════════════════
//  CONSTRUCTORS
// ════════════════════════════════════════════════════════════

// Default constructor — initialises every field to safe defaults.
Defect::Defect()
    : defectId(""), batchId(""), defectType(""),
      defectiveMetres(0.0), severity(""), description("") {}

// Parameterised constructor — sets every field at once.
Defect::Defect(const std::string& defectId,
               const std::string& batchId,
               const std::string& defectType,
               double defectiveMetres,
               const std::string& severity,
               const std::string& description)
    : defectId(defectId), batchId(batchId), defectType(defectType),
      defectiveMetres(defectiveMetres), severity(severity),
      description(description) {}

// ════════════════════════════════════════════════════════════
//  GETTERS
// ════════════════════════════════════════════════════════════

std::string Defect::getDefectId()        const { return defectId; }
std::string Defect::getBatchId()         const { return batchId; }
std::string Defect::getDefectType()      const { return defectType; }
double      Defect::getDefectiveMetres() const { return defectiveMetres; }
std::string Defect::getSeverity()        const { return severity; }
std::string Defect::getDescription()     const { return description; }

// ════════════════════════════════════════════════════════════
//  SETTERS
// ════════════════════════════════════════════════════════════

void Defect::setDefectId(const std::string& id)      { defectId = id; }
void Defect::setBatchId(const std::string& id)        { batchId = id; }
void Defect::setDefectType(const std::string& type)   { defectType = type; }
void Defect::setDefectiveMetres(double metres)         { defectiveMetres = metres; }
void Defect::setSeverity(const std::string& sev)       { severity = sev; }
void Defect::setDescription(const std::string& desc)   { description = desc; }

// ════════════════════════════════════════════════════════════
//  DISPLAY HELPER
// ════════════════════════════════════════════════════════════

// Prints one defect record as a neatly aligned table row.
void Defect::displayRow() const {
    std::cout << "| " << std::left << std::setw(10) << defectId
              << "| " << std::left << std::setw(10) << batchId
              << "| " << std::left << std::setw(14) << defectType
              << "| " << std::right << std::setw(10) << std::fixed
              << std::setprecision(2) << defectiveMetres << " m"
              << " | " << std::left << std::setw(8)  << severity
              << "| " << std::left << std::setw(22) << description
              << "|" << std::endl;
}

// ════════════════════════════════════════════════════════════
//  FILE I/O — SAVE
// ════════════════════════════════════════════════════════════

// Writes ALL defect records to the CSV file (overwrites previous contents).
// Format: DefectID,BatchID,DefectType,DefectiveMetres,Severity,Description
//
// Exception handling:
//   - try/catch wraps the entire write operation to handle
//     unexpected I/O errors (disk full, permission denied).
void saveDefectsToFile(const std::vector<Defect>& defects,
                       const std::string& filename) {

    try {
        std::ofstream file(filename); // Open file for writing

        if (!file.is_open()) {
            std::cerr << "[Error] Could not open file for writing: "
                      << filename << std::endl;
            return;
        }

        // Write the CSV header row
        file << "DefectID,BatchID,DefectType,DefectiveMetres,Severity,Description\n";

        // Write each record as a comma-separated line
        for (const auto& rec : defects) {
            file << rec.getDefectId()        << ","
                 << rec.getBatchId()         << ","
                 << rec.getDefectType()      << ","
                 << std::fixed << std::setprecision(2)
                 << rec.getDefectiveMetres() << ","
                 << rec.getSeverity()        << ","
                 << rec.getDescription()     << "\n";
        }

        file.close();

    } catch (const std::exception& e) {
        std::cerr << "[Error] Failed to save defect records: "
                  << e.what() << std::endl;
    }
}

// ════════════════════════════════════════════════════════════
//  FILE I/O — LOAD
// ════════════════════════════════════════════════════════════

// Reads defects.csv and returns a vector of Defect objects.
// Skips the first line (header).  Silently returns an empty vector
// if the file does not exist yet.
//
// Exception handling:
//   - Uses specific catch blocks for std::invalid_argument
//     and std::out_of_range on stod conversion.
std::vector<Defect> loadDefectsFromFile(const std::string& filename) {

    std::vector<Defect> defects;
    std::ifstream file(filename); // Open file for reading

    if (!file.is_open()) {
        // File may not exist on first run — that is fine.
        return defects;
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

        // Parse each comma-separated field using a stringstream.
        std::stringstream ss(line);
        std::string defectId, batchId, defectType, metresStr, severity, description;

        std::getline(ss, defectId,    ',');
        std::getline(ss, batchId,     ',');
        std::getline(ss, defectType,  ',');
        std::getline(ss, metresStr,   ',');
        std::getline(ss, severity,    ',');
        std::getline(ss, description);   // rest of line = description

        // Convert metres string to double with specific exception handling
        double metres = 0.0;
        try {
            metres = std::stod(metresStr);
        } catch (const std::invalid_argument& e) {
            std::cerr << "[Warning] Non-numeric defective metres in CSV row — skipped. "
                      << "(Detail: " << e.what() << ")\n";
            continue;
        } catch (const std::out_of_range& e) {
            std::cerr << "[Warning] Defective metres out of range in CSV row — skipped. "
                      << "(Detail: " << e.what() << ")\n";
            continue;
        }

        // Create a Defect object and add it to the vector
        defects.emplace_back(defectId, batchId, defectType,
                             metres, severity, description);
    }

    file.close();
    return defects;
}

// ════════════════════════════════════════════════════════════
//  HELPER: Total defective metres already logged for a batch
// ════════════════════════════════════════════════════════════

// Sums up defectiveMetres for every existing defect record
// that shares the given batchId.
static double totalDefectiveForBatch(const std::vector<Defect>& defects,
                                     const std::string& batchId) {
    double total = 0.0;
    for (const auto& d : defects) {
        if (d.getBatchId() == batchId) {
            total += d.getDefectiveMetres();
        }
    }
    return total;
}

// ════════════════════════════════════════════════════════════
//  ADD DEFECT
// ════════════════════════════════════════════════════════════

// Interactively collects defect details from the user,
// validates every field (including cross-checks against the
// production records), and appends the new record to the
// vector and to the CSV file.
//
// Exception handling:
//   - Wraps the entire function in try/catch as a safety net.
//   - Uses specific catch blocks for stod conversion.
//   - Recovers from cin failures.
void addDefect(std::vector<Defect>& defects,
               const std::vector<Production>& productions,
               const std::string& filename) {

    try {
        std::string defectId, batchId, defectType, severity, description;
        double defectiveMetres = 0.0;

        std::cout << "\n===== Add New Defect Record =====\n\n";

        // ── Defect ID ─────────────────────────────────────────
        std::cout << "  Enter Defect ID     : ";
        std::getline(std::cin, defectId);

        // Check for cin failure (e.g., EOF reached)
        if (std::cin.fail()) {
            std::cin.clear();
            std::cout << "\n  [Error] Input stream failure. Operation cancelled.\n";
            return;
        }

        if (defectId.empty()) {
            std::cout << "\n  [Error] Defect ID cannot be empty.\n";
            return;
        }

        // Check for duplicate Defect ID
        bool duplicate = std::any_of(
            defects.begin(), defects.end(),
            [&defectId](const Defect& rec) {
                return rec.getDefectId() == defectId;
            }
        );

        if (duplicate) {
            std::cout << "\n  [Error] Defect ID \"" << defectId
                      << "\" already exists. Duplicate entries are not allowed.\n";
            return;
        }

        // ── Batch ID ──────────────────────────────────────────
        std::cout << "  Enter Batch ID      : ";
        std::getline(std::cin, batchId);

        if (batchId.empty()) {
            std::cout << "\n  [Error] Batch ID cannot be empty.\n";
            return;
        }

        // Validate: Batch ID must exist in the production records.
        auto prodIt = std::find_if(
            productions.begin(), productions.end(),
            [&batchId](const Production& p) {
                return p.getBatchId() == batchId;
            }
        );

        if (prodIt == productions.end()) {
            std::cout << "\n  [Error] Batch ID \"" << batchId
                      << "\" does not exist in production records.\n"
                      << "  Please add the production batch first.\n";
            return;
        }

        // Store the production quantity for this batch
        double productionQty = prodIt->getQuantityMetres();

        // ── Defect Type ───────────────────────────────────────
        std::cout << "  Enter Defect Type   : ";
        std::getline(std::cin, defectType);

        if (defectType.empty()) {
            std::cout << "\n  [Error] Defect Type cannot be empty.\n";
            return;
        }

        // ── Defective Metres ──────────────────────────────────
        std::cout << "  Enter Defective (m) : ";
        std::string metresInput;
        std::getline(std::cin, metresInput);

        try {
            defectiveMetres = std::stod(metresInput);
        } catch (const std::invalid_argument&) {
            std::cout << "\n  [Error] Invalid number entered for defective metres.\n";
            return;
        } catch (const std::out_of_range&) {
            std::cout << "\n  [Error] Defective metres value is out of range.\n";
            return;
        }

        // Validate: must be greater than zero
        if (defectiveMetres <= 0) {
            std::cout << "\n  [Error] Defective metres must be greater than zero.\n";
            return;
        }

        // Validate: total defective metres for this batch must not
        // exceed the batch's production quantity.
        double alreadyDefective = totalDefectiveForBatch(defects, batchId);

        if (alreadyDefective + defectiveMetres > productionQty) {
            std::cout << "\n  [Error] Cannot add " << std::fixed
                      << std::setprecision(2) << defectiveMetres << " m of defects.\n"
                      << "  Batch \"" << batchId << "\" produced "
                      << productionQty << " m, with "
                      << alreadyDefective << " m already defective.\n"
                      << "  Remaining capacity: "
                      << (productionQty - alreadyDefective) << " m.\n";
            return;
        }

        // ── Severity ──────────────────────────────────────────
        std::cout << "  Enter Severity (Low/Medium/High): ";
        std::getline(std::cin, severity);

        // Validate: must be exactly Low, Medium or High
        if (severity != "Low" && severity != "Medium" && severity != "High") {
            std::cout << "\n  [Error] Severity must be \"Low\", \"Medium\" or \"High\".\n";
            return;
        }

        // ── Description ───────────────────────────────────────
        std::cout << "  Enter Description   : ";
        std::getline(std::cin, description);

        if (description.empty()) {
            std::cout << "\n  [Error] Description cannot be empty.\n";
            return;
        }

        // ── Create the record and persist ─────────────────────
        Defect newRecord(defectId, batchId, defectType,
                         defectiveMetres, severity, description);
        defects.push_back(newRecord);

        // Save the entire vector to the CSV (keeps data consistent)
        saveDefectsToFile(defects, filename);

        std::cout << "\n  [Success] Defect record added and saved.\n";

    } catch (const std::exception& e) {
        // Top-level safety net: catches any unexpected standard exception
        std::cerr << "\n  [Error] Unexpected error in addDefect: "
                  << e.what() << "\n";
    }
}

// ════════════════════════════════════════════════════════════
//  VIEW ALL DEFECT RECORDS
// ════════════════════════════════════════════════════════════

// Prints every defect record in the vector as a formatted table.
void viewDefects(const std::vector<Defect>& defects) {

    std::cout << "\n===== All Defect Records =====\n\n";

    if (defects.empty()) {
        std::cout << "  No defect records found.\n";
        return;
    }

    // Table header
    std::string separator(86, '-');
    std::cout << separator << std::endl;
    std::cout << "| " << std::left << std::setw(10) << "Defect ID"
              << "| " << std::left << std::setw(10) << "Batch ID"
              << "| " << std::left << std::setw(14) << "Defect Type"
              << "| " << std::right << std::setw(13) << "Defective m"
              << " | " << std::left << std::setw(8)  << "Severity"
              << "| " << std::left << std::setw(22) << "Description"
              << "|" << std::endl;
    std::cout << separator << std::endl;

    // Print each defect row
    for (const auto& rec : defects) {
        rec.displayRow();
    }

    std::cout << separator << std::endl;
    std::cout << "  Total defect records: " << defects.size() << std::endl;
}

// ════════════════════════════════════════════════════════════
//  SEARCH DEFECTS BY BATCH ID
// ════════════════════════════════════════════════════════════

// Asks the user for a Batch ID, then displays ALL defect
// records linked to that batch.  A single batch can have
// multiple defects, so we do not stop after the first match.
void searchDefects(const std::vector<Defect>& defects) {

    std::cout << "\n===== Search Defect Records =====\n\n";

    std::string searchId;
    std::cout << "  Enter Batch ID to search: ";
    std::getline(std::cin, searchId);

    if (searchId.empty()) {
        std::cout << "\n  [Error] Batch ID cannot be empty.\n";
        return;
    }

    // Collect all defects that match the given Batch ID
    std::vector<Defect> matches;
    for (const auto& rec : defects) {
        if (rec.getBatchId() == searchId) {
            matches.push_back(rec);
        }
    }

    if (matches.empty()) {
        std::cout << "\n  [Not Found] No defect records for Batch ID \""
                  << searchId << "\".\n";
        return;
    }

    // Print the matching records in a table
    std::string separator(86, '-');
    std::cout << "\n  [Found] " << matches.size()
              << " defect record(s) for Batch ID \"" << searchId << "\":\n\n";
    std::cout << separator << std::endl;
    std::cout << "| " << std::left << std::setw(10) << "Defect ID"
              << "| " << std::left << std::setw(10) << "Batch ID"
              << "| " << std::left << std::setw(14) << "Defect Type"
              << "| " << std::right << std::setw(13) << "Defective m"
              << " | " << std::left << std::setw(8)  << "Severity"
              << "| " << std::left << std::setw(22) << "Description"
              << "|" << std::endl;
    std::cout << separator << std::endl;

    for (const auto& rec : matches) {
        rec.displayRow();
    }

    std::cout << separator << std::endl;
}
