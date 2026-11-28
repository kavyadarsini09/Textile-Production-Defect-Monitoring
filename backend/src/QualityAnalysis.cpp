/*
 * ============================================================
 *  QualityAnalysis.cpp
 *  Textile Production and Defect Monitoring System
 * ------------------------------------------------------------
 *  Implements the Quality Analysis functions declared in
 *  QualityAnalysis.h.
 *
 *  This module is entirely read-only — it uses the Production
 *  and Defect vectors already loaded in memory and computes
 *  quality metrics automatically.  No user data entry is
 *  needed; everything is calculated from existing records.
 *
 *  Formulas:
 *    Accepted Qty   = Production Qty - Total Defective Qty
 *    Defect %       = (Total Defective Qty / Production Qty) * 100
 *
 *  Exception Handling:
 *    - Division by zero is prevented (production qty == 0).
 *    - Missing / empty data files are handled gracefully.
 *    - try/catch wraps computation functions as a safety net
 *      against unexpected errors.
 * ============================================================
 */

#include "QualityAnalysis.h"

#include <iostream>
#include <iomanip>    // std::setw, std::left, std::right, std::fixed
#include <algorithm>  // std::find_if
#include <stdexcept>  // std::exception

// ════════════════════════════════════════════════════════════
//  QualityResult — DISPLAY ROW
// ════════════════════════════════════════════════════════════

// Prints one QualityResult as a neatly aligned table row.
void QualityResult::displayRow() const {
    std::cout << "| " << std::left  << std::setw(10) << batchId
              << "| " << std::left  << std::setw(14) << fabricType
              << "| " << std::right << std::setw(12) << std::fixed
              << std::setprecision(2) << productionQty << " m"
              << " | " << std::right << std::setw(12) << std::fixed
              << std::setprecision(2) << defectiveQty << " m"
              << " | " << std::right << std::setw(12) << std::fixed
              << std::setprecision(2) << acceptedQty << " m"
              << " | " << std::right << std::setw(7) << std::fixed
              << std::setprecision(2) << defectPercent << " %"
              << " | " << std::left  << std::setw(18) << qualityStatus
              << "|" << std::endl;
}

// ════════════════════════════════════════════════════════════
//  HELPER: Determine quality status from defect percentage
// ════════════════════════════════════════════════════════════

// Uses the configurable threshold constants defined in the
// header to map a defect percentage to a human-readable label.
std::string getQualityStatus(double defectPercent) {
    if (defectPercent <= THRESHOLD_EXCELLENT) {
        return "Excellent";           //  0 %  –  2 %
    } else if (defectPercent <= THRESHOLD_GOOD) {
        return "Good";                // >2 %  –  5 %
    } else if (defectPercent <= THRESHOLD_NEEDS_IMP) {
        return "Needs Improvement";   // >5 %  – 10 %
    } else {
        return "Poor";                // >10 %
    }
}

// ════════════════════════════════════════════════════════════
//  HELPER: Sum defective metres for a given Batch ID
// ════════════════════════════════════════════════════════════

// Iterates through all defect records and sums the metres
// that belong to the specified batch.
// NOTE: This same logic exists in Inventory.cpp and Analytics.cpp
//       as a static helper.  Each module keeps its own copy so
//       modules remain independent compilation units.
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
//  ANALYZE ONE BATCH
// ════════════════════════════════════════════════════════════

// Finds the production record for `batchId`, computes quality
// metrics, and writes them into `result`.
//   Returns true  — batch found, result is valid.
//   Returns false — batch not found in production records.
//
// Exception handling:
//   - try/catch wraps the computation as a safety net.
//   - Division by zero is guarded explicitly.
bool analyzeOneBatch(const std::string& batchId,
                     const std::vector<Production>& productions,
                     const std::vector<Defect>& defects,
                     QualityResult& result) {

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

        // ── Fill in the result struct ─────────────────────────
        result.batchId       = it->getBatchId();
        result.fabricType    = it->getFabricType();
        result.productionQty = it->getQuantityMetres();

        // Sum all defective metres for this batch
        result.defectiveQty = sumDefectiveForBatch(defects, batchId);

        // Accepted = produced − defective
        result.acceptedQty = result.productionQty - result.defectiveQty;

        // Defect % — guard against division by zero
        if (result.productionQty > 0) {
            result.defectPercent =
                (result.defectiveQty / result.productionQty) * 100.0;
        } else {
            result.defectPercent = 0.0;   // No production → 0 % defect
        }

        // Map percentage to a quality label
        result.qualityStatus = getQualityStatus(result.defectPercent);

        return true;

    } catch (const std::exception& e) {
        std::cerr << "  [Error] Failed to analyze batch \""
                  << batchId << "\": " << e.what() << "\n";
        return false;
    }
}

