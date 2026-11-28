/*
 * ============================================================
 *  Inventory.cpp
 *  Textile Production and Defect Monitoring System
 * ------------------------------------------------------------
 *  Implements the Inventory Management functions declared in
 *  Inventory.h.
 *
 *  This module is entirely read-only — it uses the Production
 *  and Defect vectors already loaded in memory and computes
 *  inventory metrics automatically.  No user data entry is
 *  needed; everything is calculated from existing records.
 *
 *  Formulas:
 *    Total Production = Sum of all production quantities
 *    Total Defective  = Sum of all defective metres per batch
 *    Accepted Fabric  = Total Production - Total Defective
 *    Rejected Fabric  = Total Defective
 *
 *  Exception Handling:
 *    - Rejected fabric is capped at production quantity.
 *    - All quantities are guaranteed non-negative.
 *    - try/catch wraps computation functions as a safety net.
 *    - Missing / empty data files result in empty vectors,
 *      which are handled gracefully with "no records" messages.
 * ============================================================
 */

#include "Inventory.h"

#include <iostream>
#include <iomanip>    // std::setw, std::left, std::right, std::fixed
#include <algorithm>  // std::find_if, std::min
#include <stdexcept>  // std::exception

// ════════════════════════════════════════════════════════════
//  InventoryItem — DISPLAY ROW
// ════════════════════════════════════════════════════════════

// Prints one InventoryItem as a neatly aligned table row.
void InventoryItem::displayRow() const {
    std::cout << "| " << std::left  << std::setw(10) << batchId
              << "| " << std::left  << std::setw(14) << fabricType
              << "| " << std::right << std::setw(12) << std::fixed
              << std::setprecision(2) << productionQty << " m"
              << " | " << std::right << std::setw(12) << std::fixed
              << std::setprecision(2) << defectiveQty << " m"
              << " | " << std::right << std::setw(12) << std::fixed
              << std::setprecision(2) << acceptedQty << " m"
              << " | " << std::right << std::setw(12) << std::fixed
              << std::setprecision(2) << rejectedQty << " m"
              << " |" << std::endl;
}

// ════════════════════════════════════════════════════════════
//  HELPER: Sum defective metres for a given Batch ID
// ════════════════════════════════════════════════════════════

