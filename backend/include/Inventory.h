/*
 * ============================================================
 *  Inventory.h
 *  Textile Production and Defect Monitoring System
 * ------------------------------------------------------------
 *  Header file for the Inventory Management module.
 *
 *  This module is read-only — it does NOT store its own data.
 *  Instead it reads the existing Production and Defect vectors
 *  and computes inventory metrics on the fly:
 *
 *    Total Production  = Sum of all production quantities
 *    Total Defective   = Sum of all defective metres
 *    Accepted Fabric   = Total Production - Total Defective
 *    Rejected Fabric   = Total Defective
 *
 *  No duplicate inventory records are created.
 *  All quantities are guaranteed non-negative.
 * ============================================================
 */

#ifndef INVENTORY_H
#define INVENTORY_H

#include <string>
#include <vector>

// Reuse existing module headers for data access
#include "Production.h"
#include "Defect.h"

// ── InventoryItem struct ────────────────────────────────────
// Holds the computed inventory metrics for a single batch.
// This is a simple data carrier (struct), computed at runtime
// from Production and Defect records — never stored to disk.

struct InventoryItem {
    std::string batchId;           // The production batch
    std::string fabricType;        // Fabric type (for context)
    double      productionQty;     // Total production (metres)
    double      defectiveQty;      // Total defective (metres)
    double      acceptedQty;       // productionQty - defectiveQty
    double      rejectedQty;       // Same as defectiveQty (capped)

    // Print this item as a formatted table row.
    void displayRow() const;
};

// ── Free functions ──────────────────────────────────────────

// Compute the InventoryItem for a single batch.
// Returns true and fills `item` if the batch is found.
// Returns false if the batch does not exist.
bool computeBatchInventory(const std::string& batchId,
                           const std::vector<Production>& productions,
                           const std::vector<Defect>& defects,
                           InventoryItem& item);

// Display a summary of total fabric inventory across all batches:
//   Total Production, Total Defective, Total Accepted, Total Rejected.
void viewTotalInventory(const std::vector<Production>& productions,
                        const std::vector<Defect>& defects);

// Display batch-wise inventory details in a formatted table.
void viewBatchInventory(const std::vector<Production>& productions,
                        const std::vector<Defect>& defects);

// Ask for a Batch ID and display its inventory details.
void searchInventoryByBatch(const std::vector<Production>& productions,
                            const std::vector<Defect>& defects);

#endif // INVENTORY_H
