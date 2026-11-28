/*
 * ============================================================
 *  ReportGenerator.cpp
 *  Textile Production and Defect Monitoring System
 * ------------------------------------------------------------
 *  Implements report generation functions declared in
 *  ReportGenerator.h.
 *
 *  Each function writes:
 *    - A human-readable TXT report (formatted with headers,
 *      separators, totals and the generation timestamp).
 *    - A structured CSV report (for spreadsheet import).
 *
 *  All reports are saved to the  reports/  directory.
 *  Original data files are NEVER modified.
 *
 *  Reuses:
 *    - analyzeOneBatch(), getQualityStatus()  (QualityAnalysis)
 *    - computeBatchInventory()                (Inventory)
 *    - computeAnalytics()                     (Analytics)
 *
 *  Exception Handling:
 *    - Each generate*() function is wrapped in try/catch.
 *    - std::filesystem::create_directories() ensures the
 *      reports/ folder exists before writing files.
 *    - File open failures are reported with clear messages.
 * ============================================================
 */

#include "ReportGenerator.h"

#include <iostream>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <chrono>      // For timestamp
#include <ctime>       // std::localtime, std::strftime
#include <algorithm>   // std::min
#include <stdexcept>   // std::exception
#include <filesystem>  // std::filesystem::create_directories (C++17)

// ════════════════════════════════════════════════════════════
//  HELPER: Ensure the reports directory exists
// ════════════════════════════════════════════════════════════

// Uses C++17 std::filesystem to create the reports/ folder
// if it does not already exist.  Prevents file-open failures
// caused by a missing directory.
static void ensureReportDirectory() {
    try {
        std::filesystem::create_directories(REPORT_DIR);
    } catch (const std::filesystem::filesystem_error& e) {
        std::cerr << "  [Warning] Could not create reports directory: "
                  << e.what() << "\n";
    }
}

// ════════════════════════════════════════════════════════════
//  HELPER: Get current date-time as a formatted string
// ════════════════════════════════════════════════════════════

static std::string getCurrentDateTime() {
    try {
        auto now = std::chrono::system_clock::now();
        std::time_t t = std::chrono::system_clock::to_time_t(now);

        // Use localtime for the local timezone
        std::tm tm;
#ifdef _WIN32
        localtime_s(&tm, &t);          // Thread-safe on Windows
#else
        tm = *std::localtime(&t);      // POSIX fallback
#endif

        char buf[64];
        std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &tm);
        return std::string(buf);

    } catch (const std::exception&) {
        // If timestamp generation fails, return a placeholder
        return "Unknown Date/Time";
    }
}

// ════════════════════════════════════════════════════════════
//  HELPER: Write a standard report header to a TXT stream
// ════════════════════════════════════════════════════════════

static void writeTxtHeader(std::ofstream& out, const std::string& title) {
    std::string border(50, '=');
    out << border << "\n";
    out << "  " << title << "\n";
    out << "  Textile Production & Defect Monitoring System\n";
    out << "  Generated: " << getCurrentDateTime() << "\n";
    out << border << "\n\n";
}

// ════════════════════════════════════════════════════════════
//  HELPER: Safe file open with error message
// ════════════════════════════════════════════════════════════

static bool openFile(std::ofstream& file, const std::string& path) {
    file.open(path);
    if (!file.is_open()) {
        std::cerr << "  [Error] Could not create file: " << path << "\n";
        return false;
    }
    return true;
}

// ════════════════════════════════════════════════════════════
//  1. PRODUCTION REPORT
// ════════════════════════════════════════════════════════════

