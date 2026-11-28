/*
 * ============================================================
 *  ReportGenerator.h
 *  Textile Production and Defect Monitoring System
 * ------------------------------------------------------------
 *  Header file for the Report Generation module.
 *
 *  Generates human-readable TXT reports and structured CSV
 *  reports for every module in the system.  All reports are
 *  saved inside the  reports/  folder.
 *
 *  This module is read-only — it uses existing in-memory
 *  vectors and reuses calculations from QualityAnalysis,
 *  Inventory and Analytics modules.
 *
 *  Original data files (production.csv, defects.csv,
 *  machines.csv) are NEVER modified.
 * ============================================================
 */

#ifndef REPORT_GENERATOR_H
#define REPORT_GENERATOR_H

#include <string>
#include <vector>

// Reuse all existing module headers
#include "Production.h"
#include "Defect.h"
#include "QualityAnalysis.h"
#include "Machine.h"
#include "Inventory.h"
#include "Analytics.h"

// ── Report output directory ─────────────────────────────────
// All generated reports are written here.
const std::string REPORT_DIR = "reports/";

// ── Free functions — one per report type ────────────────────

// 1. Production Report  →  production_report.txt + .csv
void generateProductionReport(
    const std::vector<Production>& productions);

// 2. Defect Report  →  defect_report.txt + .csv
void generateDefectReport(
    const std::vector<Defect>& defects);

// 3. Quality Analysis Report  →  quality_report.txt + .csv
void generateQualityReport(
    const std::vector<Production>& productions,
    const std::vector<Defect>& defects);

// 4. Inventory Report  →  inventory_report.txt + .csv
void generateInventoryReport(
    const std::vector<Production>& productions,
    const std::vector<Defect>& defects);

// 5. Machine Report  →  machine_report.txt + .csv
void generateMachineReport(
    const std::vector<Machine>& machines);

// 6. Overall Summary Report  →  overall_summary.txt
//    (uses Analytics + all data for a comprehensive summary)
void generateOverallSummary(
    const std::vector<Production>& productions,
    const std::vector<Defect>& defects,
    const std::vector<Machine>& machines);

#endif // REPORT_GENERATOR_H
