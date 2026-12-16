# Engineering Notes

## GitHub Actions -- Project Board Export Workflow Failure

## Problem
The GitHub Actions workflow responsible for exporting the GitHub Project Kanban board into a Markdown status document repeatedly failed during workflow execution.

### Primary Errors Included:
error: your authentication token is missing required scopes
### Later Errors:
remote: Permission to <repo> denied to github-actions[bot]
fatal: unable to access repository: 403

### Additional failures included:
- invalid YAML workflow syntax
- incorrect permission declarations
- malformed shell commands
- workflow parsing failures

## Root Cause
Several independent issues contributed to the workflow failures:

### 1. Insufficient PAT Scopes
The GitHub Personal Access Token (PAT) used by the workflow lacked required scopes for GitHub Projects API access.

Missing scopes included:
- read:org
- read:discussion
- project

### 2. Incorrect Workflow Permissions
The workflow initially lacked:
```txt
permissions:
  contents: write
```
which prevented GitHub Actions from pushing generated files back to the repository.

### 3. Invalid Workflow YAML Structure
Improper indentation and unsupported permission keys caused GitHub Actions to reject the workflow file.

Example issue:
```txt
projects: read
```
is not a valid GitHub Actions workflow permission.

### 4. Shell Script Formatting Errors
Malformed quoting inside shell commands caused execution failures.

Example:
```txt
git config --global user.email '41898282+github-actions[bot]@users.noreply.github.com'
```
had incorrect quoting during earlier iterations.

## Solution
### PAT Regeneration
The Personal Access Token was regenerated with the required scopes:
- repo
- read:org
- read:discussion
- project

The updated token replaced the repository secret:
```txt
PROJECT_ACCESS_TOKEN
```

### Workflow Permission Fix
The workflow permissions block was corrected to:
```txt
permissions:
  contents: write
```

### YAML Validation
The workflow YAML file was validated using:
```txt
yamllint .github/workflows/export-kanban.yml
```

### Additional formatting cleanup included:
- fixing indentation
- removing trailing whitespace
- correcting workflow structure

### Shell Command Corrections
Git configuration commands were corrected to valid shell syntax.

### Final Result
The GitHub Actions workflow successfully:
- accessed GitHub Project board data
- generated BOARD_STATUS.md
- committed generated updates
- pushed changes back to the repository automatically

## Lessons Learned
- GitHub Projects API access requires additional PAT scopes beyond standard repository permissions.
- GitHub Actions workflow permissions are separate from PAT permissions.
- YAML indentation errors can invalidate entire workflows.
- yamllint is useful for validating GitHub Actions workflow syntax locally.
- Architecture/process automation introduces operational complexity that should be documented early.

---

## Development Log
### Iteration 001 — Backend HTTP Routing and Request Validation

Status: In progress

Focus: Native backend integration and Crow API routing.

Issue 001 — Root URL Returns 404

Component: API Layer
File: backend/src/api/routes.cpp

Problem:

Accessing http://localhost:18080/ returned HTTP 404.

Root Cause:

The Crow application registered API endpoints but did not register a handler for the root URL /.

Resolution:

Introduce a GET / route that returns application information, API identification, version information, and available endpoint paths.

Expected Result:

Opening the root URL returns HTTP 200 with a JSON response.

### Issue 002 — Missing Health Endpoint

Component: API Layer
File: backend/src/api/routes.cpp

Problem:

The planned API included GET /api/health, but the supplied route implementation did not register it.

Resolution:

Introduce a GET /api/health route returning the application's health status.

Expected Result:

A successful health request returns HTTP 200 and a JSON response containing success: true and status: healthy.

Verification:

bash
curl -i http://localhost:18080/api/health
Issue 003 — Insufficient JSON Numeric Validation

Component: API Layer
File: backend/src/api/routes.cpp

Problem:

The original requiredUnsigned() helper checked only whether a JSON field was numeric before converting it to an unsigned integer.

This did not explicitly validate negative, fractional, non-finite, or out-of-range values.

Resolution:

Strengthen numeric validation by checking:

Field existence.
JSON numeric type.
Non-negative value.
Integer representation.
Finite numeric value.
Conversion range.

Application-level configuration limits must also be enforced in the appropriate controller.

Expected Result:

