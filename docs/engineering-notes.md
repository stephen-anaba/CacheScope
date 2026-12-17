Engineering Notes — CacheScope


Table of Contents

1. Architecture Decisions & Design Rationale
2. Current API Contract
3. Standard Development Workflow
4. CI/CD & Infrastructure Learnings
5. Performance Observations
6. Development Log (By Iteration)
7. Consolidated Pending Tasks

Architecture Decisions & Design Rationale


Layered Architecture

CacheScope follows a strict layered architecture. Existing working implementations should be preserved unless a verified issue requires modification:
• API Routes (backend/src/api/): Handle HTTP requests and JSON serialization.
• Application Controllers (backend/src/application/): Coordinate domain operations and enforce configuration limits.
• Cache & CacheSet (backend/src/cache/): Manage cache storage, indexing, and line states.
• Replacement Policies (backend/src/cache/): Implement eviction strategies (LRU, FIFO, RANDOM).
• SimulationManager (backend/src/simulation/): Coordinate simulation workflows and thread safety via the simulation mutex.
• MetricsManager (backend/src/simulation/): Maintain and reset simulation metrics.
• TraceParser: Handle memory trace parsing.

Build & Dependency Separation

• Core Static Library (cachescope_core): Decoupled production logic from the cachescope_backend executable entry point (CMakeLists.txt, backend/CMakeLists.txt) so unit tests can link against production code cleanly.
• Test Isolation: Catch2 v3 (fetched via CMake FetchContent with CTest) is linked exclusively to the test executable (backend/tests/CMakeLists.txt) and never becomes a runtime dependency of the production backend.
• Language & Standards: Maintain C++17 compatibility across all changes and include explanatory comments where they improve maintainability.

Concurrency & State Rationale

• Shared Policy Ownership: Cache sets share a replacement-policy instance via std::shared_ptr, protected by the simulation mutex.
• Pre-Configuration State (HTTP 409): Requesting /api/cache before POST /api/configure intentionally returns HTTP 409 Conflict to accurately represent an invalid unconfigured application state.

Current API Contract


Method	Endpoint	Purpose	Notes
GET
	/	Application information	Returns API ID, version, and available endpoints (200 OK)
GET
	/api/health	Health check	Independent of cache configuration (200 OK)
GET
	/api/status	Simulation configuration status	Inspect current configuration
GET
	/api/cache	Complete cache snapshot	Full visualization data; returns 409 Conflict if unconfigured
GET
	/api/cache/summary	Lightweight cache statistics	Aggregate counts (sets, valid, invalid, dirty lines)
GET
	/api/metrics	Simulation metrics	Hits, misses, hit/miss rates
POST
	/api/configure	Configure cache	Must be called prior to /api/cache or /api/trace
POST
	/api/access	Process memory access	Single memory access step
POST
	/api/trace	Execute memory trace	Batch trace execution
POST
	/api/reset	Reset simulation	Clears lines/metrics while preserving configuration


Standard Development Workflow

• Automated Launcher Script:bash
chmod +x scripts/dev.sh
./scripts/dev.sh
Use code with caution.
• Manual Configure & Build:bash
cmake -S . -B build -G Ninja
cmake --build build --target cachescope_backend --parallel 2
Use code with caution.
• Manual Startup & Verification:bash
./build/backend/cachescope_backend
# Server listens at http://localhost:18080
curl -i http://localhost:18080/api/health
curl http://localhost:18080/api/cache/summary
curl http://localhost:18080/api/metrics
Use code with caution.

CI/CD & Infrastructure Learnings


GitHub Actions — Project Board Export Workflow Failure

• Status: Resolved

Problem

The GitHub Actions workflow responsible for exporting the GitHub Project Kanban board into BOARD_STATUS.md repeatedly failed during execution with authentication, permission, and syntax errors:
text
error: your authentication token is missing required scopes
remote: Permission to <repo> denied to github-actions[bot]
fatal: unable to access repository: 403
Use code with caution.
Additional failures included invalid YAML syntax, unsupported permission declarations (projects: read), and malformed shell quoting.

Root Cause

1. Insufficient PAT Scopes: The Personal Access Token lacked read:org, read:discussion, and project scopes required for GitHub Projects API access.
2. Missing Workflow Permissions: The workflow lacked contents: write to push generated Markdown files back to the repository.
3. Invalid YAML Structure: Indentation errors and invalid keys (projects: read) caused workflow parsing failures.
4. Malformed Shell Quoting: Incorrect quoting around git config --global user.email caused shell execution errors.

