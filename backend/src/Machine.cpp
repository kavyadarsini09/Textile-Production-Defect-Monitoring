/*
 * ============================================================
 *  Machine.cpp
 *  Textile Production and Defect Monitoring System
 * ------------------------------------------------------------
 *  Implements all member functions of the Machine class
 *  and the free helper functions declared in Machine.h.
 *
 *  Validation rules enforced here:
 *    - Machine ID must be unique.
 *    - Machine Type cannot be empty.
 *    - Status must be "Running", "Idle" or "Maintenance".
 *    - Operating hours cannot be negative.
 *    - Missing / empty CSV files are handled gracefully.
 *
 *  Exception Handling:
 *    - std::invalid_argument / std::out_of_range for stod
 *    - try/catch around file-write operations
 *    - std::cin stream-state recovery after failed input
 *    - Top-level safety nets in interactive functions
 * ============================================================
 */

#include "Machine.h"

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
Machine::Machine()
    : machineId(""), machineType(""), status("Idle"),
      operatingHours(0.0) {}

// Parameterised constructor — sets every field at once.
Machine::Machine(const std::string& machineId,
                 const std::string& machineType,
                 const std::string& status,
                 double operatingHours)
    : machineId(machineId), machineType(machineType),
      status(status), operatingHours(operatingHours) {}

// ════════════════════════════════════════════════════════════
//  GETTERS
// ════════════════════════════════════════════════════════════

std::string Machine::getMachineId()      const { return machineId; }
std::string Machine::getMachineType()    const { return machineType; }
std::string Machine::getStatus()         const { return status; }
double      Machine::getOperatingHours() const { return operatingHours; }

// ════════════════════════════════════════════════════════════
//  SETTERS
// ════════════════════════════════════════════════════════════

void Machine::setMachineId(const std::string& id)    { machineId = id; }
void Machine::setMachineType(const std::string& type) { machineType = type; }
void Machine::setStatus(const std::string& st)        { status = st; }
void Machine::setOperatingHours(double hours)          { operatingHours = hours; }

// ════════════════════════════════════════════════════════════
//  DISPLAY HELPER
// ════════════════════════════════════════════════════════════

// Prints one machine record as a neatly aligned table row.
void Machine::displayRow() const {
    std::cout << "| " << std::left  << std::setw(12) << machineId
              << "| " << std::left  << std::setw(20) << machineType
              << "| " << std::left  << std::setw(14) << status
              << "| " << std::right << std::setw(10) << std::fixed
              << std::setprecision(1) << operatingHours << " hrs"
              << " |" << std::endl;
}

// ════════════════════════════════════════════════════════════
//  HELPER: Validate status string
// ════════════════════════════════════════════════════════════

// Returns true if the status is one of the three allowed values.
static bool isValidStatus(const std::string& st) {
    return (st == "Running" || st == "Idle" || st == "Maintenance");
}

// ════════════════════════════════════════════════════════════
//  HELPER: Print machine table header & separator
// ════════════════════════════════════════════════════════════

static void printMachineTableHeader() {
    std::string separator(66, '-');
    std::cout << separator << std::endl;
    std::cout << "| " << std::left  << std::setw(12) << "Machine ID"
              << "| " << std::left  << std::setw(20) << "Machine Type"
              << "| " << std::left  << std::setw(14) << "Status"
              << "| " << std::right << std::setw(14) << "Op. Hours"
              << " |" << std::endl;
    std::cout << separator << std::endl;
}

static void printMachineTableFooter() {
    std::string separator(66, '-');
    std::cout << separator << std::endl;
}

// ════════════════════════════════════════════════════════════
//  FILE I/O — SAVE
// ════════════════════════════════════════════════════════════

// Writes ALL machine records to the CSV file (overwrites).
// Format: MachineID,MachineType,Status,OperatingHours
//
// Exception handling:
//   - try/catch wraps the entire write to handle I/O errors.
void saveMachinesToFile(const std::vector<Machine>& machines,
                        const std::string& filename) {

    try {
        std::ofstream file(filename); // Open file for writing

        if (!file.is_open()) {
            std::cerr << "[Error] Could not open file for writing: "
                      << filename << std::endl;
            return;
        }

        // Write the CSV header row
        file << "MachineID,MachineType,Status,OperatingHours\n";

        // Write each record as a comma-separated line
        for (const auto& m : machines) {
            file << m.getMachineId()      << ","
                 << m.getMachineType()    << ","
                 << m.getStatus()         << ","
                 << std::fixed << std::setprecision(1)
                 << m.getOperatingHours() << "\n";
        }

        file.close();

    } catch (const std::exception& e) {
        std::cerr << "[Error] Failed to save machine records: "
                  << e.what() << std::endl;
    }
}

// ════════════════════════════════════════════════════════════
//  FILE I/O — LOAD
// ════════════════════════════════════════════════════════════