// Exception handling:
//   - try/catch wraps the entire report generation.
//   - ensureReportDirectory() creates the output folder.
void generateProductionReport(
    const std::vector<Production>& productions) {

    std::cout << "\n===== Generating Production Report =====\n";

    if (productions.empty()) {
        std::cout << "  [Warning] No production records to report.\n";
        return;
    }

    try {
        ensureReportDirectory();

        // ── TXT Report ────────────────────────────────────────
        std::string txtPath = REPORT_DIR + "production_report.txt";
        std::ofstream txt;
        if (!openFile(txt, txtPath)) return;

        writeTxtHeader(txt, "PRODUCTION REPORT");

        std::string sep(74, '-');
        txt << sep << "\n";
        txt << std::left  << std::setw(12) << "Batch ID"
            << std::setw(16) << "Fabric Type"
            << std::setw(12) << "Machine ID"
            << std::right << std::setw(14) << "Quantity (m)"
            << "  " << std::left << std::setw(14) << "Date" << "\n";
        txt << sep << "\n";

        double totalQty = 0.0;
        for (const auto& p : productions) {
            txt << std::left  << std::setw(12) << p.getBatchId()
                << std::setw(16) << p.getFabricType()
                << std::setw(12) << p.getMachineId()
                << std::right << std::setw(14) << std::fixed
                << std::setprecision(2) << p.getQuantityMetres()
                << "  " << std::left << std::setw(14) << p.getProductionDate()
                << "\n";
            totalQty += p.getQuantityMetres();
        }

        txt << sep << "\n";
        txt << "Total Records   : " << productions.size() << "\n";
        txt << "Total Production: " << std::fixed << std::setprecision(2)
            << totalQty << " m\n";
        txt.close();

        // ── CSV Report ────────────────────────────────────────
        std::string csvPath = REPORT_DIR + "production_report.csv";
        std::ofstream csv;
        if (!openFile(csv, csvPath)) return;

        csv << "BatchID,FabricType,MachineID,Quantity,Date\n";
        for (const auto& p : productions) {
            csv << p.getBatchId()    << "," << p.getFabricType()  << ","
                << p.getMachineId()  << ","
                << std::fixed << std::setprecision(2)
                << p.getQuantityMetres() << ","
                << p.getProductionDate() << "\n";
        }
        csv.close();

        std::cout << "  [Success] " << txtPath << "\n";
        std::cout << "  [Success] " << csvPath << "\n";

    } catch (const std::exception& e) {
        std::cerr << "  [Error] Failed to generate production report: "
                  << e.what() << "\n";
    }
}

// ════════════════════════════════════════════════════════════
//  2. DEFECT REPORT
// ════════════════════════════════════════════════════════════

void generateDefectReport(
    const std::vector<Defect>& defects) {

    std::cout << "\n===== Generating Defect Report =====\n";

    if (defects.empty()) {
        std::cout << "  [Warning] No defect records to report.\n";
        return;
    }

    try {
        ensureReportDirectory();

        // ── TXT Report ────────────────────────────────────────
        std::string txtPath = REPORT_DIR + "defect_report.txt";
        std::ofstream txt;
        if (!openFile(txt, txtPath)) return;

        writeTxtHeader(txt, "DEFECT REPORT");

        std::string sep(90, '-');
        txt << sep << "\n";
        txt << std::left  << std::setw(10) << "Defect ID"
            << std::setw(10) << "Batch ID"
            << std::setw(14) << "Defect Type"
            << std::right << std::setw(14) << "Defective (m)"
            << "  " << std::left  << std::setw(10) << "Severity"
            << std::setw(24) << "Description" << "\n";
        txt << sep << "\n";

        double totalDef = 0.0;
        for (const auto& d : defects) {
            txt << std::left  << std::setw(10) << d.getDefectId()
                << std::setw(10) << d.getBatchId()
                << std::setw(14) << d.getDefectType()
                << std::right << std::setw(14) << std::fixed
                << std::setprecision(2) << d.getDefectiveMetres()
                << "  " << std::left  << std::setw(10) << d.getSeverity()
                << std::setw(24) << d.getDescription() << "\n";
            totalDef += d.getDefectiveMetres();
        }

        txt << sep << "\n";
        txt << "Total Defect Records  : " << defects.size() << "\n";
        txt << "Total Defective Fabric: " << std::fixed
            << std::setprecision(2) << totalDef << " m\n";
        txt.close();

        // ── CSV Report ────────────────────────────────────────
        std::string csvPath = REPORT_DIR + "defect_report.csv";
        std::ofstream csv;
        if (!openFile(csv, csvPath)) return;

        csv << "DefectID,BatchID,DefectType,DefectiveMetres,Severity,Description\n";
        for (const auto& d : defects) {
            csv << d.getDefectId()   << "," << d.getBatchId()    << ","
                << d.getDefectType() << ","
                << std::fixed << std::setprecision(2)
                << d.getDefectiveMetres() << ","
                << d.getSeverity()   << "," << d.getDescription() << "\n";
        }
        csv.close();

        std::cout << "  [Success] " << txtPath << "\n";
        std::cout << "  [Success] " << csvPath << "\n";

    } catch (const std::exception& e) {
        std::cerr << "  [Error] Failed to generate defect report: "
                  << e.what() << "\n";
    }
}

