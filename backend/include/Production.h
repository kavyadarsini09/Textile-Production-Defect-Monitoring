/*
 * ============================================================
 *  Production.h
 *  Textile Production and Defect Monitoring System
 * ------------------------------------------------------------
 *  Header file for the Production class.
 *  Declares data members and member functions used to
 *  manage textile production records.
 * ============================================================
 */

#ifndef PRODUCTION_H
#define PRODUCTION_H

#include <string>
#include <vector>

// ── Production class ────────────────────────────────────────
// Each object represents one production batch record.
// Records are persisted to a CSV file on disk.

class Production {
private:
    // --- Data members (one per batch) ---
    std::string batchId;            // Unique identifier, e.g. "B001"
    std::string fabricType;         // Type of fabric, e.g. "Cotton"
    std::string machineId;          // Machine used, e.g. "M101"
    double      quantityMetres;     // Length produced (must be > 0)
    std::string productionDate;     // Date string, e.g. "2026-11-25"

public:
    // --- Constructors ---
    Production();   // Default constructor
    Production(const std::string& batchId,
               const std::string& fabricType,
               const std::string& machineId,
               double quantityMetres,
               const std::string& productionDate);

    // --- Getters ---
    std::string getBatchId()        const;
    std::string getFabricType()     const;
    std::string getMachineId()      const;
    double      getQuantityMetres() const;
    std::string getProductionDate() const;

    // --- Setters ---
    void setBatchId(const std::string& id);
    void setFabricType(const std::string& type);
    void setMachineId(const std::string& id);
    void setQuantityMetres(double qty);
    void setProductionDate(const std::string& date);

    // --- Display helper ---
    // Prints this record as a single formatted table row.
    void displayRow() const;
};

// ── Free (non-member) functions ─────────────────────────────
// These operate on a vector of Production records and handle
// file I/O, user interaction, searching, etc.

// Save the entire record list to production.csv
void saveToFile(const std::vector<Production>& records,
                const std::string& filename);

// Load records from production.csv into a vector
std::vector<Production> loadFromFile(const std::string& filename);

// Interactive: prompt the user, create a record, append to vector & file
void addProduction(std::vector<Production>& records,
                   const std::string& filename);

// Display every record in a formatted table
void viewProduction(const std::vector<Production>& records);

// Ask for a Batch ID and display the matching record (if found)
void searchProduction(const std::vector<Production>& records);

#endif // PRODUCTION_H