// Reads machines.csv and returns a vector of Machine objects.
// Skips the first line (header).  Silently returns an empty
// vector if the file does not exist yet.
//
// Exception handling:
//   - Uses specific catch blocks for stod conversion.
std::vector<Machine> loadMachinesFromFile(const std::string& filename) {

    std::vector<Machine> machines;
    std::ifstream file(filename); // Open file for reading

    if (!file.is_open()) {
        // File may not exist on first run — that is fine.
        return machines;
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

        // Parse each comma-separated field
        std::stringstream ss(line);
        std::string machineId, machineType, status, hoursStr;

        std::getline(ss, machineId,   ',');
        std::getline(ss, machineType, ',');
        std::getline(ss, status,      ',');
        std::getline(ss, hoursStr,    ',');

        // Convert hours string to double with specific exception handling
        double hours = 0.0;
        try {
            hours = std::stod(hoursStr);
        } catch (const std::invalid_argument& e) {
            std::cerr << "[Warning] Non-numeric operating hours in CSV row — skipped. "
                      << "(Detail: " << e.what() << ")\n";
            continue;
        } catch (const std::out_of_range& e) {
            std::cerr << "[Warning] Operating hours out of range in CSV row — skipped. "
                      << "(Detail: " << e.what() << ")\n";
            continue;
        }

        machines.emplace_back(machineId, machineType, status, hours);
    }

    file.close();
    return machines;
}

// ════════════════════════════════════════════════════════════
//  ADD MACHINE
// ════════════════════════════════════════════════════════════

// Interactively collects machine details from the user,
// validates every field, and appends the new record to
// the vector and to the CSV file.
//
// Exception handling:
//   - Wraps the entire function in try/catch as a safety net.
//   - Uses specific catch blocks for stod conversion.
//   - Recovers from cin failures.
void addMachine(std::vector<Machine>& machines,
                const std::string& filename) {

    try {
        std::string machineId, machineType, status;
        double operatingHours = 0.0;

        std::cout << "\n===== Add New Machine =====\n\n";

        // ── Machine ID ────────────────────────────────────────
        std::cout << "  Enter Machine ID       : ";
        std::getline(std::cin, machineId);

        // Check for cin failure (e.g., EOF reached)
        if (std::cin.fail()) {
            std::cin.clear();
            std::cout << "\n  [Error] Input stream failure. Operation cancelled.\n";
            return;
        }

        if (machineId.empty()) {
            std::cout << "\n  [Error] Machine ID cannot be empty.\n";
            return;
        }

        // Check for duplicate Machine ID
        bool duplicate = std::any_of(
            machines.begin(), machines.end(),
            [&machineId](const Machine& m) {
                return m.getMachineId() == machineId;
            }
        );

        if (duplicate) {
            std::cout << "\n  [Error] Machine ID \"" << machineId
                      << "\" already exists. Duplicate entries are not allowed.\n";
            return;
        }

        // ── Machine Type ──────────────────────────────────────
        std::cout << "  Enter Machine Type     : ";
        std::getline(std::cin, machineType);

        if (machineType.empty()) {
            std::cout << "\n  [Error] Machine Type cannot be empty.\n";
            return;
        }

        // ── Status ────────────────────────────────────────────
        std::cout << "  Enter Status (Running/Idle/Maintenance): ";
        std::getline(std::cin, status);

        if (!isValidStatus(status)) {
            std::cout << "\n  [Error] Status must be \"Running\", "
                      << "\"Idle\" or \"Maintenance\".\n";
            return;
        }

        // ── Operating Hours ───────────────────────────────────
        std::cout << "  Enter Operating Hours  : ";
        std::string hoursInput;
        std::getline(std::cin, hoursInput);

        try {
            operatingHours = std::stod(hoursInput);
        } catch (const std::invalid_argument&) {
            std::cout << "\n  [Error] Invalid number entered for operating hours.\n";
            return;
        } catch (const std::out_of_range&) {
            std::cout << "\n  [Error] Operating hours value is out of range.\n";
            return;
        }

        // Validate: operating hours cannot be negative
        if (operatingHours < 0) {
            std::cout << "\n  [Error] Operating hours cannot be negative.\n";
            return;
        }

        // ── Create the record and persist ─────────────────────
        Machine newMachine(machineId, machineType, status, operatingHours);
        machines.push_back(newMachine);

        saveMachinesToFile(machines, filename);

        std::cout << "\n  [Success] Machine record added and saved.\n";

    } catch (const std::exception& e) {
        std::cerr << "\n  [Error] Unexpected error in addMachine: "
                  << e.what() << "\n";
    }
}

// ════════════════════════════════════════════════════════════
//  VIEW ALL MACHINES
// ════════════════════════════════════════════════════════════

// Prints every machine record in the vector as a formatted table.
void viewMachines(const std::vector<Machine>& machines) {

    std::cout << "\n===== All Machine Records =====\n\n";

    if (machines.empty()) {
        std::cout << "  No machine records found.\n";
        return;
    }

    printMachineTableHeader();

    for (const auto& m : machines) {
        m.displayRow();
    }

    printMachineTableFooter();
    std::cout << "  Total machines: " << machines.size() << std::endl;
}

// ════════════════════════════════════════════════════════════
//  SEARCH MACHINE BY MACHINE ID
// ════════════════════════════════════════════════════════════

