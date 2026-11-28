cmake_minimum_required(VERSION 3.15)
project(TextileProductionMonitoring LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

# ── Fetch Standalone Asio (required by Crow) ──────────────────
FetchContent_Declare(
    asio
    GIT_REPOSITORY https://github.com/chriskohlhoff/asio.git
    GIT_TAG        asio-1-28-0
)
FetchContent_MakeAvailable(asio)

set(ASIO_INCLUDE_DIR "${asio_SOURCE_DIR}/asio/include" CACHE PATH "Asio include dir" FORCE)
add_definitions(-DASIO_STANDALONE)

# ── Fetch Crow C++ Microframework ─────────────────────────────
set(CROW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CROW_BUILD_TESTS    OFF CACHE BOOL "" FORCE)
set(CROW_FEATURES       OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    Crow
    GIT_REPOSITORY https://github.com/CrowCpp/Crow.git
    GIT_TAG        v1.2.0
)
FetchContent_MakeAvailable(Crow)

# ── Shared Backend Business Logic Sources ─────────────────────
set(BACKEND_CORE_SOURCES
    backend/src/Production.cpp
    backend/src/Defect.cpp
    backend/src/QualityAnalysis.cpp
    backend/src/Machine.cpp
    backend/src/Inventory.cpp
    backend/src/Analytics.cpp
    backend/src/ReportGenerator.cpp
)

# ── 1. Existing Console Application ───────────────────────────
add_executable(textile_cli
    backend/src/main.cpp
    ${BACKEND_CORE_SOURCES}
)
target_include_directories(textile_cli PRIVATE backend/include)

# ── 2. Crow REST API Server ───────────────────────────────────
add_executable(textile_server
    backend/src/Server.cpp
    ${BACKEND_CORE_SOURCES}
)
target_include_directories(textile_server PRIVATE
    backend/include
    ${asio_SOURCE_DIR}/asio/include
)
target_link_libraries(textile_server PRIVATE Crow::Crow)

if(WIN32)
    target_link_libraries(textile_server PRIVATE ws2_32 wsock32)
endif()
