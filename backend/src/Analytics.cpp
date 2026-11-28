/*
 * ============================================================
 *  Analytics.cpp
 *  Textile Production and Defect Monitoring System
 * ------------------------------------------------------------
 *  Implements the Production Analytics functions declared in
 *  Analytics.h.
 *
 *  All calculations read from the existing Production and
 *  Defect vectors — no manual user input is required.
 *
 *  Reuses:
 *    - getQualityStatus() from QualityAnalysis module
 *    - Production getters: getBatchId(), getQuantityMetres(),
 *      getFabricType()
 *    - Defect getters: getBatchId(), getDefectiveMetres(),
 *      getDefectType()
 *
 *  Exception Handling:
 *    - Division by zero is guarded everywhere.
 *    - Empty vectors produce clear "no data" messages.
 *    - Defective quantities are capped at production quantity.
 *    - try/catch wraps computation and display functions.
 * ============================================================
 */

#include "Analytics.h"

#include <iostream>
#include <iomanip>      // std::setw, std::left, std::right, std::fixed
#include <algorithm>    // std::max_element, std::min
#include <map>          // std::map for counting defect types
#include <stdexcept>    // std::exception

// ════════════════════════════════════════════════════════════
//  BatchSummary — DISPLAY ROW
// ════════════════════════════════════════════════════════════

void BatchSummary::displayRow() const {
    std::cout << "| " << std::left  << std::setw(10) << batchId
              << "| " << std::left  << std::setw(14) << fabricType
              << "| " << std::right << std::setw(11) << std::fixed
              << std::setprecision(2) << productionQty << " m"
              << " | " << std::right << std::setw(11) << std::fixed
              << std::setprecision(2) << defectiveQty << " m"
              << " | " << std::right << std::setw(11) << std::fixed
              << std::setprecision(2) << acceptedQty << " m"
              << " | " << std::right << std::setw(7) << std::fixed
              << std::setprecision(2) << defectPercent << " %"
              << " | " << std::left  << std::setw(18) << qualityStatus
              << "|" << std::endl;
}

// ════════════════════════════════════════════════════════════
//  HELPER: Sum defective metres for a given Batch ID
// ════════════════════════════════════════════════════════════

// NOTE: This same logic exists in QualityAnalysis.cpp and
//       Inventory.cpp as a static helper.  Each module keeps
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
//  HELPER: Find the most common defect type
// ════════════════════════════════════════════════════════════

// Counts how many defect records exist for each defect type
// and returns the type with the highest count.
static std::pair<std::string, int> findMostCommonDefect(
    const std::vector<Defect>& defects) {

    if (defects.empty()) {
        return {"None", 0};
    }

    // Count occurrences of each defect type using a map
    std::map<std::string, int> typeCount;
    for (const auto& d : defects) {
        typeCount[d.getDefectType()]++;
    }

    // Find the entry with the highest count
    auto maxIt = std::max_element(
        typeCount.begin(), typeCount.end(),
        [](const auto& a, const auto& b) {
            return a.second < b.second;
        }
    );

    return {maxIt->first, maxIt->second};
}

// ════════════════════════════════════════════════════════════
//  COMPUTE ANALYTICS
// ════════════════════════════════════════════════════════════

// Builds the full AnalyticsSummary from production & defect data.
// This is the core calculation engine for the analytics report.
//
// Exception handling:
//   - try/catch wraps the entire computation.
//   - Division by zero is guarded explicitly.
//   - Defective quantities are capped at production quantities.
AnalyticsSummary computeAnalytics(
    const std::vector<Production>& productions,
    const std::vector<Defect>& defects) {

    AnalyticsSummary summary;

    try {
        // ── 1. Total batches ──────────────────────────────────
        summary.totalBatches = static_cast<int>(productions.size());

        // ── 2 & 3. Total production and defective quantities ──
        summary.totalProductionQty = 0.0;
        summary.totalDefectiveQty  = 0.0;

        // Track the worst batch (highest defect %)
        summary.worstBatchId      = "N/A";
        summary.worstBatchPercent = 0.0;

        for (const auto& prod : productions) {
            double prodQty = prod.getQuantityMetres();
            double defQty  = sumDefectiveForBatch(defects, prod.getBatchId());

            // Cap defective at production quantity (safety)
            defQty = std::min(defQty, prodQty);

            summary.totalProductionQty += prodQty;
            summary.totalDefectiveQty  += defQty;

            // ── 7. Check if this batch has the highest defect % ──
            if (prodQty > 0) {
                double batchPercent = (defQty / prodQty) * 100.0;
                if (batchPercent > summary.worstBatchPercent) {
                    summary.worstBatchPercent = batchPercent;
                    summary.worstBatchId      = prod.getBatchId();
                }
            }
        }

        // ── 3. Total accepted quantity ────────────────────────
        summary.totalAcceptedQty =
            summary.totalProductionQty - summary.totalDefectiveQty;

        // ── 4. Overall defect percentage (guard division by zero) ──
        if (summary.totalProductionQty > 0) {
            summary.overallDefectPercent =
                (summary.totalDefectiveQty / summary.totalProductionQty) * 100.0;
        } else {
            summary.overallDefectPercent = 0.0;
        }

        // ── 5. Production efficiency ──────────────────────────
        if (summary.totalProductionQty > 0) {
            summary.productionEfficiency =
                (summary.totalAcceptedQty / summary.totalProductionQty) * 100.0;
        } else {
            summary.productionEfficiency = 0.0;
        }

        // ── 6. Most common defect type ────────────────────────
        auto [commonType, commonCount] = findMostCommonDefect(defects);
        summary.mostCommonDefect = commonType;
        summary.mostCommonCount  = commonCount;

        // ── 8. Quality status (reuses existing thresholds) ────
        summary.qualityStatus = getQualityStatus(summary.overallDefectPercent);

    } catch (const std::exception& e) {
        std::cerr << "  [Error] Failed to compute analytics: "
                  << e.what() << "\n";
        // Return partial summary with defaults for uncomputed fields
    }

    return summary;
}