// Asks the user for a Machine ID and displays the matching
// record if found, or an error message otherwise.
void searchMachine(const std::vector<Machine>& machines) {

    std::cout << "\n===== Search Machine =====\n\n";

    std::string searchId;
    std::cout << "  Enter Machine ID to search: ";
    std::getline(std::cin, searchId);

    if (searchId.empty()) {
        std::cout << "\n  [Error] Machine ID cannot be empty.\n";
        return;
    }

    // Linear search through the vector
    for (const auto& m : machines) {
        if (m.getMachineId() == searchId) {
            std::cout << "\n  [Found] Machine details:\n\n";
            printMachineTableHeader();
            m.displayRow();
            printMachineTableFooter();
            return; // Machine IDs are unique — stop after first match
        }
    }

    std::cout << "\n  [Not Found] No machine with ID \""
              << searchId << "\".\n";
}

// ════════════════════════════════════════════════════════════
//  UPDATE MACHINE STATUS
// ════════════════════════════════════════════════════════════

// Finds a machine by ID, shows its current status, and lets
// the user change it to Running, Idle or Maintenance.
//
// Exception handling:
//   - Wraps in try/catch as a safety net.
void updateMachineStatus(std::vector<Machine>& machines,
                         const std::string& filename) {

    try {
        std::cout << "\n===== Update Machine Status =====\n\n";

        std::string searchId;
        std::cout << "  Enter Machine ID: ";
        std::getline(std::cin, searchId);

        if (searchId.empty()) {
            std::cout << "\n  [Error] Machine ID cannot be empty.\n";
            return;
        }

        // Find the machine in the vector (non-const iterator for update)
        auto it = std::find_if(
            machines.begin(), machines.end(),
            [&searchId](const Machine& m) {
                return m.getMachineId() == searchId;
            }
        );

        if (it == machines.end()) {
            std::cout << "\n  [Not Found] No machine with ID \""
                      << searchId << "\".\n";
            return;
        }

        // Show current status
        std::cout << "  Current Status : " << it->getStatus() << "\n";
        std::cout << "  New Status (Running/Idle/Maintenance): ";

        std::string newStatus;
        std::getline(std::cin, newStatus);

        if (!isValidStatus(newStatus)) {
            std::cout << "\n  [Error] Status must be \"Running\", "
                      << "\"Idle\" or \"Maintenance\".\n";
            return;
        }

        // Apply the update
        it->setStatus(newStatus);
        saveMachinesToFile(machines, filename);

        std::cout << "\n  [Success] Machine \"" << searchId
                  << "\" status updated to \"" << newStatus << "\".\n";

    } catch (const std::exception& e) {
        std::cerr << "\n  [Error] Unexpected error in updateMachineStatus: "
                  << e.what() << "\n";
    }
}

// ════════════════════════════════════════════════════════════
//  UPDATE OPERATING HOURS
// ════════════════════════════════════════════════════════════

// Finds a machine by ID, shows its current operating hours,
// and lets the user set a new value.
//
// Exception handling:
//   - Wraps in try/catch as a safety net.
//   - Uses specific catch blocks for stod conversion.
void updateOperatingHours(std::vector<Machine>& machines,
                          const std::string& filename) {

    try {
        std::cout << "\n===== Update Operating Hours =====\n\n";

        std::string searchId;
        std::cout << "  Enter Machine ID: ";
        std::getline(std::cin, searchId);

        if (searchId.empty()) {
            std::cout << "\n  [Error] Machine ID cannot be empty.\n";
            return;
        }

        // Find the machine in the vector
        auto it = std::find_if(
            machines.begin(), machines.end(),
            [&searchId](const Machine& m) {
                return m.getMachineId() == searchId;
            }
        );

        if (it == machines.end()) {
            std::cout << "\n  [Not Found] No machine with ID \""
                      << searchId << "\".\n";
            return;
        }

        // Show current hours
        std::cout << "  Current Hours  : " << std::fixed
                  << std::setprecision(1) << it->getOperatingHours()
                  << " hrs\n";
        std::cout << "  New Hours      : ";

        std::string hoursInput;
        std::getline(std::cin, hoursInput);

        double newHours = 0.0;
        try {
            newHours = std::stod(hoursInput);
        } catch (const std::invalid_argument&) {
            std::cout << "\n  [Error] Invalid number entered.\n";
            return;
        } catch (const std::out_of_range&) {
            std::cout << "\n  [Error] Hours value is out of range.\n";
            return;
        }

        if (newHours < 0) {
            std::cout << "\n  [Error] Operating hours cannot be negative.\n";
            return;
        }

        // Apply the update
        it->setOperatingHours(newHours);
        saveMachinesToFile(machines, filename);

        std::cout << "\n  [Success] Machine \"" << searchId
                  << "\" operating hours updated to "
                  << std::fixed << std::setprecision(1) << newHours
                  << " hrs.\n";

    } catch (const std::exception& e) {
        std::cerr << "\n  [Error] Unexpected error in updateOperatingHours: "
                  << e.what() << "\n";
    }
}