// ════════════════════════════════════════════════════════════
//  HELPER: Print the quality table header & separator
// ════════════════════════════════════════════════════════════

// Shared by both the single-batch and overall views so the
// formatting stays consistent.
static void printQualityTableHeader() {
    std::string separator(104, '-');
    std::cout << separator << std::endl;
    std::cout << "| " << std::left  << std::setw(10) << "Batch ID"
              << "| " << std::left  << std::setw(14) << "Fabric Type"
              << "| " << std::right << std::setw(15) << "Produced"
              << " | " << std::right << std::setw(15) << "Defective"
              << " | " << std::right << std::setw(15) << "Accepted"
              << " | " << std::right << std::setw(10) << "Defect %"
              << " | " << std::left  << std::setw(18) << "Status"
              << "|" << std::endl;
    std::cout << separator << std::endl;
}

static void printQualityTableFooter() {
    std::string separator(104, '-');
    std::cout << separator << std::endl;
}

// ════════════════════════════════════════════════════════════
//  INTERACTIVE: Analyze quality for a single batch
// ════════════════════════════════════════════════════════════

// Prompts for a Batch ID, computes quality metrics, and
// displays the result in a neat table.
void analyzeQualityByBatch(const std::vector<Production>& productions,
                           const std::vector<Defect>& defects) {

    std::cout << "\n===== Quality Analysis — Single Batch =====\n\n";

    // Handle empty production data
    if (productions.empty()) {
        std::cout << "  No production records found. "
                  << "Add production data first.\n";
        return;
    }

    std::string batchId;
    std::cout << "  Enter Batch ID to analyze: ";
    std::getline(std::cin, batchId);

    if (batchId.empty()) {
        std::cout << "\n  [Error] Batch ID cannot be empty.\n";
        return;
    }

    // Compute quality metrics
    QualityResult result;
    bool found = analyzeOneBatch(batchId, productions, defects, result);

    if (!found) {
        std::cout << "\n  [Not Found] Batch ID \"" << batchId
                  << "\" does not exist in production records.\n";
        return;
    }

    // Display the result
    std::cout << "\n  Quality analysis for Batch \"" << batchId << "\":\n\n";
    printQualityTableHeader();
    result.displayRow();
    printQualityTableFooter();
}

// ════════════════════════════════════════════════════════════
//  VIEW OVERALL QUALITY ANALYSIS (all batches)
// ════════════════════════════════════════════════════════════

// Iterates over every production batch, computes quality
// metrics for each, and displays them all in one table.
//
// Exception handling:
//   - try/catch wraps the entire function so that a single
//     bad batch does not crash the whole report.
void viewOverallQuality(const std::vector<Production>& productions,
                        const std::vector<Defect>& defects) {

    std::cout << "\n===== Overall Quality Analysis =====\n\n";

    // Handle empty production data
    if (productions.empty()) {
        std::cout << "  No production records found. "
                  << "Add production data first.\n";
        return;
    }

    try {
        printQualityTableHeader();

        // Accumulators for a summary line at the bottom
        double totalProduced  = 0.0;
        double totalDefective = 0.0;

        // Analyze each batch one by one
        for (const auto& prod : productions) {
            QualityResult result;
            analyzeOneBatch(prod.getBatchId(), productions, defects, result);
            result.displayRow();

            totalProduced  += result.productionQty;
            totalDefective += result.defectiveQty;
        }

        printQualityTableFooter();

        // ── Summary statistics ────────────────────────────────
        double totalAccepted = totalProduced - totalDefective;
        double overallPercent = 0.0;

        // Guard against division by zero
        if (totalProduced > 0) {
            overallPercent = (totalDefective / totalProduced) * 100.0;
        }

        std::string overallStatus = getQualityStatus(overallPercent);

        std::cout << "\n  --- Summary ---\n";
        std::cout << "  Total Batches     : " << productions.size() << "\n";
        std::cout << "  Total Produced    : " << std::fixed
                  << std::setprecision(2) << totalProduced << " m\n";
        std::cout << "  Total Defective   : " << totalDefective << " m\n";
        std::cout << "  Total Accepted    : " << totalAccepted << " m\n";
        std::cout << "  Overall Defect %  : " << overallPercent << " %\n";
        std::cout << "  Overall Status    : " << overallStatus << "\n";

    } catch (const std::exception& e) {
        std::cerr << "\n  [Error] Failed to generate overall quality analysis: "
                  << e.what() << "\n";
    }
}