// ════════════════════════════════════════════════════════════
//  HELPER: Print batch summary table header
// ════════════════════════════════════════════════════════════

static void printBatchTableHeader() {
    std::string separator(108, '-');
    std::cout << separator << std::endl;
    std::cout << "| " << std::left  << std::setw(10) << "Batch ID"
              << "| " << std::left  << std::setw(14) << "Fabric Type"
              << "| " << std::right << std::setw(14) << "Produced"
              << " | " << std::right << std::setw(14) << "Defective"
              << " | " << std::right << std::setw(14) << "Accepted"
              << " | " << std::right << std::setw(10) << "Defect %"
              << " | " << std::left  << std::setw(18) << "Status"
              << "|" << std::endl;
    std::cout << separator << std::endl;
}

static void printBatchTableFooter() {
    std::string separator(108, '-');
    std::cout << separator << std::endl;
}

// ════════════════════════════════════════════════════════════
//  VIEW PRODUCTION ANALYTICS (full report)
// ════════════════════════════════════════════════════════════

// Displays a comprehensive production analytics report
// covering all metrics in one formatted console output.
//
// Exception handling:
//   - try/catch wraps the entire report generation.
void viewProductionAnalytics(
    const std::vector<Production>& productions,
    const std::vector<Defect>& defects) {

    std::cout << "\n";
    std::cout << "╔══════════════════════════════════════════════╗\n";
    std::cout << "║       PRODUCTION ANALYTICS REPORT           ║\n";
    std::cout << "╚══════════════════════════════════════════════╝\n";

    // Handle empty data
    if (productions.empty()) {
        std::cout << "\n  No production records found. "
                  << "Add production data first.\n";
        return;
    }

    try {
        // ── Compute all analytics ─────────────────────────────
        AnalyticsSummary s = computeAnalytics(productions, defects);

        // ── SECTION 1: Overview ───────────────────────────────
        std::cout << "\n  ┌─────────────────────────────────────────┐\n";
        std::cout << "  │          PRODUCTION OVERVIEW             │\n";
        std::cout << "  └─────────────────────────────────────────┘\n\n";

        std::cout << "  Total Batches          : " << s.totalBatches << "\n";
        std::cout << "  Total Production       : " << std::fixed
                  << std::setprecision(2) << s.totalProductionQty << " m\n";
        std::cout << "  Total Defective        : "
                  << s.totalDefectiveQty << " m\n";
        std::cout << "  Total Accepted         : "
                  << s.totalAcceptedQty << " m\n";

        // ── SECTION 2: Percentages & Efficiency ───────────────
        std::cout << "\n  ┌─────────────────────────────────────────┐\n";
        std::cout << "  │          EFFICIENCY & QUALITY            │\n";
        std::cout << "  └─────────────────────────────────────────┘\n\n";

        std::cout << "  Overall Defect %       : "
                  << s.overallDefectPercent << " %\n";
        std::cout << "  Production Efficiency  : "
                  << s.productionEfficiency << " %\n";
        std::cout << "  Overall Quality Status : "
                  << s.qualityStatus << "\n";

        // ── SECTION 3: Insights ───────────────────────────────
        std::cout << "\n  ┌─────────────────────────────────────────┐\n";
        std::cout << "  │          KEY INSIGHTS                    │\n";
        std::cout << "  └─────────────────────────────────────────┘\n\n";

        std::cout << "  Most Common Defect     : "
                  << s.mostCommonDefect;
        if (s.mostCommonCount > 0) {
            std::cout << " (" << s.mostCommonCount << " record"
                      << (s.mostCommonCount > 1 ? "s" : "") << ")";
        }
        std::cout << "\n";

        std::cout << "  Worst Batch (Defect %) : "
                  << s.worstBatchId;
        if (s.worstBatchPercent > 0) {
            std::cout << " (" << std::fixed << std::setprecision(2)
                      << s.worstBatchPercent << " %)";
        }
        std::cout << "\n";

        // ── SECTION 4: Batch-wise Summary Table ───────────────
        std::cout << "\n  ┌─────────────────────────────────────────┐\n";
        std::cout << "  │       BATCH-WISE PRODUCTION SUMMARY      │\n";
        std::cout << "  └─────────────────────────────────────────┘\n\n";

        printBatchTableHeader();

        for (const auto& prod : productions) {
            BatchSummary bs;
            bs.batchId       = prod.getBatchId();
            bs.fabricType    = prod.getFabricType();
            bs.productionQty = prod.getQuantityMetres();
            bs.defectiveQty  = sumDefectiveForBatch(defects, bs.batchId);

            // Cap defective at production (safety)
            bs.defectiveQty = std::min(bs.defectiveQty, bs.productionQty);

            bs.acceptedQty = bs.productionQty - bs.defectiveQty;

            // Defect percentage (guard division by zero)
            if (bs.productionQty > 0) {
                bs.defectPercent =
                    (bs.defectiveQty / bs.productionQty) * 100.0;
            } else {
                bs.defectPercent = 0.0;
            }

            // Reuse quality thresholds from QualityAnalysis module
            bs.qualityStatus = getQualityStatus(bs.defectPercent);

            bs.displayRow();
        }

        printBatchTableFooter();

        // ── Report footer ─────────────────────────────────────
        std::cout << "\n  [End of Analytics Report]\n";

    } catch (const std::exception& e) {
        std::cerr << "\n  [Error] Failed to generate analytics report: "
                  << e.what() << "\n";
    }
}
