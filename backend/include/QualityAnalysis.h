/*
 * ============================================================
 *  QualityAnalysis.h
 *  Textile Production and Defect Monitoring System
 * ------------------------------------------------------------
 *  Header file for the Quality Analysis module.
 *
 *  This module does NOT store its own data.  Instead it reads
 *  the existing Production and Defect vectors and computes
 *  quality metrics on the fly:
 *
 *    Accepted Qty   = Production Qty  -  Total Defective Qty
 *    Defect %       = (Total Defective Qty / Production Qty) * 100
 *    Quality Status = based on configurable thresholds
 *
 *  Quality-status thresholds (configurable constants):
 *    0 %  –  2 %  :  Excellent
 *    > 2 %  –  5 %  :  Good
 *    > 5 %  – 10 %  :  Needs Improvement
 *    > 10 %         :  Poor
 * ============================================================
 */

#ifndef QUALITY_ANALYSIS_H
#define QUALITY_ANALYSIS_H

#include <string>
#include <vector>

// Reuse existing module headers for data access
#include "Production.h"
#include "Defect.h"

// ── Configurable quality thresholds (in percent) ────────────
// Change these constants to adjust grading for the project.
constexpr double THRESHOLD_EXCELLENT = 2.0;   //  0 % – 2 %
constexpr double THRESHOLD_GOOD      = 5.0;   // >2 % – 5 %
constexpr double THRESHOLD_NEEDS_IMP = 10.0;  // >5 % – 10 %
// Anything above THRESHOLD_NEEDS_IMP is "Poor".

// ── QualityResult struct ────────────────────────────────────
// Holds the computed quality metrics for a single batch.
// This is a simple data carrier (no behaviour), so we use a
// struct rather than a class.

struct QualityResult {
    std::string batchId;            // The production batch
    std::string fabricType;         // Fabric type (for context)
    double      productionQty;      // Total production (metres)
    double      defectiveQty;       // Sum of defective metres
    double      acceptedQty;        // productionQty - defectiveQty
    double      defectPercent;      // (defectiveQty / productionQty) * 100
    std::string qualityStatus;      // "Excellent" / "Good" / etc.

    // Print this result as a formatted table row.
    void displayRow() const;
};

// ── Free functions ──────────────────────────────────────────

// Determine the quality status label from a defect percentage.
std::string getQualityStatus(double defectPercent);

// Compute the QualityResult for a single batch.
// Returns true and fills `result` if the batch exists.
// Returns false if the batch is not found in production records.
bool analyzeOneBatch(const std::string& batchId,
                     const std::vector<Production>& productions,
                     const std::vector<Defect>& defects,
                     QualityResult& result);

// Interactive: ask for a Batch ID and display quality analysis.
void analyzeQualityByBatch(const std::vector<Production>& productions,
                           const std::vector<Defect>& defects);

// Display quality analysis for every production batch in a table.
void viewOverallQuality(const std::vector<Production>& productions,
                        const std::vector<Defect>& defects);

#endif // QUALITY_ANALYSIS_H
