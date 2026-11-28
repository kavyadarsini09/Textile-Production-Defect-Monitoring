# Integration Testing & Offline Verification Report

**Project:** Textile Production and Defect Monitoring System  
**Date:** 2026-11-29
**Toolchain:** `g++.exe (Rev7, Built by MSYS2 project) 16.2.0` (`-std=c++17`), Crow `v1.2.0`, Standalone Asio `1.28.0`
**OS Environment:** Windows 11 with **Smart App Control ON** (Code Integrity Event IDs `3077` & `3033`, Policy ID `0283ac0f-fff1-49ae-ada1-8a933130cad6`).

---

## 1. Offline Code, Compiler & Static Verification (Executed)

These checks were actually executed without bypassing Windows security policies.

| ID | Check | Expected Result | Actual Result | Status |
| :--- | :--- | :--- | :--- | :--- |
| O-01 | Compiler upgrade & PATH check (`g++ --version`) | Modern C++17 GCC (13+) active ahead of legacy GCC 6.3.0. | `C:\msys64\ucrt64\bin\g++.exe` (`16.2.0`) verified first in PATH. | **PASS** |
| O-02 | Compile `textile_cli.exe` (`-std=c++17 -Wall -Wextra`) | All 7 modules + `main.cpp` (including `Analytics.cpp` structured bindings and `ReportGenerator.cpp` `<filesystem>`) compile cleanly. | `CLI_EXIT=0`, 0 errors, 0 warnings. | **PASS** |
| O-03 | Compile `textile_server.exe` (`-std=c++17 -Wall -Wextra`) | `Server.cpp` + all 7 modules + Crow/Asio + `-lws2_32 -lwsock32` compile and link cleanly. | `SERVER_EXIT=0`, 0 errors, 0 warnings. | **PASS** |
| O-04 | Strict offline syntax check (`-fsyntax-only -Wall -Wextra`) | All 9 `.cpp` files pass syntax and warning checks. | `SYNTAX_EXIT=0`, 0 warnings. | **PASS** |
| O-05 | CSV schema & initial data inspection | `production.csv`, `defects.csv`, `machines.csv` have valid headers matching C++ `load*` / `save*` functions. | Verified headers:<br>- `BatchID,FabricType,MachineID,Quantity,Date`<br>- `DefectID,BatchID,DefectType,DefectiveMetres,Severity,Description`<br>- `MachineID,MachineType,Status,OperatingHours` | **PASS** |
| O-06 | Frontend-to-Backend API contract audit | JSON keys, HTTP methods, and CORS headers match between `frontend/js/*.js` and `backend/src/Server.cpp`. | All 9 endpoints and JSON keys match exactly (`api.js`, `app.js`, `production.js`, `defects.js`, `quality.js`, `machines.js`, `inventory.js`, `analytics.js`, `reports.js`). | **PASS** |
| O-07 | Frontend pages & navigation (`http://localhost:8080`) | All 8 HTML pages load with HTTP 200 and 0 uncaught JS errors. | Verified all 8 pages in browser with 0 console errors. | **PASS** |
| O-08 | Offline frontend validation & backend-unavailable handling | Empty form shows inline error; offline backend shows `Backend Offline` pill and error banner without fake success. | Verified on `production.html` (`All fields are required.` and `Backend server is unavailable at http://localhost:18080...`). | **PASS** |

---

## 2. Live Runtime Integration Tests (Blocked by Windows Smart App Control)

> **Important:** None of the live runtime tests below were marked **PASS** because Windows Code Integrity blocks execution of unsigned local binaries (`Event ID 3077` / `Event ID 3033`).

| ID | Test Case | Expected Result | Actual Result | Status |
| :--- | :--- | :--- | :--- | :--- |
| L-01 | Start `textile_server.exe` on `http://localhost:18080` | Crow server starts and listens on port `18080`. | Blocked by Windows Smart App Control (`An Application Control policy has blocked this file`, Event IDs `3077`/`3033`). | **FAIL (Blocked by OS Policy)** |
| L-02 | `GET` / `POST /api/production` & `production.csv` persistence | Returns/saves JSON (`200`/`201`) and persists to `backend/data/production.csv`. | `Unable to connect to the remote server` (`textile_server.exe` could not start). | **NOT EXECUTED (Blocked)** |
| L-03 | `GET` / `POST /api/defects` & `defects.csv` persistence | Validates batch existence & capacity, returns JSON, persists to `backend/data/defects.csv`. | Not executed (server blocked). | **NOT EXECUTED (Blocked)** |
| L-04 | `GET` / `POST /api/machines` & `machines.csv` persistence | Validates status & hours, returns JSON, persists to `backend/data/machines.csv`. | Not executed (server blocked). | **NOT EXECUTED (Blocked)** |
| L-05 | `GET /api/analytics` & `GET /api/inventory` | Returns live quality, efficiency, and inventory JSON. | Not executed (server blocked). | **NOT EXECUTED (Blocked)** |
| L-06 | `GET /api/reports` | Generates TXT/CSV files in `reports/` and returns contents. | Not executed (server blocked). | **NOT EXECUTED (Blocked)** |
| L-07 | Live frontend form submission & page refresh persistence | Forms save via `fetch()` to C++ backend and persist across browser reload. | Not executed against live backend (server blocked). | **NOT EXECUTED (Blocked)** |

---

## 3. Configuration & Dependency Findings

1. **Windows Smart App Control (Primary Runtime Blocker):**
   * Event IDs `3077` & `3033` (Policy ID `0283ac0f-fff1-49ae-ada1-8a933130cad6`) block unsigned executables (`textile_server.exe`, `textile_cli.exe`, and MSYS2 `cmake.exe` / `pacman.exe`).
   * **Impact:** Code compiles cleanly with `g++` 16.2.0, but compiled `.exe` binaries cannot run on this machine unless digitally signed or executed in an environment where local developer binaries are permitted.
2. **`.gitignore` & `third_party/`:**
   * `third_party/asio` and `third_party/Crow` were cloned locally so `g++` can compile `textile_server.exe` without `cmake.exe`. Adding `third_party/` to `.gitignore` is recommended before any future Git commit/push so third-party headers are not committed.
3. **CSV Comma Escaping (Minor Data Consideration):**
   * `Production.cpp`, `Defect.cpp`, and `Machine.cpp` use simple comma-delimited serialization (`std::getline(ss, field, ',')`). Non-last text fields (`batchId`, `fabricType`, `machineId`, `defectType`, `machineType`) should not contain commas.