// ════════════════════════════════════════════════════════════
//  3. QUALITY ANALYSIS REPORT
// ════════════════════════════════════════════════════════════

void generateQualityReport(
    const std::vector<Production>& productions,
    const std::vector<Defect>& defects) {

    std::cout << "\n===== Generating Quality Report =====\n";

    if (productions.empty()) {
        std::cout << "  [Warning] No production records to report.\n";
        return;
    }

    try {
        ensureReportDirectory();

        // ── TXT Report ────────────────────────────────────────
        std::string txtPath = REPORT_DIR + "quality_report.txt";
        std::ofstream txt;
        if (!openFile(txt, txtPath)) return;

        writeTxtHeader(txt, "QUALITY ANALYSIS REPORT");

        std::string sep(96, '-');
        txt << sep << "\n";
        txt << std::left  << std::setw(10) << "Batch ID"
            << std::setw(14) << "Fabric Type"
            << std::right << std::setw(14) << "Produced (m)"
            << std::setw(16) << "Defective (m)"
            << std::setw(15) << "Accepted (m)"
            << std::setw(12) << "Defect %"
            << "  " << std::left << std::setw(18) << "Status" << "\n";
        txt << sep << "\n";

        double totProd = 0.0, totDef = 0.0;

        for (const auto& p : productions) {
            // Reuse analyzeOneBatch() from QualityAnalysis module
            QualityResult qr;
            analyzeOneBatch(p.getBatchId(), productions, defects, qr);

            txt << std::left  << std::setw(10) << qr.batchId
                << std::setw(14) << qr.fabricType
                << std::right << std::setw(14) << std::fixed
                << std::setprecision(2) << qr.productionQty
                << std::setw(16) << qr.defectiveQty
                << std::setw(15) << qr.acceptedQty
                << std::setw(11) << qr.defectPercent << " %"
                << "  " << std::left << std::setw(18) << qr.qualityStatus
                << "\n";

            totProd += qr.productionQty;
            totDef  += qr.defectiveQty;
        }

        double totAcc = totProd - totDef;
        double overallPct = (totProd > 0) ? (totDef / totProd) * 100.0 : 0.0;

        txt << sep << "\n";
        txt << "Total Produced  : " << totProd << " m\n";
        txt << "Total Defective : " << totDef  << " m\n";
        txt << "Total Accepted  : " << totAcc  << " m\n";
        txt << "Overall Defect %: " << std::fixed << std::setprecision(2)
            << overallPct << " %\n";
        txt << "Overall Status  : " << getQualityStatus(overallPct) << "\n";
        txt.close();

        // ── CSV Report ────────────────────────────────────────
        std::string csvPath = REPORT_DIR + "quality_report.csv";
        std::ofstream csv;
        if (!openFile(csv, csvPath)) return;

        csv << "BatchID,FabricType,Produced,Defective,Accepted,DefectPercent,Status\n";
        for (const auto& p : productions) {
            QualityResult qr;
            analyzeOneBatch(p.getBatchId(), productions, defects, qr);
            csv << qr.batchId     << "," << qr.fabricType << ","
                << std::fixed << std::setprecision(2)
                << qr.productionQty << "," << qr.defectiveQty << ","
                << qr.acceptedQty   << "," << qr.defectPercent << ","
                << qr.qualityStatus << "\n";
        }
        csv.close();

        std::cout << "  [Success] " << txtPath << "\n";
        std::cout << "  [Success] " << csvPath << "\n";

    } catch (const std::exception& e) {
        std::cerr << "  [Error] Failed to generate quality report: "
                  << e.what() << "\n";
    }
}

// ════════════════════════════════════════════════════════════
//  4. INVENTORY REPORT
// ════════════════════════════════════════════════════════════

