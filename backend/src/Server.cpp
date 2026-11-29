/*
 * ============================================================
 *  Server.cpp
 *  Textile Production and Defect Monitoring System
 * ------------------------------------------------------------
 *  Crow C++17 REST API server running on http://localhost:18080.
 *  Reuses all existing C++ classes, calculation functions,
 *  report generators, and CSV persistence without modifying
 *  existing backend modules.
 *
 *  Endpoints:
 *    GET  /api/production
 *    POST /api/production
 *    GET  /api/defects
 *    POST /api/defects
 *    GET  /api/machines
 *    POST /api/machines
 *    GET  /api/analytics
 *    GET  /api/inventory
 *    GET  /api/reports
 * ============================================================
 */

#include "crow.h"

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <mutex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

// Reuse existing backend modules
#include "Production.h"
#include "Defect.h"
#include "QualityAnalysis.h"
#include "Machine.h"
#include "Inventory.h"
#include "Analytics.h"
#include "ReportGenerator.h"

namespace {

const std::string PRODUCTION_FILE = "backend/data/production.csv";
const std::string DEFECT_FILE     = "backend/data/defects.csv";
const std::string MACHINE_FILE    = "backend/data/machines.csv";

std::mutex g_dataMutex;

crow::json::wvalue makeErrorJson(const std::string& message) {
    crow::json::wvalue err;
    err["error"] = message;
    return err;
}

double sumDefectiveForBatchLocal(const std::vector<Defect>& defects,
                                 const std::string& batchId) {
    double total = 0.0;
    for (const auto& d : defects) {
        if (d.getBatchId() == batchId) {
            total += d.getDefectiveMetres();
        }
    }
    return total;
}

bool isValidMachineStatus(const std::string& status) {
    return status == "Running" || status == "Idle" || status == "Maintenance";
}

bool isValidSeverity(const std::string& severity) {
    return severity == "Low" || severity == "Medium" || severity == "High";
}

std::string readFileText(const std::string& path) {
    std::ifstream in(path);
    if (!in.is_open()) {
        return "";
    }
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

// ── Custom CORS Middleware ────────────────────────────────────
// Crow v1.2.0 intercepts OPTIONS inside handle_initial() and returns 204
// while http_connection.h unconditionally writes Content-Length: 0, which
// violates RFC 7230 for 204 responses and triggers 502 behind proxies.
// Converting OPTIONS responses to 200 OK with explicit CORS headers in
// after_handle ensures preflight requests succeed cleanly.
struct CorsMiddleware {
    struct context {};

    void before_handle(crow::request& req, crow::response& res, context&) {
        if (req.method == crow::HTTPMethod::Options) {
            res.code = 200;
            res.body.clear();
            res.set_header("Access-Control-Allow-Origin", "*");
            res.set_header("Access-Control-Allow-Methods", "GET, POST, PUT, OPTIONS");
            res.set_header("Access-Control-Allow-Headers", "Content-Type, Accept");
            res.end();
        }
    }

    void after_handle(crow::request& req, crow::response& res, context&) {
        res.set_header("Access-Control-Allow-Origin", "*");
        res.set_header("Access-Control-Allow-Methods", "GET, POST, PUT, OPTIONS");
        res.set_header("Access-Control-Allow-Headers", "Content-Type, Accept");

        if (req.method == crow::HTTPMethod::Options) {
            res.code = 200;
            res.body.clear();
        }
    }
};

} // namespace

int main() {
    crow::App<CorsMiddleware> app;

    // ── GET / (Health check) ──────────────────────────────────
    CROW_ROUTE(app, "/").methods("GET"_method)([]() {
        crow::json::wvalue res;
        res["status"]  = "ok";
        res["service"] = "Textile Production and Defect Monitoring API";
        return crow::response(200, res);
    });

    // ── GET /api/production ───────────────────────────────────
    CROW_ROUTE(app, "/api/production").methods("GET"_method)([]() {
        try {
            std::lock_guard<std::mutex> lock(g_dataMutex);
            std::vector<Production> productions = loadFromFile(PRODUCTION_FILE);

            crow::json::wvalue res;
            crow::json::wvalue::list items;
            for (const auto& p : productions) {
                crow::json::wvalue obj;
                obj["batchId"]        = p.getBatchId();
                obj["fabricType"]     = p.getFabricType();
                obj["machineId"]      = p.getMachineId();
                obj["quantityMetres"] = p.getQuantityMetres();
                obj["productionDate"] = p.getProductionDate();
                items.push_back(std::move(obj));
            }
            res["records"] = std::move(items);
            res["count"]   = productions.size();
            return crow::response(200, res);
        } catch (const std::exception& e) {
            return crow::response(500, makeErrorJson(std::string("Failed to load production records: ") + e.what()));
        }
    });

    // ── POST /api/production ──────────────────────────────────
    CROW_ROUTE(app, "/api/production").methods("POST"_method)([](const crow::request& req) {
        try {
            auto body = crow::json::load(req.body);
            if (!body) {
                return crow::response(400, makeErrorJson("Invalid JSON payload."));
            }

            if (!body.has("batchId") || !body.has("fabricType") ||
                !body.has("machineId") || !body.has("quantityMetres") ||
                !body.has("productionDate")) {
                return crow::response(400, makeErrorJson("Missing required production fields."));
            }

            std::string batchId        = body["batchId"].s();
            std::string fabricType     = body["fabricType"].s();
            std::string machineId      = body["machineId"].s();
            double      quantityMetres = body["quantityMetres"].d();
            std::string productionDate = body["productionDate"].s();

            if (batchId.empty() || fabricType.empty() || machineId.empty() || productionDate.empty()) {
                return crow::response(400, makeErrorJson("Text fields cannot be empty."));
            }
            if (quantityMetres <= 0.0) {
                return crow::response(400, makeErrorJson("Quantity must be greater than zero."));
            }

            std::lock_guard<std::mutex> lock(g_dataMutex);
            std::vector<Production> productions = loadFromFile(PRODUCTION_FILE);

            bool duplicate = std::any_of(
                productions.begin(), productions.end(),
                [&batchId](const Production& p) { return p.getBatchId() == batchId; }
            );
            if (duplicate) {
                return crow::response(409, makeErrorJson("Batch ID \"" + batchId + "\" already exists."));
            }

            productions.emplace_back(batchId, fabricType, machineId, quantityMetres, productionDate);
            saveToFile(productions, PRODUCTION_FILE);

            crow::json::wvalue res;
            res["message"]        = "Production record saved.";
            res["batchId"]        = batchId;
            res["fabricType"]     = fabricType;
            res["machineId"]      = machineId;
            res["quantityMetres"] = quantityMetres;
            res["productionDate"] = productionDate;
            return crow::response(201, res);
        } catch (const std::exception& e) {
            return crow::response(500, makeErrorJson(std::string("Server error saving production: ") + e.what()));
        }
    });

    // ── GET /api/defects ──────────────────────────────────────
    CROW_ROUTE(app, "/api/defects").methods("GET"_method)([]() {
        try {
            std::lock_guard<std::mutex> lock(g_dataMutex);
            std::vector<Defect> defects = loadDefectsFromFile(DEFECT_FILE);

            crow::json::wvalue res;
            crow::json::wvalue::list items;
            for (const auto& d : defects) {
                crow::json::wvalue obj;
                obj["defectId"]        = d.getDefectId();
                obj["batchId"]         = d.getBatchId();
                obj["defectType"]      = d.getDefectType();
                obj["defectiveMetres"] = d.getDefectiveMetres();
                obj["severity"]        = d.getSeverity();
                obj["description"]     = d.getDescription();
                items.push_back(std::move(obj));
            }
            res["records"] = std::move(items);
            res["count"]   = defects.size();
            return crow::response(200, res);
        } catch (const std::exception& e) {
            return crow::response(500, makeErrorJson(std::string("Failed to load defect records: ") + e.what()));
        }
    });

    // ── POST /api/defects ─────────────────────────────────────
    CROW_ROUTE(app, "/api/defects").methods("POST"_method)([](const crow::request& req) {
        try {
            auto body = crow::json::load(req.body);
            if (!body) {
                return crow::response(400, makeErrorJson("Invalid JSON payload."));
            }

            if (!body.has("defectId") || !body.has("batchId") ||
                !body.has("defectType") || !body.has("defectiveMetres") ||
                !body.has("severity") || !body.has("description")) {
                return crow::response(400, makeErrorJson("Missing required defect fields."));
            }

            std::string defectId        = body["defectId"].s();
            std::string batchId         = body["batchId"].s();
            std::string defectType      = body["defectType"].s();
            double      defectiveMetres = body["defectiveMetres"].d();
            std::string severity        = body["severity"].s();
            std::string description     = body["description"].s();

            if (defectId.empty() || batchId.empty() || defectType.empty() || description.empty()) {
                return crow::response(400, makeErrorJson("All defect fields are required."));
            }
            if (defectiveMetres <= 0.0) {
                return crow::response(400, makeErrorJson("Defective metres must be greater than zero."));
            }
            if (!isValidSeverity(severity)) {
                return crow::response(400, makeErrorJson("Severity must be Low, Medium, or High."));
            }

            std::lock_guard<std::mutex> lock(g_dataMutex);
            std::vector<Production> productions = loadFromFile(PRODUCTION_FILE);
            std::vector<Defect>     defects     = loadDefectsFromFile(DEFECT_FILE);

            bool duplicateDefect = std::any_of(
                defects.begin(), defects.end(),
                [&defectId](const Defect& d) { return d.getDefectId() == defectId; }
            );
            if (duplicateDefect) {
                return crow::response(409, makeErrorJson("Defect ID \"" + defectId + "\" already exists."));
            }

            auto prodIt = std::find_if(
                productions.begin(), productions.end(),
                [&batchId](const Production& p) { return p.getBatchId() == batchId; }
            );
            if (prodIt == productions.end()) {
                return crow::response(404, makeErrorJson("Batch ID \"" + batchId + "\" does not exist."));
            }

            double alreadyDefective = sumDefectiveForBatchLocal(defects, batchId);
            if (alreadyDefective + defectiveMetres > prodIt->getQuantityMetres()) {
                return crow::response(400, makeErrorJson("Total defective metres cannot exceed batch production quantity."));
            }

            defects.emplace_back(defectId, batchId, defectType, defectiveMetres, severity, description);
            saveDefectsToFile(defects, DEFECT_FILE);

            crow::json::wvalue res;
            res["message"]         = "Defect record saved.";
            res["defectId"]        = defectId;
            res["batchId"]         = batchId;
            res["defectType"]      = defectType;
            res["defectiveMetres"] = defectiveMetres;
            res["severity"]        = severity;
            res["description"]     = description;
            return crow::response(201, res);
        } catch (const std::exception& e) {
            return crow::response(500, makeErrorJson(std::string("Server error saving defect: ") + e.what()));
        }
    });

    // ── GET /api/machines ─────────────────────────────────────
    CROW_ROUTE(app, "/api/machines").methods("GET"_method)([]() {
        try {
            std::lock_guard<std::mutex> lock(g_dataMutex);
            std::vector<Machine> machines = loadMachinesFromFile(MACHINE_FILE);

            crow::json::wvalue res;
            crow::json::wvalue::list items;
            for (const auto& m : machines) {
                crow::json::wvalue obj;
                obj["machineId"]      = m.getMachineId();
                obj["machineType"]    = m.getMachineType();
                obj["status"]         = m.getStatus();
                obj["operatingHours"] = m.getOperatingHours();
                items.push_back(std::move(obj));
            }
            res["records"] = std::move(items);
            res["count"]   = machines.size();
            return crow::response(200, res);
        } catch (const std::exception& e) {
            return crow::response(500, makeErrorJson(std::string("Failed to load machine records: ") + e.what()));
        }
    });

    // ── POST /api/machines ────────────────────────────────────
    CROW_ROUTE(app, "/api/machines").methods("POST"_method)([](const crow::request& req) {
        try {
            auto body = crow::json::load(req.body);
            if (!body) {
                return crow::response(400, makeErrorJson("Invalid JSON payload."));
            }

            if (!body.has("machineId") || !body.has("machineType") ||
                !body.has("status") || !body.has("operatingHours")) {
                return crow::response(400, makeErrorJson("Missing required machine fields."));
            }

            std::string machineId      = body["machineId"].s();
            std::string machineType    = body["machineType"].s();
            std::string status         = body["status"].s();
            double      operatingHours = body["operatingHours"].d();

            if (machineId.empty() || machineType.empty()) {
                return crow::response(400, makeErrorJson("Machine ID and Machine Type cannot be empty."));
            }
            if (!isValidMachineStatus(status)) {
                return crow::response(400, makeErrorJson("Status must be Running, Idle, or Maintenance."));
            }
            if (operatingHours < 0.0) {
                return crow::response(400, makeErrorJson("Operating hours cannot be negative."));
            }

            std::lock_guard<std::mutex> lock(g_dataMutex);
            std::vector<Machine> machines = loadMachinesFromFile(MACHINE_FILE);

            bool duplicate = std::any_of(
                machines.begin(), machines.end(),
                [&machineId](const Machine& m) { return m.getMachineId() == machineId; }
            );
            if (duplicate) {
                return crow::response(409, makeErrorJson("Machine ID \"" + machineId + "\" already exists."));
            }

            machines.emplace_back(machineId, machineType, status, operatingHours);
            saveMachinesToFile(machines, MACHINE_FILE);

            crow::json::wvalue res;
            res["message"]        = "Machine record saved.";
            res["machineId"]      = machineId;
            res["machineType"]    = machineType;
            res["status"]         = status;
            res["operatingHours"] = operatingHours;
            return crow::response(201, res);
        } catch (const std::exception& e) {
            return crow::response(500, makeErrorJson(std::string("Server error saving machine: ") + e.what()));
        }
    });

    // ── GET /api/analytics ────────────────────────────────────
    CROW_ROUTE(app, "/api/analytics").methods("GET"_method)([]() {
        try {
            std::lock_guard<std::mutex> lock(g_dataMutex);
            std::vector<Production> productions = loadFromFile(PRODUCTION_FILE);
            std::vector<Defect>     defects     = loadDefectsFromFile(DEFECT_FILE);

            AnalyticsSummary summary = computeAnalytics(productions, defects);

            crow::json::wvalue res;
            res["totalBatches"]         = summary.totalBatches;
            res["totalProductionQty"]   = summary.totalProductionQty;
            res["totalDefectiveQty"]    = summary.totalDefectiveQty;
            res["totalAcceptedQty"]     = summary.totalAcceptedQty;
            res["overallDefectPercent"] = summary.overallDefectPercent;
            res["productionEfficiency"] = summary.productionEfficiency;
            res["qualityStatus"]        = summary.qualityStatus;
            res["mostCommonDefect"]     = summary.mostCommonDefect;
            res["mostCommonCount"]      = summary.mostCommonCount;
            res["worstBatchId"]         = summary.worstBatchId;
            res["worstBatchPercent"]    = summary.worstBatchPercent;

            crow::json::wvalue::list batchItems;
            for (const auto& p : productions) {
                QualityResult qr;
                if (analyzeOneBatch(p.getBatchId(), productions, defects, qr)) {
                    crow::json::wvalue b;
                    b["batchId"]       = qr.batchId;
                    b["fabricType"]    = qr.fabricType;
                    b["productionQty"] = qr.productionQty;
                    b["defectiveQty"]  = qr.defectiveQty;
                    b["acceptedQty"]   = qr.acceptedQty;
                    b["defectPercent"] = qr.defectPercent;
                    b["qualityStatus"] = qr.qualityStatus;
                    batchItems.push_back(std::move(b));
                }
            }
            res["batches"] = std::move(batchItems);

            return crow::response(200, res);
        } catch (const std::exception& e) {
            return crow::response(500, makeErrorJson(std::string("Failed to compute analytics: ") + e.what()));
        }
    });

    // ── GET /api/inventory ────────────────────────────────────
    CROW_ROUTE(app, "/api/inventory").methods("GET"_method)([]() {
        try {
            std::lock_guard<std::mutex> lock(g_dataMutex);
            std::vector<Production> productions = loadFromFile(PRODUCTION_FILE);
            std::vector<Defect>     defects     = loadDefectsFromFile(DEFECT_FILE);

            double totalProduced  = 0.0;
            double totalDefective = 0.0;
            double totalAccepted  = 0.0;
            double totalRejected  = 0.0;

            crow::json::wvalue::list items;
            for (const auto& p : productions) {
                InventoryItem item;
                if (computeBatchInventory(p.getBatchId(), productions, defects, item)) {
                    totalProduced  += item.productionQty;
                    totalDefective += item.defectiveQty;
                    totalAccepted  += item.acceptedQty;
                    totalRejected  += item.rejectedQty;

                    crow::json::wvalue obj;
                    obj["batchId"]       = item.batchId;
                    obj["fabricType"]    = item.fabricType;
                    obj["productionQty"] = item.productionQty;
                    obj["defectiveQty"]  = item.defectiveQty;
                    obj["acceptedQty"]   = item.acceptedQty;
                    obj["rejectedQty"]   = item.rejectedQty;
                    items.push_back(std::move(obj));
                }
            }

            crow::json::wvalue res;
            res["totalProduction"] = totalProduced;
            res["totalDefective"]  = totalDefective;
            res["totalAccepted"]   = totalAccepted;
            res["totalRejected"]   = totalRejected;
            res["batches"]         = std::move(items);

            return crow::response(200, res);
        } catch (const std::exception& e) {
            return crow::response(500, makeErrorJson(std::string("Failed to compute inventory: ") + e.what()));
        }
    });

    // ── GET /api/reports ──────────────────────────────────────
    CROW_ROUTE(app, "/api/reports").methods("GET"_method)([]() {
        try {
            std::lock_guard<std::mutex> lock(g_dataMutex);
            std::vector<Production> productions = loadFromFile(PRODUCTION_FILE);
            std::vector<Defect>     defects     = loadDefectsFromFile(DEFECT_FILE);
            std::vector<Machine>    machines    = loadMachinesFromFile(MACHINE_FILE);

            // Reuse existing ReportGenerator functions to write TXT & CSV files
            generateProductionReport(productions);
            generateDefectReport(defects);
            generateQualityReport(productions, defects);
            generateInventoryReport(productions, defects);
            generateMachineReport(machines);
            generateOverallSummary(productions, defects, machines);

            crow::json::wvalue res;
            res["productionTxt"] = readFileText(REPORT_DIR + "production_report.txt");
            res["productionCsv"] = readFileText(REPORT_DIR + "production_report.csv");
            res["defectTxt"]     = readFileText(REPORT_DIR + "defect_report.txt");
            res["defectCsv"]     = readFileText(REPORT_DIR + "defect_report.csv");
            res["qualityTxt"]    = readFileText(REPORT_DIR + "quality_report.txt");
            res["qualityCsv"]    = readFileText(REPORT_DIR + "quality_report.csv");
            res["inventoryTxt"]  = readFileText(REPORT_DIR + "inventory_report.txt");
            res["inventoryCsv"]  = readFileText(REPORT_DIR + "inventory_report.csv");
            res["machineTxt"]    = readFileText(REPORT_DIR + "machine_report.txt");
            res["machineCsv"]    = readFileText(REPORT_DIR + "machine_report.csv");
            res["summaryTxt"]    = readFileText(REPORT_DIR + "overall_summary.txt");

            return crow::response(200, res);
        } catch (const std::exception& e) {
            return crow::response(500, makeErrorJson(std::string("Failed to generate reports: ") + e.what()));
        }
    });

    std::uint16_t port = 18080;
    if (const char* envPort = std::getenv("PORT")) {
        std::string portStr(envPort);
        if (!portStr.empty()) {
            try {
                std::size_t pos = 0;
                int parsed = std::stoi(portStr, &pos);
                if (pos == portStr.size() && parsed >= 1 && parsed <= 65535) {
                    port = static_cast<std::uint16_t>(parsed);
                }
            } catch (const std::exception&) {
                port = 18080;
            }
        }
    }

    app.port(port).multithreaded().run();
    return 0;
}
