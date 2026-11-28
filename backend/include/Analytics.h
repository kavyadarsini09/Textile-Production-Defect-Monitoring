/*
 * ============================================================
 *  Analytics.h
 *  Textile Production and Defect Monitoring System
 * ------------------------------------------------------------
 *  Header file for the Production Analytics module.
 *
 *  This module is read-only — it uses the existing Production
 *  and Defect vectors to compute advanced analytics:
 *
 *    - Total / accepted / defective quantities
 *    - Overall defect percentage
 *    - Production efficiency
 *    - Most common defect type
 *    - Batch with highest defect percentage
 *    - Quality status (reuses QualityAnalysis thresholds)
 *    - Batch-wise production summary table
 *
 *  No separate CSV file is needed.
 * ============================================================
 */

#ifndef ANALYTICS_H
#define ANALYTICS_H

#include <string>
#include <vector>

// Reuse existing module headers
#include "Production.h"
#include "Defect.h"
#include "QualityAnalysis.h"   // For getQualityStatus()

// ── AnalyticsSummary struct ─────────────────────────────────
// Holds all the computed analytics results in one place.

struct AnalyticsSummary {
    // ── Aggregate quantities ──────────────────────────────
    int    totalBatches;            // Number of production batches
    double totalProductionQty;      // Sum of all production metres
    double totalDefectiveQty;       // Sum of all defective metres
    double totalAcceptedQty;        // totalProductionQty - totalDefectiveQty

    // ── Percentages ───────────────────────────────────────
    double overallDefectPercent;    // (defective / production) * 100
    double productionEfficiency;    // (accepted  / production) * 100
    std::string qualityStatus;      // "Excellent" / "Good" / etc.

    // ── Insights ──────────────────────────────────────────
    std::string mostCommonDefect;   // Defect type with most records
    int         mostCommonCount;    // How many records of that type
    std::string worstBatchId;       // Batch with highest defect %
    double      worstBatchPercent;  // That batch's defect %
};

// ── BatchSummary struct ─────────────────────────────────────
// Holds summary data for one batch (used in the batch table).

struct BatchSummary {
    std::string batchId;
    std::string fabricType;
    double      productionQty;
    double      defectiveQty;
    double      acceptedQty;
    double      defectPercent;
    std::string qualityStatus;

    void displayRow() const;
};

// ── Free functions ──────────────────────────────────────────

// Compute the full analytics summary from production & defect data.
AnalyticsSummary computeAnalytics(
    const std::vector<Production>& productions,
    const std::vector<Defect>& defects);

// Interactive: display the complete production analytics report.
void viewProductionAnalytics(
    const std::vector<Production>& productions,
    const std::vector<Defect>& defects);

#endif // ANALYTICS_H