void generateInventoryReport(
    const std::vector<Production>& productions,
    const std::vector<Defect>& defects) {

    std::cout << "\n===== Generating Inventory Report =====\n";

    if (productions.empty()) {
        std::cout << "  [Warning] No production records to report.\n";
        return;
    }

    try {
        ensureReportDirectory();

        // ── TXT Report ────────────────────────────────────────
        std::string txtPath = REPORT_DIR + "inventory_report.txt";
        std::ofstream txt;
        if (!openFile(txt, txtPath)) return;

        writeTxtHeader(txt, "INVENTORY REPORT");

        std::string sep(90, '-');
        txt << sep << "\n";
        txt << std::left  << std::setw(10) << "Batch ID"
            << std::setw(14) << "Fabric Type"
            << std::right << std::setw(14) << "Produced (m)"
            << std::setw(16) << "Defective (m)"
            << std::setw(15) << "Accepted (m)"
            << std::setw(15) << "Rejected (m)" << "\n";
        txt << sep << "\n";

        double totProd = 0.0, totDef = 0.0, totAcc = 0.0, totRej = 0.0;

        for (const auto& p : productions) {
            // Reuse computeBatchInventory() from Inventory module
            InventoryItem item;
            computeBatchInventory(p.getBatchId(), productions, defects, item);

            txt << std::left  << std::setw(10) << item.batchId
                << std::setw(14) << item.fabricType
                << std::right << std::setw(14) << std::fixed
                << std::setprecision(2) << item.productionQty
                << std::setw(16) << item.defectiveQty
                << std::setw(15) << item.acceptedQty
                << std::setw(15) << item.rejectedQty << "\n";

            totProd += item.productionQty;
            totDef  += item.defectiveQty;
            totAcc  += item.acceptedQty;
            totRej  += item.rejectedQty;
        }

        txt << sep << "\n";
        txt << "Total Produced : " << totProd << " m\n";
        txt << "Total Defective: " << totDef  << " m\n";
        txt << "Total Accepted : " << totAcc  << " m\n";
        txt << "Total Rejected : " << totRej  << " m\n";
        txt.close();

        // ── CSV Report ────────────────────────────────────────
        std::string csvPath = REPORT_DIR + "inventory_report.csv";
        std::ofstream csv;
        if (!openFile(csv, csvPath)) return;

        csv << "BatchID,FabricType,Produced,Defective,Accepted,Rejected\n";
        for (const auto& p : productions) {
            InventoryItem item;
            computeBatchInventory(p.getBatchId(), productions, defects, item);
            csv << item.batchId   << "," << item.fabricType << ","
                << std::fixed << std::setprecision(2)
                << item.productionQty << "," << item.defectiveQty << ","
                << item.acceptedQty   << "," << item.rejectedQty  << "\n";
        }
        csv.close();

        std::cout << "  [Success] " << txtPath << "\n";
        std::cout << "  [Success] " << csvPath << "\n";

    } catch (const std::exception& e) {
        std::cerr << "  [Error] Failed to generate inventory report: "
                  << e.what() << "\n";
    }
}

// ════════════════════════════════════════════════════════════
//  5. MACHINE REPORT
// ════════════════════════════════════════════════════════════

void generateMachineReport(
    const std::vector<Machine>& machines) {

    std::cout << "\n===== Generating Machine Report =====\n";

    if (machines.empty()) {
        std::cout << "  [Warning] No machine records to report.\n";
        return;
    }

    try {
        ensureReportDirectory();

        // ── TXT Report ────────────────────────────────────────
        std::string txtPath = REPORT_DIR + "machine_report.txt";
        std::ofstream txt;
        if (!openFile(txt, txtPath)) return;

        writeTxtHeader(txt, "MACHINE REPORT");

        std::string sep(66, '-');
        txt << sep << "\n";
        txt << std::left  << std::setw(12) << "Machine ID"
            << std::setw(20) << "Machine Type"
            << std::setw(14) << "Status"
            << std::right << std::setw(16) << "Op. Hours" << "\n";
        txt << sep << "\n";

        double totalHours = 0.0;
        int running = 0, idle = 0, maintenance = 0;

        for (const auto& m : machines) {
            txt << std::left  << std::setw(12) << m.getMachineId()
                << std::setw(20) << m.getMachineType()
                << std::setw(14) << m.getStatus()
                << std::right << std::setw(14) << std::fixed
                << std::setprecision(1) << m.getOperatingHours()
                << " h" << "\n";

            totalHours += m.getOperatingHours();
            if (m.getStatus() == "Running")     running++;
            else if (m.getStatus() == "Idle")   idle++;
            else if (m.getStatus() == "Maintenance") maintenance++;
        }

        txt << sep << "\n";
        txt << "Total Machines    : " << machines.size() << "\n";
        txt << "  Running         : " << running << "\n";
        txt << "  Idle            : " << idle << "\n";
        txt << "  Maintenance     : " << maintenance << "\n";
        txt << "Total Op. Hours   : " << std::fixed << std::setprecision(1)
            << totalHours << " h\n";
        txt.close();

        // ── CSV Report ────────────────────────────────────────
        std::string csvPath = REPORT_DIR + "machine_report.csv";
        std::ofstream csv;
        if (!openFile(csv, csvPath)) return;

        csv << "MachineID,MachineType,Status,OperatingHours\n";
        for (const auto& m : machines) {
            csv << m.getMachineId()   << "," << m.getMachineType() << ","
                << m.getStatus()      << ","
                << std::fixed << std::setprecision(1)
                << m.getOperatingHours() << "\n";
        }
        csv.close();

        std::cout << "  [Success] " << txtPath << "\n";
        std::cout << "  [Success] " << csvPath << "\n";

    } catch (const std::exception& e) {
        std::cerr << "  [Error] Failed to generate machine report: "
                  << e.what() << "\n";
    }
}

