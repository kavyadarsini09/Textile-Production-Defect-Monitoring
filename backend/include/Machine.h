/*
 * ============================================================
 *  Machine.h
 *  Textile Production and Defect Monitoring System
 * ------------------------------------------------------------
 *  Header file for the Machine class.
 *  Declares data members and member functions used to
 *  manage machine records (add, view, search, update).
 * ============================================================
 */

#ifndef MACHINE_H
#define MACHINE_H

#include <string>
#include <vector>

// ── Machine class ───────────────────────────────────────────
// Each object represents one machine in the textile factory.
// Records are persisted to a CSV file on disk.

class Machine {
private:
    // --- Data members ---
    std::string machineId;       // Unique identifier, e.g. "M101"
    std::string machineType;     // Type of machine, e.g. "Loom"
    std::string status;          // "Running", "Idle" or "Maintenance"
    double      operatingHours;  // Total hours operated (>= 0)

public:
    // --- Constructors ---
    Machine();  // Default constructor
    Machine(const std::string& machineId,
            const std::string& machineType,
            const std::string& status,
            double operatingHours);

    // --- Getters ---
    std::string getMachineId()      const;
    std::string getMachineType()    const;
    std::string getStatus()         const;
    double      getOperatingHours() const;

    // --- Setters ---
    void setMachineId(const std::string& id);
    void setMachineType(const std::string& type);
    void setStatus(const std::string& st);
    void setOperatingHours(double hours);

    // --- Display helper ---
    // Prints this record as a single formatted table row.
    void displayRow() const;
};

// ── Free (non-member) functions ─────────────────────────────
// These operate on a vector of Machine records and handle
// file I/O, user interaction, searching, updating, etc.

// Save the entire machine record list to machines.csv
void saveMachinesToFile(const std::vector<Machine>& machines,
                        const std::string& filename);

// Load machine records from machines.csv into a vector
std::vector<Machine> loadMachinesFromFile(const std::string& filename);

// Interactive: prompt the user, validate, add a machine record
void addMachine(std::vector<Machine>& machines,
                const std::string& filename);

// Display every machine record in a formatted table
void viewMachines(const std::vector<Machine>& machines);

// Ask for a Machine ID and display the matching record
void searchMachine(const std::vector<Machine>& machines);

// Ask for a Machine ID and update its status
void updateMachineStatus(std::vector<Machine>& machines,
                         const std::string& filename);

// Ask for a Machine ID and update its operating hours
void updateOperatingHours(std::vector<Machine>& machines,
                          const std::string& filename);

#endif // MACHINE_H
