# Engineering Notes — CacheScope

## Table of Contents
1. [Architecture Decisions & Design Rationale](#architecture-decisions--design-rationale)
2. [Current API Contract](#current-api-contract)
3. [Standard Development Workflow](#standard-development-workflow)
4. [CI/CD & Infrastructure Learnings](#cicd--infrastructure-learnings)
5. [Performance Observations](#performance-observations)
6. [Development Log (By Iteration)](#development-log-by-iteration)
7. [Consolidated Pending Tasks](#consolidated-pending-tasks)

---

## Architecture Decisions & Design Rationale

### Layered Architecture
CacheScope follows a strict layered architecture. Existing working implementations should be preserved unless a verified issue requires modification:
* **API Routes (`backend/src/api/`):** Handle HTTP requests and JSON serialization.
* **Application Controllers (`backend/src/application/`):** Coordinate domain operations and enforce configuration limits.
* **Cache & CacheSet (`backend/src/cache/`):** Manage cache storage, indexing, and line states.
* **Replacement Policies (`backend/src/cache/`):** Implement eviction strategies (`LRU`, `FIFO`, `RANDOM`).
* **SimulationManager (`backend/src/simulation/`):** Coordinate simulation workflows and thread safety via the simulation mutex.
* **MetricsManager (`backend/src/simulation/`):** Maintain and reset simulation metrics.
* **TraceParser:** Handle memory trace parsing.

### Build & Dependency Separation
* **Core Static Library (`cachescope_core`):** Decoupled production logic from the `cachescope_backend` executable entry point (`CMakeLists.txt`, `backend/CMakeLists.txt`) so unit tests can link against production code cleanly.
* **Test Isolation:** `Catch2 v3` (fetched via CMake `FetchContent` with `CTest`) is linked exclusively to the test executable (`backend/tests/CMakeLists.txt`) and never becomes a runtime dependency of the production backend.
* **Language & Standards:** Maintain **C++17 compatibility** across all changes and include explanatory comments where they improve maintainability.

### Concurrency & State Rationale
* **Shared Policy Ownership:** Cache sets share a replacement-policy instance via `std::shared_ptr`, protected by the simulation mutex.
* **Pre-Configuration State (`HTTP 409`):** Requesting `/api/cache` before `POST /api/configure` intentionally returns `HTTP 409 Conflict` to accurately represent an invalid unconfigured application state.

---

## Current API Contract

| Method | Endpoint | Purpose | Notes |
| :--- | :--- | :--- | :--- |
| `GET` | `/` | Application information | Returns API ID, version, and available endpoints (`200 OK`) |
| `GET` | `/api/health` | Health check | Independent of cache configuration (`200 OK`) |
| `GET` | `/api/status` | Simulation configuration status | Inspect current configuration |
| `GET` | `/api/cache` | Complete cache snapshot | Full visualization data; returns `409 Conflict` if unconfigured |
| `GET` | `/api/cache/summary` | Lightweight cache statistics | Aggregate counts (sets, valid, invalid, dirty lines) |
| `GET` | `/api/metrics` | Simulation metrics | Hits, misses, hit/miss rates |
| `POST` | `/api/configure` | Configure cache | Must be called prior to `/api/cache` or `/api/trace` |
| `POST` | `/api/access` | Process memory access | Single memory access step |
| `POST` | `/api/trace` | Execute memory trace | Batch trace execution |
| `POST` | `/api/reset` | Reset simulation | Clears lines/metrics while preserving configuration |

---

## Standard Development Workflow

* **Automated Launcher Script:**
  ```bash
  chmod +x scripts/dev.sh
  ./scripts/dev.sh
  ```
* **Manual Configure & Build:**
  ```bash
  cmake -S . -B build -G Ninja
  cmake --build build --target cachescope_backend --parallel 2
  ```
* **Manual Startup & Verification:**
  ```bash
  ./build/backend/cachescope_backend
  # Server listens at http://localhost:18080
  curl -i http://localhost:18080/api/health
  curl http://localhost:18080/api/cache/summary
  curl http://localhost:18080/api/metrics
  ```

---

## CI/CD & Infrastructure Learnings

### GitHub Actions — Project Board Export Workflow Failure
* **Status:** Resolved

#### Problem
The GitHub Actions workflow responsible for exporting the GitHub Project Kanban board into `BOARD_STATUS.md` repeatedly failed during execution with authentication, permission, and syntax errors:
```text
error: your authentication token is missing required scopes
remote: Permission to <repo> denied to github-actions[bot]
fatal: unable to access repository: 403
```
Additional failures included invalid YAML syntax, unsupported permission declarations (`projects: read`), and malformed shell quoting.

#### Root Cause
1. **Insufficient PAT Scopes:** The Personal Access Token lacked `read:org`, `read:discussion`, and `project` scopes required for GitHub Projects API access.
2. **Missing Workflow Permissions:** The workflow lacked `contents: write` to push generated Markdown files back to the repository.
3. **Invalid YAML Structure:** Indentation errors and invalid keys (`projects: read`) caused workflow parsing failures.
4. **Malformed Shell Quoting:** Incorrect quoting around `git config --global user.email` caused shell execution errors.

#### Solution
1. **Regenerated PAT:** Created a new token with `repo`, `read:org`, `read:discussion`, and `project` scopes, stored in secret `PROJECT_ACCESS_TOKEN`.
2. **Fixed Workflow Permissions:**
   ```yaml
   permissions:
     contents: write
   ```
3. **Validated YAML:** Cleaned up indentation/whitespace and validated locally using:
   ```bash
   yamllint .github/workflows/export-kanban.yml
   ```
4. **Fixed Shell Quoting:**
   ```bash
   git config --global user.email '41898282+github-actions[bot]@https://github.com'
   ```

#### Key Takeaways
* GitHub Projects API access requires dedicated PAT scopes (`project`, `read:org`, `read:discussion`) beyond standard `repo` permissions.
* GitHub Actions workflow `permissions:` blocks are separate from PAT scopes.
* Running `yamllint` locally catches subtle indentation errors before pushing workflow changes.
* Process automation introduces operational complexity that should be documented early.

---

## Performance Observations

* **Full Cache Snapshot Serialization Overhead:** Serializing a standard 32 KiB, 4-way set-associative cache with 64-byte blocks requires serializing **128 sets and 512 cache lines** per `GET /api/cache` request. Retaining `GET /api/cache` for full visualization while introducing `GET /api/cache/summary` avoids full-tree JSON serialization when only aggregate line counts are needed.

---

## Development Log (By Iteration)

### Iteration 001 — Backend HTTP Routing and Request Validation
* **Status:** In progress
* **Focus:** Native backend integration and Crow API routing.

#### Issue 001 — Root URL Returns 404
* **Component:** API Layer (`backend/src/api/routes.cpp`)
* **Problem:** Accessing `http://localhost:18080/` returned HTTP 404 because no handler was registered for `/`.
* **Resolution:** Register `GET /` returning application metadata, API ID, version info, and available endpoints (`HTTP 200`).

#### Issue 002 — Missing Health Endpoint
* **Component:** API Layer (`backend/src/api/routes.cpp`)
* **Problem:** Planned endpoint `GET /api/health` was not registered in the route implementation.
* **Resolution:** Register `GET /api/health` returning `{"success": true, "status": "healthy"}` (`HTTP 200`).
* **Verification:** `curl -i http://localhost:18080/api/health`

#### Issue 003 — Insufficient JSON Numeric Validation
* **Component:** API Layer (`backend/src/api/routes.cpp`)
* **Problem:** `requiredUnsigned()` only checked whether a JSON field was numeric before converting it, failing to explicitly reject negative, fractional, non-finite, or out-of-range values.
* **Resolution:** Strengthen validation to check field existence, JSON numeric type, non-negativity, integer representation, finiteness, and conversion range. Enforce configuration limits in the controller and return `HTTP 400` on invalid input.

#### Issue 004 — Native Build Verification
* **Component:** Build System (`CMakeLists.txt`, `backend/CMakeLists.txt`)
* **Problem:** Build configuration and unreferenced source files (`backend/src/hash/hash_set.cpp`, `backend/src/simulation/simulator.cpp`) have not been independently audited.
* **Resolution:** Review all declared source files, target dependencies, and compiler warnings before adding unlinked files.

---

### Iteration 002 — Development Workflow and Replacement Policy Integration
* **Status:** Implementation proposed; verification pending.

#### Issue DEV-001 — Repetitive Backend Build and Startup Commands
* **Component:** Development Infrastructure (`scripts/dev.sh`)
* **Problem:** Starting CacheScope required running separate CMake build and binary launch commands manually.
* **Resolution:** Introduced `scripts/dev.sh` to locate project root, configure CMake, build `cachescope_backend` (`--parallel 2`), verify the executable exists, and launch it.

#### Issue CFG-001 — RANDOM Replacement Policy Not Registered
* **Component:** Application Layer (`backend/src/application/configuration_controller.cpp`)
* **Problem:** `RandomPolicy` existed in the cache layer, but `ConfigurationController::createPolicy()` only registered `LRU` and `FIFO`.
* **Resolution:** Include `../cache/random_policy.h` and register `"RANDOM"`:
  ```cpp
  if (policyName == "RANDOM") {
      return std::make_shared<RandomPolicy>();
  }
  ```

#### Issue CACHE-001 — Cache Reset Verification
* **Component:** Cache Layer (`backend/src/cache/cache.cpp`, `backend/src/cache/cache_set.cpp`)
* **Finding:** `Cache::reset()` resets every set and restarts the logical timestamp; `CacheSet::reset()` invalidates all lines.
* **Verification Needed:** Confirm `CacheLine::invalidate()` clears valid/dirty flags, tag, last access timestamp, and insertion timestamp while preserving cache dimensions and policy.

#### Issue METRICS-001 — Metrics Reset and Consistency
* **Component:** Simulation Layer (`backend/src/simulation/metrics_manager.cpp`)
* **Finding:** `metrics_ = Metrics{};` properly resets counters and rates.
* **Required Invariants:**
  * `totalAccesses = hits + misses`
  * When `totalAccesses > 0`: `hitRate + missRate = 1.0`
  * When `totalAccesses == 0`: `hitRate = 0.0` and `missRate = 0.0`

---

### Iteration 003 — Cache Reset Verification and Snapshot Optimization
* **Status:** Implementation reviewed; summary endpoint proposed.

#### Issue CACHE-002 — CacheLine Reset Metadata
* **Component:** Cache Layer (`backend/src/cache/cache_line.h`)
* **Status:** Verified by source inspection. `CacheLine::invalidate()` properly clears tag, valid state, dirty state, LRU access timestamp, and FIFO insertion timestamp. No changes required.

#### Issue POLICY-001 & POLICY-002 — LRU & FIFO Replacement
* **Component:** Cache Layer (`lru_policy.h`, `fifo_policy.h`)
* **Status:** Verified by source inspection.
  * **LRU:** Selects line with smallest last-access timestamp; updates timestamp on hits via `onAccess()`.
  * **FIFO:** Selects line with smallest insertion timestamp; does not modify timestamp on hits.

#### Issue POLICY-003 — Shared Replacement Policy Ownership
* **Component:** Cache Layer (`cache.h`, `cache_set.h`)
* **Status:** Architecture reviewed. Retain `std::shared_ptr` policy ownership across sets, protected by the simulation mutex. Use deterministic seeds when testing `RandomPolicy`.

#### Issue API-001 — Large Cache Snapshot Responses
* **Component:** API Layer (`backend/src/api/routes.cpp`)
* **Status:** Implementation proposed; runtime verification pending.
* **Resolution:** Retain `GET /api/cache` for full snapshots and introduce `GET /api/cache/summary` for aggregate cache statistics.

---

### Iteration 004 — Automated Testing and Containerization Planning
* **Status:** Planned
* **TEST-001 (Unit Test Framework):** Introduce `Catch2` + `CTest` organized by Cache, Application, Simulation, and Utilities.
* **TEST-002 (RANDOM Reproducibility):** Use seeded `RandomPolicy` constructor in unit tests to verify deterministic victim selection and valid index bounds.
* **TEST-003 (Dirty Eviction Regression):** Test `WRITE` hits followed by conflict misses on full sets to verify dirty vs. clean eviction flags and metrics updates.
* **TEST-004 (Reset Regression):** Verify full state reset across lines, dirty bits, replacement metadata, logical timestamps, and metrics while preserving configuration and policy.
* **CONTAINER-001 & CONTAINER-002 (Podman Containerization):** Create multi-stage `Dockerfile`, Compose file, and `.dockerignore` targeting Ubuntu 24.04, C++17, CMake 3.20+, Ninja, Crow 1.3.5, non-root runtime user, binding Crow to `0.0.0.0:18080` with HTTP health checks.

---

### Iteration 005 — Developer Workflow, API State, and Core Library Refactoring
* **Status:** Implementation provided; verification pending.
* **ISSUE-DEV-001 / ISSUE-API-001 / ISSUE-API-002:** Implementation provided for `scripts/dev.sh`, `GET /`, and `GET /api/health`; local runtime verification pending.
* **ISSUE-API-003 (Pre-Configuration State):** Confirmed `GET /api/cache` returns `HTTP 409` prior to configuration and `HTTP 200` afterward.
* **ISSUE-DEV-002 (Container Binding):** Explicitly bind Crow server to `0.0.0.0` so published container ports accept host traffic.
* **EN-001 / EN-002 / EN-003 (CMake & Catch2 Refactor):**
  * Extracted `cachescope_core` static library (`CMakeLists.txt`, `backend/CMakeLists.txt`).
  * Integrated `Catch2 v3` via `FetchContent` (`backend/tests/CMakeLists.txt`, `backend/tests/test_cache_line.cpp`).
  * **Verification Status Note:** CMake configuration, core library separation, Catch2 integration, `CacheLine` tests, and CTest discovery are structured, though final build/test results remain marked pending independent verification.

---

## Consolidated Pending Tasks

### Runtime & API Verification
* Execute `./scripts/dev.sh` locally to verify automated build and startup.
* Verify `GET /`, `GET /api/health`, `GET /api/cache/summary`, and `POST /api/configure` (with `LRU`, `FIFO`, and `RANDOM`) at runtime.
* Verify JSON numeric validation rejects negative, fractional, and out-of-bounds values with `HTTP 400`.
* Verify `GET /api/cache` returns `HTTP 409` before configuration and `HTTP 200` after configuration.

### Automated Unit & Regression Testing (`Catch2` / `CTest`)
* Independently verify CMake build, `Catch2` compilation, and `test_cache_line.cpp` discovery.
* Expand unit test suite to cover:
  * `AddressMapper`
  * `CacheSet` and `Cache` (clean and dirty evictions, reset preservation)
  * `LRUPolicy`, `FIFOPolicy`, and seeded `RandomPolicy`
  * `MetricsManager` invariants and reset behavior
  * `TraceParser`
  * `SimulationManager`
  * Custom `HashSet`
* Add HTTP integration tests and execute full backend regression suite.

### Architecture & Containerization
* Audit unlinked source files (`backend/src/hash/hash_set.cpp` and `backend/src/simulation/simulator.cpp`) to establish responsibilities and dependencies.
* Implement Podman containerization (`Dockerfile`, Compose configuration, `.dockerignore`, `0.0.0.0:18080` binding, non-root runtime user, and health check).
* Finalize the frontend API contract.

### AddressMapper Tests
| Item                                  | Status   |
| :---                                  | :---     |
| AddressMapper implementation reviewed | Complete |
| Addressmapper test cases created      | Proposed |
| CMake test registration               | Proposed |
| Compilation                           | Complete |
| AddressMapper tests                   | Complete |
| Full regression suite                 | Complete |

# Priority 3: `CacheSet`

**Status:** Implementation reviewed; tests prepared; verification pending.

## Implementation Reviewed

**Reviewed files:**
* `backend/src/cache/cache_set.h`
* `backend/src/cache/cache_set.cpp`
* `backend/src/cache/cache_line.h`
* `backend/src/cache/replacement_policy.h`
* `backend/src/cache/lru_policy.h`
* `backend/src/cache/fifo_policy.h`
* `backend/src/cache/random_policy.h`

> No production-code changes were required during the initial review.

## Planned Test Coverage

- [ ] `CacheSet` initialization and associativity
- [ ] Rejection of zero associativity
- [ ] Rejection of null replacement policies
- [ ] Insertion into invalid cache lines
- [ ] Cache hits and duplicate prevention
- [ ] Cache misses
- [ ] Read and write operations
- [ ] Dirty-state management
- [ ] FIFO eviction
- [ ] Evicted tag reporting
- [ ] Dirty and clean eviction reporting
- [ ] LRU replacement integration
- [ ] Random replacement integration
- [ ] `CacheSet` reset
- [ ] Insertion after reset

## Architectural Observations

1. `CacheSet` delegates victim selection to `ReplacementPolicy`.
2. `CacheLine` owns replacement timestamps and dirty state.
3. FIFO uses insertion timestamps, while LRU uses last-access timestamps.
4. `RandomPolicy` maintains internal generator state.
5. `CacheSet::reset()` invalidates lines but does not reset replacement-policy internal state.

> [!NOTE]
> The fifth observation is not currently considered a defect because the existing LRU and FIFO policies are stateless. The implications for `RandomPolicy` should be reviewed when replacement-policy testing is completed.

## Build Workflow

* The existing `scripts/dev.sh` remains the primary backend development launcher.
* It uses the existing `build/` directory and preserves its configured CMake generator.
* Automated tests use the separate `build-ninja/` directory.
* This separation avoids CMake generator conflicts and preserves existing build artifacts.

## Verification

**Pending execution:**
- [ ] `CacheSet` targeted tests
- [ ] Complete Catch2 regression suite
- [ ] Backend startup through `scripts/dev.sh`

## Files Added or Modified

* `backend/tests/test_cache_set.cpp` — proposed.
* `backend/tests/CMakeLists.txt` — updated to register `CacheSet` tests.

> No production implementation changes are currently proposed.

# DEC-002: Separate Development and Automated Testing Workflows

**Status:** Accepted

## Context

CacheScope uses an existing development launcher, `scripts/dev.sh`, which configures, builds, and starts the backend using the project's existing `build/` directory.

The project also uses Ninja for automated testing.

> [!IMPORTANT]
> CMake does not allow multiple generators to share the same configured build directory.

## Decision

Maintain separate build workflows for local development and automated testing.

### Development Workflow

```bash
./scripts/dev.sh
```

This continues using the existing `build/` directory and its configured generator.

### Automated Testing Workflow

```bash
cmake -S . -B build-ninja -G Ninja -DBUILD_TESTING=ON
cmake --build build-ninja --parallel 2
ctest --test-dir build-ninja --output-on-failure
```

## Rationale

* Preserve the existing development workflow.
* Avoid disrupting the working backend launcher.
* Prevent CMake generator conflicts.
* Keep automated testing reproducible.
* Support future containerized builds using Ninja.

## Consequences

* Development and testing builds maintain separate compiled artifacts.
* Developers must use the correct build directory for each workflow (`build/` vs. `build-ninja/`).
* Neither workflow should unnecessarily reconfigure the other's build directory.

## CacheSet Test Discovery — CMake Registration Issue

* **Issue:** `CacheSet` tests were not discovered by Catch2.
* **Root cause:** `test_cache_set.cpp` existed in `backend/tests/`, but was omitted from the `cachescope_tests` executable in `backend/tests/CMakeLists.txt`.
* **Fix:** Added the `CacheSet` test source to the executable configuration.
* **Additional observation:** The tests directory already contains source files for `Cache`, replacement policies, `MetricsManager`, `SimulationManager`, `TraceParser`, and `HashSet`.
* **Verification:** Pending recompilation and targeted test execution.
* **Production changes:** None.

# Cache Integration and Reset Verification

## Overview

Completed the cache integration testing milestone for **CacheScope**, a configurable CPU cache simulator implemented in C++17.

The objective was to verify that the individual cache components work correctly together through the main `Cache` interface.

## Replacement Policy Integration

Verified the integration of all three replacement policies:

* **FIFO (First-In, First-Out):** Evicts the cache line with the oldest insertion timestamp.
* **LRU (Least Recently Used):** Evicts the cache line with the oldest last-access timestamp.
* **Random:** Selects a replacement victim using a uniformly distributed random index.

FIFO and LRU replacement metadata is maintained directly within `CacheLine`, keeping the replacement policy implementations stateless.

Integration tests verify the resulting cache contents rather than relying unnecessarily on fixed cache-way positions.

## Cache Access and Eviction

Verified the following behaviors:

* Cache hits and misses.
* Memory read and write operations.
* Dirty-line marking.
* Cache-line insertion.
* Clean cache-line eviction.
* Dirty cache-line eviction.
* Independent contents across cache sets.
* Correct address decomposition and set selection.

The `CacheSet` implementation preserves the evicted line's tag and dirty state before inserting a replacement.

The `CacheAccessResult` reports whether an access resulted in a hit, eviction, or dirty eviction.

## Cache Reset

Verified that `Cache::reset()`:

* Invalidates all cache lines.
* Clears dirty flags.
* Resets cache-line tags and replacement metadata.
* Restarts the logical access timestamp at zero.
* Preserves the original cache configuration.

Additional tests verify that accesses after reset behave as new cache accesses.

## Testing and Validation

The project uses **Catch2 v3.16.1** and **CTest**.

Validation was performed using:

```bash
cmake --build build-ninja
ctest --test-dir build-ninja --output-on-failure
```

The cache integration tests were also executed directly:

```bash
./build-ninja/backend/tests/cachescope_tests "[cache]"
```

**Final test results:**

* **Total CTest tests:** 72
* **Passed:** 72
* **Failed:** 0
* **Cache-related Catch2 test cases:** 35
* **Catch2 assertions passed:** 170

All existing tests passed.

## Engineering Decisions

* The existing production implementations of `Cache`, `CacheSet`, `CacheLine`, and the replacement policies were retained.
* The LRU integration test compilation issue was resolved by restoring the existing test helper.
* FIFO and LRU integration tests were improved to verify actual cache contents rather than assuming specific physical cache-way positions.
* No unnecessary production-code rewrites were introduced.

## Milestone Status

* **Completed:** Cache integration and reset verification.
* The current implementation passes all 72 registered CTest tests.
* Future development can proceed with the existing cache architecture and test suite as the regression baseline.

# Trace-driven simulation integration

**Objective:** Establish comprehensive automated test coverage for trace-driven cache simulation.

## Architecture reviewed
- `TraceParser` independently parses and validates memory traces.
- `SimulationManager` orchestrates sequential trace execution.
- `CacheResolutionController` handles individual cache accesses and metrics recording.
- `MetricsManager` maintains simulation statistics.
- API `/api/trace` validates complete trace input before execution.

## Implementation
- Added `SimulationManager` test coverage.
- Added `MetricsManager` test coverage.
- Removed duplicate `TraceParser` test registration from CMake.
- Preserved the existing production architecture.
- Deferred the `Simulator` abstraction because existing components already provide the required responsibilities.

## Status
- **Verification:** Pending Ninja build and complete CTest execution.
- **Next milestone:** Verify trace-driven simulation, resolve any test failures, and confirm API integration and simulation-state consistency.

## 1. Cache Architecture

Completed the core cache simulation architecture using C++17.

**Implemented:**
- `CacheLine` and `CacheSet`.
- `AddressMapper` for memory-address decomposition.
- `Cache` for cache-access orchestration.
- Abstract `ReplacementPolicy` interface.
- LRU, FIFO, and Random replacement algorithms.
- Seedable random-number generation for reproducible simulations.
- Cache reset and timestamp management.
- Dirty cache-line tracking.
- Clean and dirty eviction reporting.

## 2. Custom Data Structures

Implemented a custom Robin Hood `HashSet` using open addressing.

**Features:**
- Robin Hood hashing for balanced probe lengths.
- 64-bit hashing using `std::hash`.
- 7-bit fingerprint optimization.
- Dynamic resizing and rehashing.
- Tombstone-based deletion.
- `Add`, `Remove`, `Contains`, `Clear`, and `Display` operations.
- Separate header and implementation files.
- Automated tests cover the `HashSet`'s supported operations.

**Planned integration:** Introduce `WorkingSetTracker` to use the `HashSet` for tracking unique memory blocks during simulation.

## 3. Trace Processing

Implemented `TraceParser` to convert memory-trace input into validated memory operations.

**Supported functionality:**
- Hexadecimal memory-address parsing.
- Read and write operations.
- Blank-line and comment handling.
- Invalid operation detection.
- Invalid hexadecimal address detection.
- 64-bit address-range validation.
- Line-specific parsing errors.
- `TraceParser` has dedicated automated tests.

## 4. Simulation and Metrics

Implemented the simulation and metrics components.

**Responsibilities:**
- `SimulationManager` coordinates trace execution.
- `CacheResolutionController` processes individual cache accesses.
- `MetricsManager` records cache-access statistics.
- `CacheAccessResult` communicates hits, misses, evictions, and dirty evictions.

**Metrics include:**
- Total accesses.
- Cache hits and misses.
- Hit and miss rates.
- Total evictions.
- Dirty evictions.

## 5. Automated Testing

**Integrated:**
- Catch2 v3.
- CTest.
- CMake.
- Ninja.

**Latest test execution:**
- **Total tests:** 132
- **Passed:** 131
- **Failed:** 1
- **Pass rate:** 99.24%

**Remaining failure:**
- `SimulationManager records metrics for every trace access`

Investigation is required to verify the integration between `SimulationManager`, `CacheResolutionController`, and `MetricsManager`.

The complete backend test suite must pass before declaring this verification milestone complete.

## 6. Development Workflow

Configured `scripts/dev.sh` to:
- Locate the project root.
- Configure CMake with Ninja.
- Build the backend executable.
- Verify executable availability.
- Launch the Crow HTTP server.

## 7. Outstanding Work

- Resolve the failing `SimulationManager` metrics integration test.
- Verify simulation and metrics reset consistency.
- Complete backend API integration testing.
- Introduce `WorkingSetTracker` using the custom `HashSet`.
- Expose working-set statistics through the API.
- Begin frontend development.
- Complete deployment and release preparation.

## 8. Next Development Milestone

**Backend Verification and Analytics Enhancement**

The immediate priority is to resolve the remaining test failure and establish a fully passing regression suite.

Following successful verification, extend CacheScope with working-set analytics using the custom Robin Hood `HashSet`.

## Custom HashSet Integration and Working-Set Analytics

### 1. Custom Robin Hood HashSet

Implemented a custom `HashSet` using open addressing and Robin Hood hashing.

The implementation currently supports:
- Open addressing without chaining.
- Robin Hood hashing for balanced probe lengths.
- 64-bit hash calculation using `std::hash`.
- 7-bit fingerprint optimization.
- Dynamic resizing and rehashing.
- Tombstone-based deletion.
- `Add`, `Remove`, `Contains`, `Clear`, and `Display` operations.
- Separate header and implementation files.

The original implementation uses `int` keys and is currently maintained as a standalone data-structures component.

### 2. Planned CacheScope Integration

The `HashSet` will be incorporated into the CacheScope backend under `backend/src/data_structures/`.

**Proposed files:**
- `hash_set.h`
- `hash_set.cpp`
- `hash_entry.h`

The `HashSet` will be adapted to support `uint64_t` keys so that it can store memory-block identifiers across the full 64-bit address range.

Additional correctness verification is required for Robin Hood insertion, tombstone handling, duplicate detection, and resizing.

### 3. WorkingSetTracker

A new `WorkingSetTracker` component will be introduced under `backend/src/simulation/`.

**Its responsibilities will include:**
- Tracking unique memory blocks accessed during simulation.
- Identifying repeated memory-block accesses.
- Tracking first-time memory-block references.
- Supporting working-set reset functionality.
- Providing working-set statistics to the simulation layer.

The custom Robin Hood `HashSet` will serve as the underlying storage for previously accessed memory-block identifiers.

Memory-block identifiers will be calculated using:

```cpp
blockId = address / blockSize
```

This ensures that addresses belonging to the same cache block are represented by the same identifier.

### 4. Compulsory-Miss Analytics

`WorkingSetTracker` will support compulsory-miss classification.

A compulsory miss occurs when a memory block is referenced for the first time.

The tracker will identify first-time block references using the `HashSet` insertion result.

For the current empty-cache simulation model, first-time references should correspond to compulsory misses.

**Planned statistics:**
- Unique memory blocks accessed.
- Repeated memory-block accesses.
- Compulsory misses.
- Compulsory miss rate.

Capacity and conflict miss classification are reserved for a future enhancement involving reference-cache models.

### 5. Simulation Integration

`WorkingSetTracker` will be integrated with the simulation workflow.

**Proposed architecture:**

```text
SimulationManager
    |
    v
CacheResolutionController
    |
    +---- Cache
    |
    +---- WorkingSetTracker
                |
                v
        Custom Robin Hood HashSet
```

`MetricsManager` will aggregate the resulting simulation statistics.

Cache contents, working-set state, and simulation metrics must remain consistent when the simulation is reset.

### 6. Frontend Analytics

A new Memory Working-Set Analytics section is planned for the CacheScope frontend.

**Planned visualizations:**
- Unique versus repeated memory-block accesses.
- Compulsory misses and compulsory miss rate.
- Working-set growth over simulation time.
- `HashSet` capacity and load factor.
- `HashSet` slot occupancy.
- Collision and probe-length visualization.
- Dynamic resizing and rehashing events.

This feature will expose the internal behavior of the custom `HashSet` and connect data-structure implementation to practical memory-access analysis.

### 7. Outstanding Work

- Resolve the remaining `SimulationManager` metrics integration test.
- Adapt `HashSet` keys to `uint64_t`.
- Verify Robin Hood insertion and tombstone correctness.
- Complete `HashSet` integration into CacheScope.
- Implement `WorkingSetTracker`.
- Implement compulsory-miss analytics.
- Integrate working-set statistics with `SimulationManager`.
- Add automated tests for working-set tracking.
- Expose analytics through the backend API.
- Implement frontend working-set visualizations.

### 8. Next Development Priority

The immediate priority remains resolving the failing `SimulationManager` metrics test.

Once the existing backend test suite passes, development will continue with `HashSet` adaptation and `WorkingSetTracker` integration.

## HashSet Adaptation and CacheScope Integration

### Implementation Status

A custom Robin Hood HashSet has been developed as a standalone
data structure.

Its original implementation supports:

- Open addressing.
- Robin Hood hashing.
- 64-bit hash calculation using std::hash.
- Seven-bit fingerprints.
- Dynamic resizing.
- Tombstone-based deletion.
- Add, Remove, Contains, Clear, and Display.

### Backend Integration

The HashSet is being moved into:

backend/src/data_structures/

Proposed files:

- hash_entry.h
- hash_set.h
- hash_set.cpp

The revised implementation changes the key type from int to
uint64_t to support the complete memory-address range.

Additional statistics have been introduced:

- Capacity.
- Element count.
- Tombstone count.
- Load factor.
- Maximum probe distance.

### Hashing and Deletion Strategy

The implementation uses Robin Hood insertion without tombstones.

When deletion introduces tombstones, the next insertion triggers
a same-capacity rehash.

This removes deleted entries before performing Robin Hood
displacement and avoids duplicate insertion caused by prematurely
reusing tombstones.

Lookup continues through deleted entries and terminates at an
empty slot.

### Planned Working-Set Integration

The HashSet will eventually support WorkingSetTracker.

WorkingSetTracker will track unique memory-block identifiers
using:

blockId = address / blockSize

Planned analytics:

- Unique memory blocks accessed.
- Repeated memory-block accesses.
- Compulsory misses.
- Compulsory miss rate.
- Working-set growth over time.

### Frontend Integration

A Memory Working-Set Analytics dashboard is planned.

It will visualize:

- Unique and repeated memory accesses.
- Compulsory misses.
- Working-set growth.
- HashSet capacity and load factor.
- HashSet slot occupancy.
- Probe lengths and collisions.
- Resizing and rehashing events.

### Current Testing Status

The latest reported backend test results are:

- 132 total tests.
- 131 passing.
- 1 failing.

The remaining failure is:

SimulationManager records metrics for every trace access.

The failure occurs because the test observes one eviction
where it expects zero.

The likely cause is that the test's cache configuration does
not have sufficient associativity for the three distinct
memory blocks mapping to the same set.

MetricsManager currently increments the eviction counter
whenever CacheAccessResult reports an eviction.

The recommended correction is to review the test's cache
configuration rather than suppress legitimate eviction
statistics.

### Next Development Priorities

1. Correct the SimulationManager metrics test.
2. Integrate the revised HashSet into cachescope_core.
3. Update and expand HashSet automated tests.
4. Implement WorkingSetTracker.
5. Implement compulsory-miss analytics.
6. Integrate working-set statistics with SimulationManager.
7. Expose working-set analytics through the backend API.
8. Implement frontend visualizations.

# HashSet Integration — Development Continuation

## Current Status

| Component | Implemented | Tested | Integrated |
|---|---|---|---|
| SimulationManager | Yes | One outstanding failure | Yes |
| MetricsManager | Yes | Existing coverage | Yes |
| Revised HashSet | Available | Pending | Pending |
| HashSet test suite | Proposed | Pending | Pending |
| WorkingSetTracker | Pending | Pending | Pending |

## SimulationManager Metrics Investigation

The failing test is:

`SimulationManager records metrics for every trace access`

The supplied test configuration uses:

- Cache size: 64 bytes
- Associativity: 4
- Block size: 8 bytes
- Replacement policy: FIFO

This produces two sets with four ways each.

The three distinct memory blocks in the test map to the
same set, but should fit within its four available ways.

Expected results:

- Total accesses: 4
- Hits: 1
- Misses: 3
- Evictions: 0
- Dirty evictions: 0
- Hit rate: 0.25
- Miss rate: 0.75

The supplied MetricsManager implementation correctly records
evictions reported by CacheAccessResult.

Further investigation of CacheSet access and victim selection
is required before changing production code.

**Status: Investigation pending.**

## HashSet CMake Integration

The proposed production source registration is:

`backend/src/data_structures/hash_set.cpp`

It is added to the existing `cachescope_core` static library.

No duplicate library target is required.

## HashSet Automated Testing

A proposed Catch2 test suite has been prepared covering:

- Empty initialization.
- Unique insertion.
- Duplicate insertion.
- 64-bit keys.
- UINT64_MAX.
- Zero-valued keys.
- Lookup.
- Deletion.
- Reinsertion following deletion.
- Tombstone handling.
- Same-capacity rehashing.
- Collision and probe behavior.
- Dynamic resizing.
- Load factor.
- Capacity statistics.
- Clear and reuse.

**Status: Test implementation proposed; compilation pending.**

## Next Steps

1. Resolve the SimulationManager eviction discrepancy.
2. Confirm the revised HashSet public API.
3. Compile and execute HashSet tests.
4. Resolve any implementation defects.
5. Run the complete regression suite.
6. Implement WorkingSetTracker.
7. Integrate compulsory-miss tracking.

# Regression Test Corrections — HashSet and SimulationManager

## HashSet uint64_t Boundary Test

**Status:** Test correction identified; execution pending.

The test for complete uint64_t support initially reported
seven elements instead of eight.

Investigation identified a duplicate value in the test input:

- `0xFFFFFFFFFFFFFFFFULL`
- `UINT64_MAX`

Both represent the same uint64_t value.

The HashSet correctly rejected the duplicate insertion.

**Resolution:**
- Removed the duplicate test value.
- Added explicit duplicate insertion verification.
- Retained coverage for UINT64_MAX and UINT64_MAX - 1.

No production implementation changes required.

## SimulationManager Reset Configuration Test

**Status:** Test correction identified; execution pending.

The reset configuration test expected associativity 2,
while its configuration helper initialized associativity 4.

The implementation correctly preserved the original configuration.

**Resolution:**
- Updated the expected associativity from 2 to 4.
- Retained all other configuration assertions.

No production implementation changes required.

## Metrics Regression

**Status:** Targeted verification passed.

The targeted command:

`[simulation_manager][metrics]`

reported all assertions passing across both metrics test cases.

The supplied MetricsManager implementation remains unchanged.

## Next Verification

- [ ] Rebuild with Ninja.
- [ ] Run all HashSet tests.
- [ ] Run all SimulationManager tests.
- [ ] Run complete CTest suite.
- [ ] Confirm all 157 tests pass.

# Engineering Note: WorkingSetTracker Integration

* **Project:** CacheScope
* **Milestone:** WorkingSetTracker and SimulationManager Integration
* **Status:** Completed
* **Language:** C++17
* **Build System:** CMake / Ninja
* **Testing Framework:** Catch2 v3

---

## 1. Objective

Integrate the custom `WorkingSetTracker` into `SimulationManager` to track unique and repeated memory-block accesses during cache simulations.

The implementation preserves existing cache functionality and keeps working-set statistics separate from ordinary cache performance metrics.

---

## 2. Implementation

### WorkingSetTracker

**Implemented:**
* Unique memory-block tracking using the custom Robin Hood `HashSet`.
* Repeated memory-access counting.
* Total memory-access counting.
* First-reference counting.
* First-reference rate calculation.
* `HashSet` capacity and load-factor reporting.
* Maximum probe-distance reporting.
* Reset functionality.

**Memory-block identification:**

Memory addresses are converted into block identifiers using:
```cpp
blockId = address / blockSize
```
This ensures that multiple byte addresses within the same cache block are represented by one working-set entry.

### SimulationManager Integration

`SimulationManager` now:
* Owns `WorkingSetTracker` through `std::unique_ptr`.
* Constructs the tracker using the configured cache block size.
* Records each successfully processed memory access.
* Exposes statistics through `getWorkingSetStatistics()`.
* Resets tracker state when the simulation is reset.
* Reinitializes tracking state after successful cache reconfiguration.

### Architectural Decisions

* `WorkingSetTracker` remains independent of cache replacement policies.
* The existing custom `HashSet` is reused.
* `MetricsManager` continues managing cache hit, miss, eviction, and dirty-eviction statistics.
* Working-set statistics are exposed through a read-only interface.
* Cache configuration and tracker construction are performed before replacing active simulation state.

---

## 3. Testing and Verification

### Test Results

* **Dedicated `SimulationManager` tests:** 31 test cases, 158 assertions (all passing).
* **Dedicated `WorkingSetTracker` tests:** 16 test cases, 388 assertions (all passing).
* **Complete backend regression suite:** 180 tests (100% passing, zero failures).

### Commands

**Build command:**
```bash
cmake --build build-ninja --parallel 2
```

**Dedicated `SimulationManager` tests:**
```bash
./build-ninja/backend/tests/cachescope_tests "[simulation_manager]"
```

**Dedicated `WorkingSetTracker` tests:**
```bash
./build-ninja/backend/tests/cachescope_tests "[working_set_tracker]"
```

**Complete regression:**
```bash
ctest --test-dir build-ninja --output-on-failure
```

---

## 4. Result

`WorkingSetTracker` integration is complete and verified.

The implementation provides the foundation for subsequent backend analytics, including explicit compulsory-miss classification and compulsory-miss rate calculations.

---

## 5. Next Milestone

Implement and integrate the backend analytics interface, followed by independently verified compulsory-miss classification and reporting.

Frontend and HTTP API development remain deferred.

---

## 6. Git Commit

```text
feat(analytics): integrate working set tracking into simulation manager
```
# Milestone 6 — Legacy HashSet Retirement and Validation

## 1. Overview
The HashSet integration and validation work has been consolidated and merged into the `Milestone-6/Legacy-HashSet-Retirement` development branch.

This milestone completes the retirement of the legacy HashSet implementation and establishes the revised custom Robin Hood HashSet as the single implementation used by CacheScope.

The milestone also strengthens confidence in the data structure through randomized differential testing against `std::unordered_set`.

## 2. Legacy HashSet Retirement
The previous implementation under:
* `backend/src/hash/`

has been retired.

The active implementation remains under:
* `backend/src/data_structures/`

Relevant files:
* `backend/src/data_structures/hash_set.h`
* `backend/src/data_structures/hash_set.cpp`
* `backend/src/data_structures/hash_entry.h`

The revised implementation provides:
* Robin Hood hashing with open addressing.
* Full `uint64_t` key support.
* Seven-bit hash fingerprints.
* Tombstone-based deletion.
* Dynamic resizing and rehashing.
* Configurable initial capacity.
* Load-factor monitoring.
* Maximum probe-distance reporting.
* Table diagnostics.
* Duplicate insertion prevention.

The `WorkingSetTracker` continues to use the revised implementation.

## 3. Randomized Differential Testing
Randomized differential testing has been incorporated into:
* `backend/tests/test_hash_set.cpp`

The tests compare the custom HashSet against `std::unordered_set`.

Testing includes:
* Deterministic random seeds.
* Random insertion operations.
* Random deletion operations.
* Random lookup operations.
* Special boundary values.
* Zero and maximum `uint64_t` keys.
* Repeated operations.
* Structural statistics verification.

The randomized test executes 20,000 operations per seed across four deterministic seeds, providing 80,000 reproducible operations.

## 4. Git Integration
The milestone is represented by the following merged history:
* `7972e9d` — Merge pull request #88 from `HashSet-validation-n-benchmarking`.
* `c251804` — `refactor(hash-set): retire legacy implementation`.
* `4ba6e17` — `test(data-structures): add randomized HashSet differential tests`.
* `6d90a72` — Resolve conflict and remove conflict markers.
* `e79dc0b` — Merge pull request #87 from `backend-architecture-verification`.

The current branch is:
* `Milestone-6/Legacy-HashSet-Retirement`

## 5. Build System Recovery
The root-level CMake build configuration was successfully regenerated following build-directory inconsistencies.

The correct project build directory is:
* `build/`

The root `CMakeLists.txt` configures the backend and its Catch2 test suite.

The verified commands are:
```bash
cmake -S . -B build \
  -DCMAKE_BUILD_TYPE=Debug \
  -DBUILD_TESTING=ON

cmake --build build -j4

ctest --test-dir build --output-on-failure
```

The regenerated build system successfully compiles the project and discovers the automated tests.

## 6. Regression Testing Results
The complete automated test suite was executed successfully.

Verified results:
* **Total discovered tests:** 188
* **Tests passed:** 188
* **Tests failed:** 0
* **Test success rate:** 100%
* **Total execution time:** 1.73 seconds

Command:
```bash
ctest --test-dir build --output-on-failure
```

Result:
```text
100% tests passed, 0 tests failed out of 188
```

This establishes the current regression-testing baseline.

## 7. Milestone Completion Status

| Deliverable | Status |
| :--- | :--- |
| Revised HashSet implementation | Complete |
| Legacy HashSet retirement | Complete |
| WorkingSetTracker integration | Complete |
| Randomized differential testing | Complete |
| HashSet boundary testing | Complete |
| Root CMake build recovery | Complete |
| Catch2 test discovery | Complete |
| Full regression suite | Passed |
| 188-test baseline | Established |

## 8. Next Development Direction
The next milestone will focus on validating and consolidating CacheScope's working-set analytics.

Planned areas:
* Review `WorkingSetTracker` behavior against realistic memory-access traces.
* Validate compulsory-miss and unique-block calculations.
* Review HashSet diagnostic metrics exposed through the simulation layer.
* Verify API response consistency and error handling.
* Review analytics integration with the frontend.
* Consolidate engineering documentation.
* Identify opportunities for performance benchmarking and optimization.

No changes to the established HashSet implementation should be introduced without a demonstrated correctness or performance requirement.

The passing 188-test regression suite must remain the minimum verification baseline for subsequent backend changes.

---
* **Milestone 6 status:** COMPLETED AND MERGED
* **Regression baseline:** 188/188 tests passing
* **Next milestone:** Working-Set Analytics Validation and Consolidation

# SplitMix64 Fingerprint Distribution Analysis

* **Component:** HashSet
* **Area:** Hash generation and fingerprint distribution
* **Language:** C++17
* **Compiler:** Apple Clang 21.0.0
* **Standard library:** libc++
* **Fingerprint width:** 7 bits
* **Fingerprint possibilities:** 128
* **Dataset size:** 1,000,000 keys per dataset

## 1. Objective

Investigate the distribution quality of the existing `std::hash<uint64_t>` implementation and evaluate SplitMix64 as an alternative hash-generation function.

The investigation focused on determining whether the original implementation distributes keys sufficiently across the seven-bit fingerprint space and hash-table buckets.

## 2. Experimental datasets

Four datasets were evaluated:

* Sequential keys.
* Random keys using seed 42.
* Regularly spaced keys with a spacing of 64.
* Boundary-oriented keys.

Each dataset contained 1,000,000 keys.

Both hash-generation approaches were evaluated using identical fingerprint extraction:

```cpp
(hash >> 57) & 0x7FULL
```

## 3. Results

### Unique fingerprints

| Dataset | `std::hash` unique fingerprints | SplitMix64 unique fingerprints |
| :--- | :--- | :--- |
| Sequential | 1/128 | 128/128 |
| Random | 128/128 | 128/128 |
| Regularly spaced | 1/128 | 128/128 |
| Boundary-oriented | 4/128 | 128/128 |

### Chi-squared statistics

| Dataset | `std::hash` | SplitMix64 |
| :--- | :--- | :--- |
| Sequential | 127,000,000 | 129.2201 |
| Random | 150.1660 | 101.9894 |
| Regularly spaced | 127,000,000 | 135.5246 |
| Boundary-oriented | 31,000,000 | 135.5955 |

### Fingerprint collision probability

The expected collision probability for uniformly distributed seven-bit fingerprints is:

```text
1 / 128 = 0.0078125
```

SplitMix64 produced an observed collision probability of approximately `0.0078` across all four datasets.

## 4. Observations

* The original standard-library implementation exhibited significant fingerprint distribution weaknesses for sequential, regularly spaced, and boundary-oriented keys.
* SplitMix64 distributed all tested datasets across the complete fingerprint space.
* The random dataset also showed a modest improvement in its chi-squared statistic.
* Bucket occupancy measurements demonstrated particularly significant improvements for regularly spaced keys.
* These results support SplitMix64 as a better candidate for hash generation in the HashSet implementation.

## 5. Engineering decision

* **Provisional decision:** Adopt SplitMix64 as the preferred hash-generation function, subject to production implementation verification.
* The production implementation and benchmark implementation must use identical hash-generation logic.
* The seven-bit fingerprint extraction remains unchanged.

## 6. Limitations

* The benchmark measures fingerprint distribution and bucket occupancy. It does not independently establish improvements in actual lookup performance or Robin Hood probe distances.
* SplitMix64 is a non-cryptographic hash-mixing function and should not be considered protection against adversarial hash-flooding attacks.

## 7. Next milestone

Robin Hood probe-distance benchmarking.

Investigate:

* Average probe distance.
* Maximum probe distance.
* Probe-distance distribution.
* Successful lookup performance.
* Unsuccessful lookup performance.
* Effects of different key distributions.
* Effects of tombstone cleanup.
* Effects of resizing.

The objective is to determine whether improved hash distribution translates into measurable improvements in actual hash-table behavior.

---

**Status:** Fingerprint-distribution experiment completed. Production/benchmark hash implementation consistency remains to be verified.

# HashSet Performance Benchmarking — Insertion

**Status:** Completed — Initial implementation  
**Benchmark file:** `backend/benchmarks/hash_set_performance.cpp`  
**Production implementation:** `backend/src/data_structures/hash_set.cpp`  

## Environment

* **Platform:** macOS, Apple Silicon (`arm64`)
* **Compiler:** Apple Clang 21.0.0
* **Standard library:** `libc++`
* **Language standard:** C++17
* **Build system:** CMake
* **Benchmark dataset size:** 100,000 keys
* **Benchmark repetitions:** 5

## Dataset Configuration

Four reproducible datasets are used:

* Sequential integer keys.
* Random integer keys generated using `std::mt19937_64` with seed `42`.
* Regularly spaced integer keys (multiples of 64).
* Boundary-oriented keys with different upper-bit patterns.

## Implemented Experiments

### 1. Controlled-Capacity Insertion

Measures insertion performance using a capacity calculated to achieve a specified target load factor.

**Target load factors:**

* `0.25`
* `0.40`
* `0.55`
* `0.70`

**Reported metrics:**

* Median insertion time.
* Average insertion time.
* Insertion throughput.
* Final load factor.
* Final capacity.
* Final size.
* Maximum probe distance.

### 2. Resizing-Inclusive Insertion

Measures insertion performance starting from the `HashSet`'s initial capacity, including automatic growth and rehashing.

The same performance metrics are reported.

## Preliminary Findings

The sequential controlled-capacity experiment produced the following results:

| Load factor | Median time | Throughput |
| :--- | :--- | :--- |
| 0.25 | 3.18 ms | 31.46 M/s |
| 0.40 | 1.00 ms | 100.49 M/s |
| 0.55 | 1.36 ms | 73.26 M/s |
| 0.70 | 2.02 ms | 49.50 M/s |

The `0.40` load factor produced the highest observed throughput in this experiment.

Resizing-inclusive insertion produced median execution times between approximately `4.55` and `4.72 ms` across all four datasets.

These findings are preliminary and should not be interpreted as definitive load-factor recommendations.

## Observations

* Maximum probe distance generally increases with load factor.
* Structured datasets can produce different probe-distance characteristics.
* Resizing-inclusive insertion is relatively consistent across the tested datasets.
* The sequential dataset at load factor `0.25` produced an unusually high execution time compared with other experiments.

## Methodological Improvements Identified

Before treating measurements as final:

* Increase repetitions from five to at least fifteen.
* Introduce separate warm-up executions.
* Verify controlled-capacity calculations.
* Ensure `HashSet` construction occurs outside the timed insertion operation.
* Record build configuration and compiler optimization settings.
* Investigate the sequential `0.25` performance outlier.

## Next Development Milestone

### HashSet Lookup Performance Benchmarking

**Implement:**

* Successful lookup.
* Unsuccessful lookup.
* Mixed lookup.

**Requirements:**

* Use all four datasets and four target load factors.
* Report median and average execution time, throughput, final load factor, and maximum probe distance.
* Preserve the existing insertion benchmark and avoid changing production `HashSet` behavior without evidence.

## Engineering Decision

* Insertion performance and resizing-inclusive performance will remain separate experiments because they measure different aspects of `HashSet` behavior.
* No change to the production maximum load factor of `0.70` is justified by the current measurements alone.