// ════════════════════════════════════════════════════════════
//  6. OVERALL SUMMARY REPORT
// ════════════════════════════════════════════════════════════

void generateOverallSummary(
    const std::vector<Production>& productions,
    const std::vector<Defect>& defects,
    const std::vector<Machine>& machines) {

    std::cout << "\n===== Generating Overall Summary Report =====\n";

    try {
        ensureReportDirectory();

        std::string txtPath = REPORT_DIR + "overall_summary.txt";
        std::ofstream txt;
        if (!openFile(txt, txtPath)) return;

        std::string border(50, '=');
        std::string sep(50, '-');

        txt << border << "\n";
        txt << "  OVERALL PRODUCTION SUMMARY\n";
        txt << "  Textile Production & Defect Monitoring System\n";
        txt << "  Generated: " << getCurrentDateTime() << "\n";
        txt << border << "\n\n";

        // ── Production overview ───────────────────────────────
        txt << sep << "\n";
        txt << "  PRODUCTION OVERVIEW\n";
        txt << sep << "\n";
        txt << "  Total Batches : " << productions.size() << "\n";

        if (productions.empty()) {
            txt << "  No production data available.\n\n";
        } else {
            // Reuse computeAnalytics() from Analytics module
            AnalyticsSummary s = computeAnalytics(productions, defects);

            txt << std::fixed << std::setprecision(2);
            txt << "  Total Production      : " << s.totalProductionQty << " m\n";
            txt << "  Total Defective       : " << s.totalDefectiveQty  << " m\n";
            txt << "  Total Accepted        : " << s.totalAcceptedQty   << " m\n";
            txt << "  Overall Defect %      : " << s.overallDefectPercent << " %\n";
            txt << "  Production Efficiency : " << s.productionEfficiency << " %\n";
            txt << "  Quality Status        : " << s.qualityStatus << "\n";
            txt << "  Most Common Defect    : " << s.mostCommonDefect;
            if (s.mostCommonCount > 0)
                txt << " (" << s.mostCommonCount << " records)";
            txt << "\n";
            txt << "  Worst Batch           : " << s.worstBatchId;
            if (s.worstBatchPercent > 0)
                txt << " (" << s.worstBatchPercent << " %)";
            txt << "\n\n";
        }

        // ── Defect overview ───────────────────────────────────
        txt << sep << "\n";
        txt << "  DEFECT OVERVIEW\n";
        txt << sep << "\n";
        txt << "  Total Defect Records : " << defects.size() << "\n\n";

        // ── Machine overview ──────────────────────────────────
        txt << sep << "\n";
        txt << "  MACHINE OVERVIEW\n";
        txt << sep << "\n";
        txt << "  Total Machines : " << machines.size() << "\n";

        if (!machines.empty()) {
            int running = 0, idleCount = 0, maint = 0;
            double totalHrs = 0.0;

            for (const auto& m : machines) {
                totalHrs += m.getOperatingHours();
                if (m.getStatus() == "Running")          running++;
                else if (m.getStatus() == "Idle")        idleCount++;
                else if (m.getStatus() == "Maintenance") maint++;
            }

            txt << "    Running      : " << running << "\n";
            txt << "    Idle         : " << idleCount << "\n";
            txt << "    Maintenance  : " << maint << "\n";
            txt << "  Total Op. Hours: " << std::fixed << std::setprecision(1)
                << totalHrs << " h\n";
        }

        txt << "\n" << border << "\n";
        txt << "  END OF SUMMARY\n";
        txt << border << "\n";
        txt.close();

        std::cout << "  [Success] " << txtPath << "\n";

    } catch (const std::exception& e) {
        std::cerr << "  [Error] Failed to generate overall summary: "
                  << e.what() << "\n";
    }
}