// Iterates through all defect records and sums the metres
// that belong to the specified batch.
// NOTE: This same logic exists in QualityAnalysis.cpp and
//       Analytics.cpp as a static helper.  Each module keeps
//       its own copy so modules remain independent compilation
//       units — the 'static' keyword prevents linker conflicts.
static double sumDefectiveForBatch(const std::vector<Defect>& defects,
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
//  HELPER: Print inventory table header & footer
// ════════════════════════════════════════════════════════════

static void printInventoryTableHeader() {
    std::string separator(96, '-');
    std::cout << separator << std::endl;
    std::cout << "| " << std::left  << std::setw(10) << "Batch ID"
              << "| " << std::left  << std::setw(14) << "Fabric Type"
              << "| " << std::right << std::setw(15) << "Produced"
              << " | " << std::right << std::setw(15) << "Defective"
              << " | " << std::right << std::setw(15) << "Accepted"
              << " | " << std::right << std::setw(15) << "Rejected"
              << " |" << std::endl;
    std::cout << separator << std::endl;
}

static void printInventoryTableFooter() {
    std::string separator(96, '-');
    std::cout << separator << std::endl;
}

// ════════════════════════════════════════════════════════════
//  COMPUTE BATCH INVENTORY
// ════════════════════════════════════════════════════════════

// Finds the production record for `batchId`, computes inventory
// metrics, and writes them into `item`.
//   Returns true  — batch found, item is valid.
//   Returns false — batch not found in production records.
//
// Exception handling:
//   - try/catch wraps the computation as a safety net.
bool computeBatchInventory(const std::string& batchId,
                           const std::vector<Production>& productions,
                           const std::vector<Defect>& defects,
                           InventoryItem& item) {

    try {
        // Look up the production record
        auto it = std::find_if(
            productions.begin(), productions.end(),
            [&batchId](const Production& p) {
                return p.getBatchId() == batchId;
            }
        );

        // Batch not found
        if (it == productions.end()) {
            return false;
        }

        // ── Fill in the inventory item ────────────────────────
        item.batchId       = it->getBatchId();
        item.fabricType    = it->getFabricType();
        item.productionQty = it->getQuantityMetres();

        // Sum all defective metres for this batch
        double rawDefective = sumDefectiveForBatch(defects, batchId);

        // Safety: rejected can never exceed production quantity.
        // Also ensures non-negative values.
        item.defectiveQty = std::min(rawDefective, item.productionQty);
        item.rejectedQty  = item.defectiveQty;   // Rejected = Defective

        // Accepted = Produced - Defective (guaranteed >= 0)
        item.acceptedQty = item.productionQty - item.defectiveQty;

        return true;

    } catch (const std::exception& e) {
        std::cerr << "  [Error] Failed to compute inventory for batch \""
                  << batchId << "\": " << e.what() << "\n";
        return false;
    }
}

// ════════════════════════════════════════════════════════════
//  VIEW TOTAL INVENTORY (summary across all batches)
// ════════════════════════════════════════════════════════════

// Displays a high-level summary of total fabric inventory.
//
// Exception handling:
//   - try/catch wraps the entire function as a safety net.
//   - Division by zero is guarded explicitly.
void viewTotalInventory(const std::vector<Production>& productions,
                        const std::vector<Defect>& defects) {

    std::cout << "\n===== Total Inventory Summary =====\n\n";

    // Handle empty production data
    if (productions.empty()) {
        std::cout << "  No production records found. "
                  << "Add production data first.\n";
        return;
    }

    try {
        // Accumulators
        double totalProduced  = 0.0;
        double totalDefective = 0.0;

        // Sum across every production batch
        for (const auto& prod : productions) {
            double prodQty = prod.getQuantityMetres();
            double defQty  = sumDefectiveForBatch(defects, prod.getBatchId());

            // Cap defective at production quantity (safety)
            defQty = std::min(defQty, prodQty);

            totalProduced  += prodQty;
            totalDefective += defQty;
        }

        double totalAccepted = totalProduced - totalDefective;
        double totalRejected = totalDefective;

        // Display the summary
        std::cout << "  Total Batches            : "
                  << productions.size() << "\n\n";

        std::cout << "  Total Production         : " << std::fixed
                  << std::setprecision(2) << totalProduced << " m\n";
        std::cout << "  Total Defective (Rejected): "
                  << totalDefective << " m\n";
        std::cout << "  Total Accepted Fabric    : "
                  << totalAccepted << " m\n";
        std::cout << "  Total Rejected Fabric    : "
                  << totalRejected << " m\n";

        // Percentage breakdown — guard against division by zero
        if (totalProduced > 0) {
            double acceptPercent = (totalAccepted / totalProduced) * 100.0;
            double rejectPercent = (totalRejected / totalProduced) * 100.0;

            std::cout << "\n  Acceptance Rate          : "
                      << acceptPercent << " %\n";
            std::cout << "  Rejection Rate           : "
                      << rejectPercent << " %\n";
        }

    } catch (const std::exception& e) {
        std::cerr << "\n  [Error] Failed to compute total inventory: "
                  << e.what() << "\n";
    }
}

// ════════════════════════════════════════════════════════════
//  VIEW BATCH-WISE INVENTORY
// ════════════════════════════════════════════════════════════

// Displays inventory details for every production batch in
// a formatted table, plus totals at the bottom.
//
// Exception handling:
//   - try/catch wraps the entire function as a safety net.
void viewBatchInventory(const std::vector<Production>& productions,
                        const std::vector<Defect>& defects) {

    std::cout << "\n===== Batch-wise Inventory =====\n\n";

    if (productions.empty()) {
        std::cout << "  No production records found. "
                  << "Add production data first.\n";
        return;
    }

    try {
        printInventoryTableHeader();

        // Accumulators for totals row
        double totalProduced  = 0.0;
        double totalDefective = 0.0;
        double totalAccepted  = 0.0;
        double totalRejected  = 0.0;

        // Compute and display each batch
        for (const auto& prod : productions) {
            InventoryItem item;
            computeBatchInventory(prod.getBatchId(), productions, defects, item);
            item.displayRow();

            totalProduced  += item.productionQty;
            totalDefective += item.defectiveQty;
            totalAccepted  += item.acceptedQty;
            totalRejected  += item.rejectedQty;
        }

        printInventoryTableFooter();

        // Summary totals
        std::cout << "\n  --- Totals ---\n";
        std::cout << "  Total Batches   : " << productions.size() << "\n";
        std::cout << "  Total Produced  : " << std::fixed
                  << std::setprecision(2) << totalProduced << " m\n";
        std::cout << "  Total Defective : " << totalDefective << " m\n";
        std::cout << "  Total Accepted  : " << totalAccepted << " m\n";
        std::cout << "  Total Rejected  : " << totalRejected << " m\n";

    } catch (const std::exception& e) {
        std::cerr << "\n  [Error] Failed to display batch inventory: "
                  << e.what() << "\n";
    }
}

// ════════════════════════════════════════════════════════════
//  SEARCH INVENTORY BY BATCH ID
// ════════════════════════════════════════════════════════════

// Prompts for a Batch ID and displays inventory details for
// that single batch.
void searchInventoryByBatch(const std::vector<Production>& productions,
                            const std::vector<Defect>& defects) {

    std::cout << "\n===== Search Inventory by Batch ID =====\n\n";

    if (productions.empty()) {
        std::cout << "  No production records found. "
                  << "Add production data first.\n";
        return;
    }

    std::string batchId;
    std::cout << "  Enter Batch ID: ";
    std::getline(std::cin, batchId);

    if (batchId.empty()) {
        std::cout << "\n  [Error] Batch ID cannot be empty.\n";
        return;
    }

    // Compute inventory for the requested batch
    InventoryItem item;
    bool found = computeBatchInventory(batchId, productions, defects, item);

    if (!found) {
        std::cout << "\n  [Not Found] Batch ID \"" << batchId
                  << "\" does not exist in production records.\n";
        return;
    }

    // Display as a table
    std::cout << "\n  Inventory for Batch \"" << batchId << "\":\n\n";
    printInventoryTableHeader();
    item.displayRow();
    printInventoryTableFooter();

    // Show acceptance / rejection as percentages
    if (item.productionQty > 0) {
        double acceptPct = (item.acceptedQty / item.productionQty) * 100.0;
        double rejectPct = (item.rejectedQty / item.productionQty) * 100.0;

        std::cout << "\n  Acceptance Rate : " << std::fixed
                  << std::setprecision(2) << acceptPct << " %\n";
        std::cout << "  Rejection Rate  : " << rejectPct << " %\n";
    }
}
