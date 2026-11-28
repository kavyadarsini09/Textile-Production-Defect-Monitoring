# Integration Testing Report

**Project:** Textile Production and Defect Monitoring System  
**Date:** 2026-11-28  
**Environment:** Windows, `g++.exe (MinGW.org GCC-6.3.0-1) 6.3.0` (`Thread model: win32`), `Python` HTTP server on `http://localhost:8080`, headless browser verification.

---

## 1. Environment & Build Findings

| Check | Result |
| :--- | :--- |
| `cmake` availability | **Not installed** (`where.exe cmake` returned not found) |
| `build\textile_server.exe` | **Not present** (`False`) |
| `g++` version & thread model | `MinGW.org GCC-6.3.0-1`, `Thread model: win32` |
| C++17 CLI compilation (`g++ -std=c++1z ...`) | **Failed** — GCC 6.3.0 lacks C++17 `<filesystem>` (`ReportGenerator.cpp:40`) and C++17 structured bindings (`Analytics.cpp:173`). Crow also requires CMake + POSIX threads (`std::thread`/`std::mutex`) or MSVC. |

---

## 2. Test Execution Matrix

> **Rule:** Only tests actually executed in this environment are marked **Pass** or **Fail**. Tests requiring the compiled C++17 Crow server or CLI binary are marked **Not Executed (Blocked)** because the local toolchain (`CMake` + C++17 compiler with `<filesystem>` and `<thread>`) is not installed.

### 1. Backend & Crow Server

| ID | Test Case | Expected Result | Actual Result | Status |
| :--- | :--- | :--- | :--- | :--- |
| B-01 | Compile C++17 project (`CMake` + `textile_server`) | `CMakeLists.txt` fetches Asio/Crow and compiles `textile_server.exe` and `textile_cli.exe` with 0 errors. | `cmake` is not installed; `g++` 6.3.0 (`win32` threads) failed on `<filesystem>` and structured bindings. | **Fail (Blocked by Environment Toolchain)** |
| B-02 | Start Crow REST API server on port `18080` | Server starts and listens on `http://localhost:18080`. | Cannot start `textile_server.exe` without compilation. | **Not Executed (Blocked)** |
| B-03 | Test all REST API endpoints (`GET/POST /api/production`, `/api/defects`, `/api/machines`, `GET /api/analytics`, `/api/inventory`, `/api/reports`) | Endpoints return valid JSON and appropriate HTTP status codes (`200`, `201`, `400`, `404`, `409`). | Backend binary not built. | **Not Executed (Blocked)** |

### 2. Production Management

| ID | Test Case | Expected Result | Actual Result | Status |
| :--- | :--- | :--- | :--- | :--- |
| P-01 | Add a production batch via API/UI | Record validated, returned with HTTP `201`, saved to `backend/data/production.csv`. | Not executed against live backend (server not built). | **Not Executed (Blocked)** |
| P-02 | View all production batches | `GET /api/production` returns all rows from `production.csv` in the UI table. | Not executed against live backend. | **Not Executed (Blocked)** |
| P-03 | Search production by Batch ID | Matching batch row(s) displayed in table/console. | Not executed against live backend. | **Not Executed (Blocked)** |

### 3. Defect Monitoring

| ID | Test Case | Expected Result | Actual Result | Status |
| :--- | :--- | :--- | :--- | :--- |
| D-01 | Add a defect record | Record validated against `production.csv` and saved to `backend/data/defects.csv`. | Not executed against live backend. | **Not Executed (Blocked)** |
| D-02 | Search defects by Batch ID | Matching defect rows displayed. | Not executed against live backend. | **Not Executed (Blocked)** |
| D-03 | Invalid quantities & unknown Batch IDs | Rejected with HTTP `400`/`404` and clear error message; CSV unchanged. | Not executed against live backend. | **Not Executed (Blocked)** |

### 4. Quality Analysis

| ID | Test Case | Expected Result | Actual Result | Status |
| :--- | :--- | :--- | :--- | :--- |
| Q-01 | Verify defect %, accepted quantity, and quality status | `Accepted = Produced - Defective`, `Defect % = (Defective / Produced) * 100`, thresholds mapped correctly. | Not executed against live backend. | **Not Executed (Blocked)** |