Invalid numeric configuration requests return HTTP 400 rather than silently accepting or incorrectly converting values.

### Issue 004 — Native Build Verification

Component: Build System
Files:

CMakeLists.txt
backend/CMakeLists.txt

Problem:

The repository has been compiled and launched natively, but the complete build configuration and source-file integration have not yet been independently reviewed.

Resolution:

Review all declared source files, target dependencies, and compiler warnings.

Investigate the following existing source files that are not currently listed in the backend executable:

`backend/src/hash/hash_set.cpp`
`backend/src/simulation/simulator.cpp`

Do not add them without first establishing their intended responsibilities and dependencies.

Verification:

```txt
cmake -S . -B build -G Ninja
cmake --build build --parallel
Pending Engineering Tasks
Review SimulationManager declarations and implementations.
Verify reset preserves cache configuration.
Verify MetricsManager reset behavior.
Complete and integrate RandomPolicy.
Verify RANDOM registration in ConfigurationController.
Review TraceParser interface and implementation.
Verify trace execution and metrics consistency.
Test all HTTP endpoints.
Perform native backend regression testing.
Build and test the backend using Podman.
Establish the frontend API contract.
Architectural Constraints
```
CacheScope follows a layered architecture.

API routes handle HTTP requests and JSON serialization.
Application controllers coordinate domain operations.
Cache and CacheSet manage cache behavior.
Replacement policies implement eviction strategies.
SimulationManager coordinates simulation workflows.
MetricsManager maintains simulation metrics.
TraceParser handles memory trace parsing.

Existing working implementations should be preserved unless a verified issue requires modification.

All code changes should maintain C++17 compatibility and include explanatory comments where they improve maintainability.

---

Iteration 002 — Development Workflow and Replacement Policy Integration

Status: Implementation proposed; verification pending.

Issue DEV-001 — Repetitive Backend Build and Startup Commands

Component: Development Infrastructure

Problem:

Starting CacheScope required executing separate CMake build and backend startup commands.

Resolution:

Introduce scripts/dev.sh, a Bash development launcher.

The script:

Locates the project root.
Configures the existing CMake build directory.
Builds the cachescope_backend target.
Verifies that the executable exists.
Starts the backend.

Usage:

bash
chmod +x scripts/dev.sh
./scripts/dev.sh


The script uses two parallel compilation jobs and preserves the existing CMake generator.

Expected Result:

A single command compiles and starts the native backend.

Status: Script proposed; local execution pending.

Issue CFG-001 — RANDOM Replacement Policy Not Registered

Component: Application Layer
File: backend/src/application/configuration_controller.cpp

Problem:

RandomPolicy existed in the cache layer but ConfigurationController only supported LRU and FIFO.

Root Cause:

The RANDOM policy was not included or registered in createPolicy().

Resolution:

Include:

cpp
#include "../cache/random_policy.h"


Register:

cpp
if (policyName == "RANDOM") {
    return std::make_shared<RandomPolicy>();
}


Expected Result:

ConfigurationController supports LRU, FIFO, and RANDOM through the ReplacementPolicy interface.

Verification:

Submit cache configuration requests using all three policy names.

Status: Fix proposed; runtime verification pending.

Issue CACHE-001 — Cache Reset Verification

Component: Cache Layer
Files:

backend/src/cache/cache.cpp
backend/src/cache/cache_set.cpp

Current Implementation:

Cache::reset() resets every cache set and restarts the logical timestamp.

CacheSet::reset() invalidates all cache lines.

Verification Requirements:

Confirm that CacheLine::invalidate() clears:

Valid state.
Dirty state.
Tag.
Last access timestamp.
Insertion timestamp.

Also verify that reset preserves cache dimensions and replacement-policy configuration.

Status: Implementation reviewed; CacheLine inspection pending.

Issue METRICS-001 — Metrics Reset and Consistency

Component: Simulation Layer
File: backend/src/simulation/metrics_manager.cpp

Current Implementation:

MetricsManager resets the metrics structure using:

cpp
metrics_ = Metrics{};


This correctly resets counters and rates.

Required Invariants:

text
totalAccesses = hits + misses


When totalAccesses is greater than zero:

text
hitRate + missRate = 1.0


When totalAccesses is zero:

text
hitRate = 0.0
missRate = 0.0