Solution

1. Regenerated PAT: Created a new token with repo, read:org, read:discussion, and project scopes, stored in secret PROJECT_ACCESS_TOKEN.
2. Fixed Workflow Permissions:yaml
permissions:
  contents: write
Use code with caution.
3. Validated YAML: Cleaned up indentation/whitespace and validated locally using:bash
yamllint .github/workflows/export-kanban.yml
Use code with caution.
4. Fixed Shell Quoting:bash
git config --global user.email '41898282+github-actions[bot]@users.noreply.github.com'
Use code with caution.

Key Takeaways

• GitHub Projects API access requires dedicated PAT scopes (project, read:org, read:discussion) beyond standard repo permissions.
• GitHub Actions workflow permissions: blocks are separate from PAT scopes.
• Running yamllint locally catches subtle indentation errors before pushing workflow changes.
• Process automation introduces operational complexity that should be documented early.

Performance Observations

• Full Cache Snapshot Serialization Overhead: Serializing a standard 32 KiB, 4-way set-associative cache with 64-byte blocks requires serializing 128 sets and 512 cache lines per GET /api/cache request. Retaining GET /api/cache for full visualization while introducing GET /api/cache/summary avoids full-tree JSON serialization when only aggregate line counts are needed.

Development Log (By Iteration)


Iteration 001 — Backend HTTP Routing and Request Validation

• Status: In progress
• Focus: Native backend integration and Crow API routing.

Issue 001 — Root URL Returns 404

• Component: API Layer (backend/src/api/routes.cpp)
• Problem: Accessing http://localhost:18080/ returned HTTP 404 because no handler was registered for /.
• Resolution: Register GET / returning application metadata, API ID, version info, and available endpoints (HTTP 200).

Issue 002 — Missing Health Endpoint

• Component: API Layer (backend/src/api/routes.cpp)
• Problem: Planned endpoint GET /api/health was not registered in the route implementation.
• Resolution: Register GET /api/health returning {"success": true, "status": "healthy"} (HTTP 200).
• Verification: curl -i http://localhost:18080/api/health

Issue 003 — Insufficient JSON Numeric Validation

• Component: API Layer (backend/src/api/routes.cpp)
• Problem: requiredUnsigned() only checked whether a JSON field was numeric before converting it, failing to explicitly reject negative, fractional, non-finite, or out-of-range values.
• Resolution: Strengthen validation to check field existence, JSON numeric type, non-negativity, integer representation, finiteness, and conversion range. Enforce configuration limits in the controller and return HTTP 400 on invalid input.

Issue 004 — Native Build Verification

• Component: Build System (CMakeLists.txt, backend/CMakeLists.txt)
• Problem: Build configuration and unreferenced source files (backend/src/hash/hash_set.cpp, backend/src/simulation/simulator.cpp) have not been independently audited.
• Resolution: Review all declared source files, target dependencies, and compiler warnings before adding unlinked files.

Iteration 002 — Development Workflow and Replacement Policy Integration

• Status: Implementation proposed; verification pending.

Issue DEV-001 — Repetitive Backend Build and Startup Commands

• Component: Development Infrastructure (scripts/dev.sh)
• Problem: Starting CacheScope required running separate CMake build and binary launch commands manually.
• Resolution: Introduced scripts/dev.sh to locate project root, configure CMake, build cachescope_backend (--parallel 2), verify the executable exists, and launch it.

Issue CFG-001 — RANDOM Replacement Policy Not Registered

• Component: Application Layer (backend/src/application/configuration_controller.cpp)
• Problem: RandomPolicy existed in the cache layer, but ConfigurationController::createPolicy() only registered LRU and FIFO.
• Resolution: Include ../cache/random_policy.h and register "RANDOM":cpp
if (policyName == "RANDOM") {
    return std::make_shared<RandomPolicy>();
}
Use code with caution.

Issue CACHE-001 — Cache Reset Verification

• Component: Cache Layer (backend/src/cache/cache.cpp, backend/src/cache/cache_set.cpp)
• Finding: Cache::reset() resets every set and restarts the logical timestamp; CacheSet::reset() invalidates all lines.
