# ============================================================
#  Stage 1: Builder (C++17, CMake, Ninja, GCC, Git)
# ============================================================
FROM debian:bookworm-slim AS builder

RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    cmake \
    ninja-build \
    git \
    ca-certificates \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /src

# Copy only CMake configuration and backend sources/data
# (excludes local Windows binaries, build/, and third_party/)
COPY CMakeLists.txt ./
COPY backend/ ./backend/

# Configure and build the Crow REST API server (FetchContent pulls Asio & Crow)
RUN cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release && \
    cmake --build build --target textile_server -j"$(nproc)"

# ============================================================
#  Stage 2: Minimal Runtime Image
# ============================================================
FROM debian:bookworm-slim AS runtime

RUN apt-get update && apt-get install -y --no-install-recommends \
    libstdc++6 \
    ca-certificates \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

# Copy compiled server binary and initial CSV data structure
COPY --from=builder /src/build/textile_server /app/textile_server
COPY --from=builder /src/backend/data/ /app/backend/data/

# Ensure persistent data and report directories exist
RUN mkdir -p /app/backend/data /app/reports

# Local default port (Server.cpp reads cloud PORT env var when provided)
EXPOSE 18080

CMD ["/app/textile_server"]