Status: Implementation reviewed; automated regression tests pending.

Development Workflow

Native development:

bash
./scripts/dev.sh


Manual build:

bash
cmake --build build --target cachescope_backend --parallel 2


Manual startup:

bash
./build/backend/cachescope_backend


Backend address:

text
http://localhost:18080


Containerization remains a separate future development phase.

Next Development Tasks
Inspect CacheLine invalidation and replacement metadata.
Inspect LRUPolicy and FIFOPolicy.
Verify RANDOM replacement behavior.
Verify reset preserves configuration.
Add cache and metrics regression tests.
Review JSON numeric validation.
Complete native backend integration.
Begin Podman containerization.

---

Iteration 003 — Cache Reset Verification and Snapshot Optimization

Status: Implementation reviewed; summary endpoint proposed.

Issue CACHE-002 — CacheLine Reset Metadata

Component: Cache Layer
File: backend/src/cache/cache_line.h

Finding:

CacheLine::invalidate() correctly resets:

Tag.
Valid state.
Dirty state.
LRU access timestamp.
FIFO insertion timestamp.

Resolution:

No changes required.

Status: Verified by source inspection.

Issue POLICY-001 — LRU Replacement

Component: Cache Layer
File: backend/src/cache/lru_policy.h

Finding:

LRU selects the cache line with the smallest last-access timestamp.

Cache hits update the access timestamp through onAccess().

Resolution:

No changes required.

Status: Verified by source inspection.

Issue POLICY-002 — FIFO Replacement

Component: Cache Layer
File: backend/src/cache/fifo_policy.h

Finding:

FIFO selects the cache line with the smallest insertion timestamp.

Cache hits do not modify insertion timestamps.

Resolution:

No changes required.

Status: Verified by source inspection.

Issue POLICY-003 — Shared Replacement Policy Ownership

Component: Cache Layer
Files:

backend/src/cache/cache.h
backend/src/cache/cache_set.h

Finding:

Cache sets share a replacement-policy instance through std::shared_ptr.

This is compatible with the current LRU and FIFO implementations.

RandomPolicy also maintains its random-number generator internally.

Resolution:

Retain shared policy ownership.

Protect simulation access through the existing simulation mutex.

Use deterministic seeds when testing RANDOM replacement.

Status: Architecture reviewed.

Issue API-001 — Large Cache Snapshot Responses

Component: API Layer
File: backend/src/api/routes.cpp

Problem:

GET /api/cache serializes every cache set and cache line.

For a 32 KiB cache with four-way associativity and 64-byte blocks, the response contains 128 sets and 512 cache lines.

This produces relatively large JSON responses.

Root Cause:

The endpoint is designed to return a complete visualization snapshot rather than a lightweight summary.

Resolution:

Retain GET /api/cache for complete cache snapshots.

Introduce GET /api/cache/summary for aggregate cache information.

The summary includes:

Number of sets.
Block size.
Associativity.
Replacement policy.
Total cache lines.
Valid cache lines.
Invalid cache lines.
Dirty cache lines.

Status: Implementation proposed; runtime verification pending.

Updated API Contract
Method	Endpoint	Purpose
GET	/	Application information
GET	/api/health	Health check
GET	/api/status	Simulation configuration status
GET	/api/cache	Complete cache snapshot
GET	/api/cache/summary	Lightweight cache statistics
GET	/api/metrics	Simulation metrics
POST	/api/configure	Configure cache
POST	/api/access	Process memory access
POST	/api/trace	Execute memory trace
POST	/api/reset	Reset simulation
Updated Development Workflow

Start the native backend:

bash
./scripts/dev.sh


Inspect the complete cache:

bash
curl http://localhost:18080/api/cache


Inspect cache summary:

bash
curl http://localhost:18080/api/cache/summary


Inspect metrics:

bash
curl http://localhost:18080/api/metrics


Containerization remains pending and is not part of the native development launcher.

---

Iteration 004 — Automated Testing and Containerization Planning

Status: Planned

Issue TEST-001 — Lack of Dedicated Automated Unit Tests

Component: Backend Testing

Problem:

Manual API testing does not independently verify all cache algorithms and simulation components.

Resolution:

Introduce Catch2 and CTest.

Organize tests by architectural responsibility:

