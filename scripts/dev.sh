
#!/usr/bin/env bash

# CacheScope Development Launcher
#
# This script:
# 1. Locates the CacheScope project root.
# 2. Configures CMake using Ninja.
# 3. Compiles the backend.
# 4. Verifies the backend executable.
# 5. Launches the backend.
#
# Usage:
#   ./scripts/dev.sh
#
# Build directory:
#   build-ninja/
#
# Build generator:
#   Ninja

set -Eeuo pipefail

# --------------------------------------------------
# PROJECT CONFIGURATION
# --------------------------------------------------

# Resolve the project root independently of the
# current working directory.
PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

BUILD_DIR="${PROJECT_ROOT}/build-ninja"

EXECUTABLE="${BUILD_DIR}/backend/cachescope_backend"

# Limit parallel compilation to two jobs.
BUILD_JOBS=2

# --------------------------------------------------
# HELPER FUNCTIONS
# --------------------------------------------------

print_header() {
    echo
    echo "========================================"
    echo "          CacheScope Development"
    echo "========================================"
    echo
}

print_step() {
    echo
    echo ">>> $1"
    echo
}

handle_error() {
    echo
    echo "ERROR: CacheScope development script failed."
    echo "Check the command output above for details."
    exit 1
}

trap handle_error ERR

# --------------------------------------------------
# STEP 1: CONFIGURE PROJECT
# --------------------------------------------------

print_header

print_step "Configuring CacheScope with CMake and Ninja..."

cmake -S "${PROJECT_ROOT}" \
      -B "${BUILD_DIR}" \
      -G Ninja

# --------------------------------------------------
# STEP 2: BUILD BACKEND
# --------------------------------------------------

print_step "Building CacheScope backend..."

cmake --build "${BUILD_DIR}" \
    --target cachescope_backend \
    --parallel "${BUILD_JOBS}"

# --------------------------------------------------
# STEP 3: VERIFY EXECUTABLE
# --------------------------------------------------

if [[ ! -x "${EXECUTABLE}" ]]; then
    echo "ERROR: Backend executable was not found:"
    echo "${EXECUTABLE}"
    exit 1
fi

# --------------------------------------------------
# STEP 4: START BACKEND
# --------------------------------------------------

print_step "Starting CacheScope backend..."

echo "Application: CacheScope"
echo "Build:       build-ninja"
echo "Generator:   Ninja"
echo "Address:     http://localhost:18080"
echo "Health:      http://localhost:18080/api/health"
echo
echo "Press Ctrl+C to stop the server."
echo

# Replace the shell process with the backend.
# This allows termination signals to reach the backend.
exec "${EXECUTABLE}"

