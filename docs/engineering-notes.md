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

