/*
 * ============================================================
 *  Defect.h
 *  Textile Production and Defect Monitoring System
 * ------------------------------------------------------------
 *  Header file for the Defect class.
 *  Declares data members and member functions used to
 *  manage defect monitoring records.
 * ============================================================
 */

#ifndef DEFECT_H
#define DEFECT_H

#include <string>
#include <vector>

// Forward-declare Production so we can reference its vector
// without pulling in the full Production.h here.
#include "Production.h"

// ── Defect class ────────────────────────────────────────────
// Each object represents one defect record linked to a
// production batch via its Batch ID.

class Defect {
private:
    // --- Data members ---
    std::string defectId;           // Unique identifier, e.g. "D001"
    std::string batchId;            // Links to a Production batch
    std::string defectType;         // e.g. "Tear", "Stain", "Hole"
    double      defectiveMetres;    // Metres affected (must be > 0)
    std::string severity;           // "Low", "Medium" or "High"
    std::string description;        // Free-text description

public:
    // --- Constructors ---
    Defect();   // Default constructor
    Defect(const std::string& defectId,
           const std::string& batchId,
           const std::string& defectType,
           double defectiveMetres,
           const std::string& severity,
           const std::string& description);

    // --- Getters ---
    std::string getDefectId()        const;
    std::string getBatchId()         const;
    std::string getDefectType()      const;
    double      getDefectiveMetres() const;
    std::string getSeverity()        const;
    std::string getDescription()     const;

    // --- Setters ---
    void setDefectId(const std::string& id);
    void setBatchId(const std::string& id);
    void setDefectType(const std::string& type);
    void setDefectiveMetres(double metres);
    void setSeverity(const std::string& sev);
    void setDescription(const std::string& desc);

    // --- Display helper ---
    // Prints this record as a single formatted table row.
    void displayRow() const;
};

// ── Free (non-member) functions ─────────────────────────────
// These operate on a vector of Defect records and handle
// file I/O, user interaction, searching, etc.

// Save the entire defect record list to defects.csv
void saveDefectsToFile(const std::vector<Defect>& defects,
                       const std::string& filename);

// Load defect records from defects.csv into a vector
std::vector<Defect> loadDefectsFromFile(const std::string& filename);

// Interactive: prompt the user, validate against production records,
// create a defect record, append to vector & file
void addDefect(std::vector<Defect>& defects,
               const std::vector<Production>& productions,
               const std::string& filename);

// Display every defect record in a formatted table
void viewDefects(const std::vector<Defect>& defects);

// Ask for a Batch ID and display all matching defect records
void searchDefects(const std::vector<Defect>& defects);

#endif // DEFECT_H