### 5. Machine Management

| ID | Test Case | Expected Result | Actual Result | Status |
| :--- | :--- | :--- | :--- | :--- |
| M-01 | Add a machine & persist to `machines.csv` | `POST /api/machines` validates and saves record to `backend/data/machines.csv`. | Not executed against live backend. | **Not Executed (Blocked)** |
| M-02 | Update machine status | Status updated (`Running`/`Idle`/`Maintenance`) and persisted to `machines.csv`. | Not executed against live backend. | **Not Executed (Blocked)** |

### 6. Inventory Management

| ID | Test Case | Expected Result | Actual Result | Status |
| :--- | :--- | :--- | :--- | :--- |
| I-01 | Verify total production, accepted, and rejected fabric | `GET /api/inventory` returns non-negative totals matching `production.csv` and `defects.csv`. | Not executed against live backend. | **Not Executed (Blocked)** |

### 7. Production Analytics

| ID | Test Case | Expected Result | Actual Result | Status |
| :--- | :--- | :--- | :--- | :--- |
| A-01 | Verify overall totals, efficiency, and most common defect | `GET /api/analytics` returns accurate aggregates, efficiency %, and most common defect type. | Not executed against live backend. | **Not Executed (Blocked)** |

### 8. Report Generation

| ID | Test Case | Expected Result | Actual Result | Status |
| :--- | :--- | :--- | :--- | :--- |
| R-01 | Generate TXT & CSV reports via `GET /api/reports` | All 6 TXT reports and 5 CSV reports generated in `reports/` without modifying `backend/data/*.csv`. | Not executed against live backend. | **Not Executed (Blocked)** |

### 9. Frontend Website (Executed on `http://localhost:8080`)

| ID | Test Case | Expected Result | Actual Result | Status |
| :--- | :--- | :--- | :--- | :--- |
| F-01 | Open website Dashboard (`index.html`) | Page renders cleanly with title `Dashboard \| Textile Production & Defect Monitoring`, sidebar, topbar, and KPI cards. | Rendered cleanly with 0 uncaught console errors. | **Pass** |
| F-02 | Navigate across all 8 sidebar pages | All 8 pages (`index.html`, `production.html`, `defects.html`, `quality.html`, `machines.html`, `inventory.html`, `analytics.html`, `reports.html`) load with HTTP 200. | All 8 pages loaded cleanly with HTTP 200 and matching page headings. | **Pass** |
| F-03 | Submit production/defect forms and verify persistence on refresh | Form submits via `fetch()`, saves to CSV, and persists across page reload. | Blocked because C++ Crow server is not running. | **Not Executed (Blocked)** |

### 10. Error Handling

| ID | Test Case | Expected Result | Actual Result | Status |
| :--- | :--- | :--- | :--- | :--- |
| E-01 | Submit Production form with empty fields (Frontend) | Inline validation alert `All fields are required.` displayed; no API call made. | Displayed `All fields are required.` inline; table remained unchanged. | **Pass** |
| E-02 | Unavailable backend (`http://localhost:18080` offline) | Topbar pill shows `Backend Offline`; error banner shows `Backend server is unavailable at http://localhost:18080. Please start the C++ Crow server.`; form submission shows error without fake success. | Verified across all 8 pages and on submitting valid Production form (`B999`): pill showed `Backend Offline`, error banner displayed exact message, and no fake record was added. | **Pass** |
| E-03 | Duplicate IDs, invalid values, missing CSV files (Backend) | Backend returns `409`/`400` and handles missing CSVs gracefully. | Not executed against live backend. | **Not Executed (Blocked)** |

---

## 3. Summary of Remaining Issues

1. **Missing C++17 / CMake Toolchain on Test Machine:**
   * `CMake` (3.15+) is not installed.
   * `C:\MinGW\bin\g++.exe` is `MinGW.org GCC 6.3.0-1` (`win32` threads), which does not support `<filesystem>`, structured bindings, or `<thread>`/`<mutex>` required by Crow.
   * **Resolution:** Install **MSYS2 MinGW-w64** (GCC 13+ with POSIX threads + CMake) or **Visual Studio Build Tools (MSVC + CMake)**, then build `textile_server.exe` via CMake and re-run all **Not Executed (Blocked)** tests above.