Cache.
Application.
Simulation.
Utilities.

Verification:

Run the registered test suite through CTest and inspect individual test results.

Status: Planned.

Issue TEST-002 — RANDOM Replacement Reproducibility

Component: Cache Layer
File: backend/src/cache/random_policy.h

Problem:

The default RANDOM policy uses nondeterministic initialization.

This makes exact replacement sequences difficult to reproduce during testing.

Resolution:

Use the existing seeded constructor for automated tests.

Verify that identical seeds and identical call sequences produce identical victim-selection sequences.

Also verify that every returned index is valid.

Status: Test implementation pending.

Issue TEST-003 — Dirty Eviction Regression Testing

Component: Cache Layer / Simulation Layer

Problem:

Dirty eviction involves multiple collaborating components.

Resolution:

Create tests that:

Insert a block using WRITE.
Access a different block mapping to the same full set.
Verify eviction.
Verify dirty eviction.
Verify metrics updates.

Repeat with clean eviction.

Status: Planned.

Issue TEST-004 — Reset Regression Testing

Component: Simulation Layer

Resolution:

Verify that reset:

Invalidates all cache lines.
Clears dirty bits.
Clears replacement metadata.
Resets the logical timestamp.
Resets all metrics.
Preserves cache configuration.
Preserves the selected replacement policy.

Status: Planned.

Issue CONTAINER-001 — Podman Containerization

Component: Development Infrastructure

Problem:

CacheScope currently runs natively on macOS. Reproducible containerized development has not yet been implemented.

Resolution:

Introduce:

Multi-stage Dockerfile.
Compose configuration.
.dockerignore.
Container build and execution scripts.

Use Podman as the underlying container engine.

Requirements:

Ubuntu 24.04.
C++17.
CMake 3.20+.
Ninja.
Crow 1.3.5.
Non-root runtime user.
Port 18080.
HTTP health check.

Status: Planned.

Issue CONTAINER-002 — Container Network Accessibility

Component: API Layer / Infrastructure

Problem:

The HTTP server must accept connections through the container's published port.

Resolution:

Verify the Crow listener binds to 0.0.0.0 and that the container publishes port 18080.

Status: Pending.

Development Milestone

CacheScope has reached the native backend integration milestone.

The next development stage focuses on automated verification and reproducible containerized execution.

Compilation, testing, and containerization must each be independently verified before being marked complete.

---

Iteration 005 — Developer Workflow and API Accessibility
ISSUE-DEV-001 — Repetitive Native Build and Execution Commands

Problem:

Developers must manually configure CMake, compile the backend, and launch the executable.

Resolution:

Introduce scripts/dev.sh to automate configuration, compilation, and execution.

Verification:

Execute ./scripts/dev.sh from the project root.

Status: Implementation provided; verification pending.

ISSUE-API-001 — Missing Root HTTP Route

Problem:

Accessing http://localhost:18080/ returns Crow's default 404 response because no root route is registered.

Resolution:

Register a GET / endpoint that returns CacheScope application information and available API endpoints.

Verification:

Access the root URL and confirm that a JSON response is returned.

Status: Implementation provided; verification pending.

ISSUE-API-002 — Missing Dedicated Health Endpoint

Problem:

A dedicated health endpoint is needed for operational monitoring and future container health checks.

Resolution:

Register GET /api/health.

The endpoint must not depend on cache configuration.

Verification:

Request /api/health before and after configuring the cache.

Status: Implementation provided; verification pending.

ISSUE-API-003 — Cache Retrieval Before Configuration

Problem:

Requesting cache information before configuring the simulation returns HTTP 409.

Resolution:

Retain this behavior because it correctly represents an invalid application state.

Document the required workflow: configure before requesting cache snapshots.

Verification:

Confirm that /api/cache returns HTTP 409 before configuration and HTTP 200 afterward.

Status: Expected behavior.

ISSUE-DEV-002 — Container Network Binding

Problem:

The HTTP server must accept connections through published container ports.

Resolution:

Explicitly configure Crow to bind to 0.0.0.0.

Verification:

Access the API through the host's published container port.

Status: Change proposed; verification pending.

---

# Architecture Decisions

---

# Performance Observation

---

# Implementation Notes

---

# Debugging findings

---

# CI/CD Learnings

---

# Design Rationale
