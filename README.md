# CacheScope
**An Interactive Cache Memory Simulator**

CacheScope is an interactive cache memory simulator designed to demonstrate and visualize how computer cache memory works.

The project models cache organization, memory address translation, cache hits and misses, cache replacement algorithms, and cache performance metrics.

Its objective is to make computer architecture concepts easier to understand through simulation, visualization, and configurable cache architectures.

CacheScope is being developed using a modular software architecture that separates cache-domain logic, application coordination, simulation management, backend API services, and frontend visualization.

> **Current development focus:** Native C++ backend implementation and automated testing. Frontend development has not yet started.

## Table of Contents
* [Overview](#overview)
* [Project Objectives](#project-objectives)
* [Features](#features)
* [Cache Architecture](#cache-architecture)
* [Replacement Policies](#replacement-policies)
* [Address Translation](#address-translation)
* [Cache Access Workflow](#cache-access-workflow)
* [Performance Metrics](#performance-metrics)
* [Technical Architecture](#technical-architecture)
* [Project Structure](#project-structure)
* [HashSet Implementation](#hashset-implementation)
* [Getting Started](#getting-started)
* [Building and Running the Backend](#building-and-running-the-backend)
* [Automated Testing](#automated-testing)
* [API Overview](#api-overview)
* [Development Roadmap](#development-roadmap)
* [Documentation](#documentation)
* [Project Philosophy](#project-philosophy)

## Overview

CacheScope provides a configurable environment for simulating cache-memory behavior.

The simulator is designed to allow users to configure cache parameters, submit memory addresses, observe cache hits and misses, and investigate how different replacement algorithms affect cache performance.

The backend is implemented in C++ and follows a layered architecture.

The frontend will eventually provide an interactive visualization environment through which users can configure simulations, submit memory traces, inspect cache contents, and observe performance statistics.

## Project Objectives
* Demonstrate how cache memory operates.
* Visualize memory address decomposition.
* Simulate cache hits and misses.
* Compare cache replacement algorithms.
* Track cache performance statistics.
* Illustrate the relationship between cache organization and memory access patterns.
* Provide an interactive environment for exploring computer architecture concepts.
* Apply software engineering principles to the design of a modular simulation system.

## Features

### Cache Configuration

CacheScope supports configurable cache architectures using:
* Cache size.
* Cache associativity.
* Block size.
* Replacement policy.

The configuration is validated before being applied to the simulation.

### Memory Address Translation

Memory addresses are decomposed into three components:
* **Tag:** Identifies the memory block stored in a cache line.
* **Set Index:** Identifies the cache set to search.
* **Block Offset:** Identifies the position within a cache block.

### Cache Access Simulation

The cache subsystem supports:
* Cache hit detection.
* Cache miss detection.
* Empty-line allocation.
* Cache-line replacement.
* Dirty cache-line tracking.
* Dirty and clean eviction reporting.
* Cache state updates.
* Cache reset functionality.

### Cache Replacement Algorithms

CacheScope implements three interchangeable replacement policies:
* Least Recently Used (LRU).
* First-In, First-Out (FIFO).
* Random Replacement.

The Random replacement policy supports deterministic seeding for reproducible simulations.

### Performance Metrics

The metrics subsystem is designed to maintain simulation statistics, including:
* Total memory accesses.
* Cache hits.
* Cache misses.
* Hit rate.
* Miss rate.

### Trace Processing

The backend includes a trace parser for processing memory-access traces.

Trace execution is coordinated through the simulation subsystem.

### Backend API

The backend uses the Crow C++ framework to expose HTTP endpoints.

The intended API supports:
* Cache configuration.
* Individual memory accesses.
* Trace execution.
* Cache-state snapshots.
* Performance metrics.
* Simulation state inspection.

### Visualization (Planned)

The frontend is planned to display:
* Cache organization and cache lines.
* Memory address decomposition.
* Cache access traces.
* Simulation metrics.
* Cache replacement and eviction events.
* Simulation logs.

> **Note:** Frontend development has not started. These are planned capabilities rather than currently implemented features.

## Cache Architecture

CacheScope models a set-associative cache.

A cache consists of multiple cache sets, and each set contains a configurable number of cache lines.

Each cache line maintains:
* Tag.
* Valid bit.
* Dirty bit.
* Last-access timestamp.
* Insertion timestamp.

### Cache Organization

```text
Cache
 |
 +-- CacheSet 0

 |    |
 |    +-- CacheLine 0
 |    +-- CacheLine 1
 |    +-- ...
 |
 +-- CacheSet 1

 |    |
 |    +-- CacheLine 0
 |    +-- CacheLine 1
 |    +-- ...
 |
 +-- CacheSet N
```

The number of cache sets is calculated as:

$$\text{Number of Sets} = \frac{\text{Cache Size}}{\text{Associativity} \times \text{Block Size}}$$

The current address-mapping implementation uses power-of-two block sizes, associativity, and set counts to support bitwise address decomposition.

### Cache Reset

The cache supports resetting its contents without changing its configuration.

Resetting:
* Invalidates every cache line.
* Clears dirty flags.
* Clears cache-line tags.
* Resets replacement metadata.
* Restarts the logical access timestamp.

The reset behavior is covered by automated tests.

## Replacement Policies

CacheScope uses an abstract replacement-policy interface to separate replacement decisions from cache-set management.

The `ReplacementPolicy` interface defines the operations required by replacement algorithms.

These include:
* Victim selection.
* Access notification.
* Insertion notification.
* Policy identification.

This design allows replacement algorithms to be introduced without modifying the cache-resolution workflow.

### Least Recently Used (LRU)

LRU selects the cache line that has not been accessed for the longest time.

It uses the last-access timestamp maintained by each cache line.

When a cache hit occurs, the corresponding line's access timestamp is updated.

### First-In, First-Out (FIFO)

FIFO selects the cache line that was inserted earliest, regardless of subsequent accesses.

It uses the insertion timestamp maintained by each cache line.

Cache hits do not change FIFO insertion order.

### Random Replacement

Random replacement selects a cache line using a pseudorandom number generator.

The implementation uses:
* `std::mt19937_64`.
* Uniform victim selection.
* Optional deterministic seeding.
* Reproducible replacement decisions when a fixed seed is supplied.

This makes it possible to compare Random, LRU, and FIFO using repeatable memory traces.

## Address Translation

CacheScope uses an `AddressMapper` to decompose memory addresses.

For a set-associative cache, an address is represented as:

```text
+-------------------+-------------------+-------------------+

|        Tag        |     Set Index     |   Block Offset    |
+-------------------+-------------------+-------------------+
```

The number of bits allocated to each component is determined by the cache configuration.

### Offset Bits

$$\text{Offset Bits} = \log_2(\text{Block Size})$$

### Index Bits

$$\text{Index Bits} = \log_2(\text{Number of Sets})$$

### Tag Bits

$$\text{Tag Bits} = 64 - \text{Index Bits} - \text{Offset Bits}$$

The address mapper supports extracting individual components and decomposing complete 64-bit memory addresses.

Configuration validation prevents incompatible cache dimensions and invalid address-mapping configurations.

## Cache Access Workflow

A memory access follows this general workflow:
1. A memory address is submitted.
2. The address mapper extracts the tag, set index, and block offset.
3. The cache identifies the corresponding cache set.
4. The cache set searches for a matching valid tag.
5. The access is classified as a hit or miss.
6. On a hit, the cache line's replacement metadata is updated.
7. On a miss, an invalid line is used when available.
8. If all lines are occupied, the configured replacement policy selects a victim.
9. Dirty eviction information is recorded when applicable.
10. The cache state is updated.
11. Simulation statistics are updated by the metrics subsystem.

### Cache Hit

A cache hit occurs when a valid cache line contains the requested tag.

The cache line's access metadata is updated, and the hit counter is incremented.

### Cache Miss

A cache miss occurs when no valid cache line contains the requested tag.

If an invalid line is available, the requested block is inserted without eviction.


If all lines are occupied, the configured replacement policy selects a victim.

Dirty eviction information is retained in the cache-access result.

## Performance Metrics

CacheScope includes a metrics subsystem for tracking simulation performance.

The metrics subsystem is responsible for maintaining statistics associated with memory accesses.

### Hit Rate

$$\text{Hit Rate} = \frac{\text{Cache Hits}}{\text{Total Accesses}}$$

### Miss Rate

$$\text{Miss Rate} = \frac{\text{Cache Misses}}{\text{Total Accesses}}$$

The metrics subsystem is designed to provide a consistent representation of simulation performance.

Reset functionality is intended to keep cache state and simulation statistics synchronized.

## Technical Architecture

CacheScope follows a layered architecture that separates domain logic, application coordination, simulation management, and API communication.

### Backend

The backend is implemented in C++17.

It uses CMake for project configuration and Ninja as the development build system.

Crow is used as the HTTP framework.

Catch2 is used for automated testing.

#### Domain Layer

Responsible for cache organization and memory-address operations.

**Components:**
* `Cache`
* `CacheSet`
* `CacheLine`
* `AddressMapper`
* `ReplacementPolicy`
* `LRUPolicy`
* `FIFOPolicy`
* `RandomPolicy`

#### Application Layer

Coordinates configuration, address processing, and cache resolution.

**Components:**
* `ConfigurationController`
* `AddressProcessingController`
* `CacheResolutionController`

#### Simulation Layer

Coordinates simulation execution and performance statistics.

**Components:**
* `SimulationManager`
* `Simulator`
* `MetricsManager`
* `Metrics`

#### Supporting Infrastructure

Provides additional functionality for trace processing and data management.

**Components:**
* `TraceParser`
* `HashSet`

#### API Layer

Responsible for exposing backend functionality through HTTP endpoints.

**Components:**
* Crow route registration.
* Request processing.
* Response serialization.

### Frontend (Not Yet Started)

The planned frontend will use TypeScript.

Its intended responsibilities include:
* Capturing simulation configuration.
* Submitting memory addresses.
* Loading memory-access traces.
* Rendering cache contents.
* Displaying address decomposition.
* Presenting performance metrics.
* Displaying memory-access traces.
* Showing simulation events and logs.

The frontend will communicate with the backend through an API service.


## Project Structure

The current backend structure is organized as follows:

```text
CacheScope/
│
├── CMakeLists.txt
├── CMakePresets.json
├── scripts/
│   └── dev.sh
│
├── backend/
│   ├── CMakeLists.txt
│   ├── README.md
│   │
│   ├── src/
│   │   ├── api/
│   │   │   ├── routes.h
│   │   │   └── routes.cpp
│   │   │
│   │   ├── application/
│   │   │   ├── address_processing_controller.h
│   │   │   ├── address_processing_controller.cpp
│   │   │   ├── cache_resolution_controller.h
│   │   │   ├── cache_resolution_controller.cpp
│   │   │   ├── configuration_controller.h
│   │   │   └── configuration_controller.cpp
│   │   │
│   │   ├── cache/
│   │   │   ├── address_mapper.h
│   │   │   ├── cache_block.h
│   │   │   ├── cache_line.h
│   │   │   ├── cache_set.h
│   │   │   ├── cache_set.cpp
│   │   │   ├── cache.h
│   │   │   ├── cache.cpp
│   │   │   ├── replacement_policy.h
│   │   │   ├── lru_policy.h
│   │   │   ├── fifo_policy.h
│   │   │   └── random_policy.h
│   │   │
│   │   ├── data_structures/
│   │   │   ├── hash_set.h
│   │   │   ├── hash_set.cpp
│   │   │   └── hash_entry.h
|   |   |
│   │   ├── hash/
│   │   │   ├── hash_set.h
│   │   │   └── hash_set.cpp
│   │   │
│   │   ├── simulation/
│   │   │   ├── metrics.h
│   │   │   ├── metrics_manager.h
│   │   │   ├── metrics_manager.cpp
│   │   │   ├── simulation_manager.h
│   │   │   ├── simulation_manager.cpp
│   │   │   ├── simulator.h
│   │   │   ├── simulator.cpp
│   │   │   ├── working_set_tracker.h
│   │   │   └── working_set_tracker.cpp
│   │   │
│   │   ├── utils/
│   │   │   ├── trace_parser.h
│   │   │   └── trace_parser.cpp
│   │   │
│   │   └── main.cpp
│   │
│   └── tests/
│       ├── CMakeLists.txt
│       ├── test_address_mapper.cpp
│       ├── test_cache_line.cpp
│       ├── test_cache_set.cpp
│       ├── test_cache.cpp
│       ├── test_hash_set.cpp
│       ├── test_metrics_manager.cpp
│       ├── test_replacement_policies.cpp
│       ├── test_simulation_manager.cpp
│       └── test_trace_parser.cpp
│
├── frontend/
│   └── (planned - development not started)
│
├── docs/
│   ├── requirements/
│   ├── use-cases/
│   ├── analysis/
│   ├── design/
│   └── decisions/
│
├── build/
│   └── (optional CMake build directory)
│
└── build-ninja/
    └── (Ninja development build directory)
```

The build directories contain generated files and should not be committed to version control.

## HashSet Implementation

CacheScope includes a custom `HashSet` implementation built from scratch using modern C++ practices.

The implementation uses Robin Hood hashing with open addressing.

### Features
* Open addressing without chaining.
* Robin Hood hashing to balance probe lengths.
* 64-bit hashing using `std::hash`.
* 7-bit fingerprint optimization.
* Dynamic resizing and rehashing.
* Tombstone-based deletion.
* Separate header and implementation files.

### Supported Operations

| Operation | Description |
| :--- | :--- |
| `Add` | Inserts an element |
| `Remove` | Removes an element |
| `Contains` | Checks whether an element exists |
| `Clear` | Removes all elements |
| `Display` | Displays stored elements |

The `HashSet` is maintained as an independent data structure rather than replacing the cache's direct-indexed set organization.

## Getting Started

### Prerequisites

The project uses:
* C++17-compatible compiler.
* CMake.
* Ninja.
* Git.
* Crow and its required dependencies.
* Catch2 for automated backend testing.

On macOS, Xcode Command Line Tools provide the C++ compiler and related development utilities.

Verify your installed tools:

```bash
clang++ --version
cmake --version
ninja --version
```

### Clone the Repository

```bash
git clone https://github.com/stephen-anaba/CacheScope.git
cd CacheScope
```

### Configure the Backend

The recommended development build directory is `build-ninja`.

Configure the project using:

```bash
cmake -S . -B build-ninja -G Ninja
```

### Build the Backend

```bash
cmake --build build-ninja --target cachescope_backend --parallel 2
```

## Building and Running the Backend

CacheScope includes a development launcher:

```bash
./scripts/dev.sh
```

The script:
1. Locates the project root.
2. Configures CMake.
3. Builds the backend.
4. Verifies that the backend executable exists.
5. Starts the HTTP server.

The development launcher uses the `build-ninja` directory.

### Manual Build

```bash
cmake --build build-ninja --target cachescope_backend --parallel 2
```

### Run the Backend

```bash
./build-ninja/backend/cachescope_backend
```

### Backend Server

The backend server is configured to run at:

```text
http://localhost:18080
```

Health endpoint:

```text
http://localhost:18080/api/health
```

You can verify the health endpoint using:

```bash
curl http://localhost:18080/api/health
```

The server can be stopped using `Ctrl+C`.

## Automated Testing

CacheScope uses Catch2 for backend unit and integration testing.

The test suite covers:
* Address mapping.
* Cache initialization and configuration validation.
* Cache-line behavior.
* Cache-set operations.
* Cache hits and misses.
* FIFO replacement.
* LRU replacement.
* Random replacement.
* Dirty and clean eviction.
* Cache reset.
* `HashSet` operations.
* Metrics management.
* Simulation management.
* Trace parsing.

### Build the Test Executable

```bash
cmake --build build-ninja --target cachescope_tests --parallel 2
```

### Run All Tests

```bash
ctest --test-dir build-ninja --output-on-failure
```

### Run Specific Cache Tests

```bash
./build-ninja/backend/tests/cachescope_tests "[cache]"
```

### Run a Specific Test Group

```bash
./build-ninja/backend/tests/cachescope_tests "[cache][replacement]"
```

### Testing Status

The cache integration and reset test suite has successfully passed.

A recorded test run reported:

```text
100% tests passed, 0 tests failed out of 72
```

The cache-specific test run reported:

```text
All tests passed
170 assertions in 35 test cases
```

These results represent the recorded test run and should be updated as the test suite evolves.

## API Overview

The backend exposes HTTP functionality through Crow.

The API layer is responsible for registering routes and coordinating requests with the application and simulation layers.

The planned API functionality includes:

| Functionality | Description |
| :--- | :--- |
| Health check | Verifies that the backend is running |
| Cache configuration | Configures the cache architecture |
| Individual access | Processes a single memory access |
| Trace execution | Executes a sequence of memory accesses |
| Cache snapshot | Returns the current cache state |
| Metrics snapshot | Returns simulation performance statistics |

The health endpoint is:

```http
GET /api/health
```

The frontend API integration and end-to-end user workflows remain future development tasks.

## Development Roadmap

CacheScope is being developed incrementally, with backend functionality established before frontend implementation.

### Completed Backend Work
* [x] `CacheLine` implementation.
* [x] `AddressMapper` implementation.
* [x] `CacheSet` implementation.
* [x] LRU replacement policy.
* [x] FIFO replacement policy.
* [x] Random replacement policy with seedable generation.
* [x] Cache integration.
* [x] Cache reset functionality.
* [x] Cache replacement integration tests.
* [x] Cache reset verification.
* [x] Custom Robin Hood `HashSet` implementation.
* [x] Automated backend test infrastructure.

### Backend Integration and API
* [ ] `Metrics` data structure and `MetricsManager` implementation.
* [ ] `ConfigurationController` implementation.
* [ ] `AddressProcessingController` implementation.
* [ ] `CacheResolutionController` implementation.
* [ ] `TraceParser` implementation.
* [ ] Complete `SimulationManager` trace-execution integration.
* [ ] Complete simulation and metrics reset verification.
* [ ] Complete Crow route integration.
* [ ] Complete `main.cpp` HTTP server startup.
* [ ] Verify `cachescope_backend` executable and server startup.
* [ ] Verify all planned HTTP endpoints.
* [ ] Verify cache and metrics snapshot consistency.
* [ ] Complete backend integration testing.

### Frontend Development

Frontend development has not started.

**Planned work:**
* [ ] Establish frontend project structure.
* [ ] Configure the TypeScript development environment.
* [ ] Implement the backend API service.
* [ ] Implement cache configuration controls.
* [ ] Implement individual memory-access submission.
* [ ] Implement memory-trace loading.
* [ ] Implement cache-grid visualization.
* [ ] Implement address decomposition visualization.
* [ ] Implement cache hit and miss indicators.
* [ ] Implement replacement and eviction visualization.
* [ ] Implement metrics dashboard.
* [ ] Implement simulation logs and trace viewer.
* [ ] Integrate frontend with backend endpoints.
* [ ] Perform end-to-end application testing.

### Deployment and Release
* [ ] Containerize CacheScope using Docker or Podman.
* [ ] Establish reproducible containerized development.
* [ ] Document deployment and configuration.
* [ ] Complete integration and regression testing.
* [ ] Prepare CacheScope v1.0.

### Target Milestone

**CacheScope v1.0** — Interactive Cache Memory Simulation with a Tested Native Backend and Containerized Development Environment.

## Documentation

Project documentation is maintained under `docs/`.

The documentation is organized into:

| Directory | Purpose |
| :--- | :--- |
| `requirements/` | Functional and non-functional requirements |
| `use-cases/` | System use cases and workflows |
| `analysis/` | Analysis models and design considerations |
| `design/` | Architecture, class diagrams, and sequence diagrams |
| `decisions/` | Architectural decisions and justifications |

Engineering progress and implementation decisions are also documented in:

```text
docs/engineering-notes.md
```

## Project Philosophy

CacheScope is designed around modularity, separation of responsibilities, and extensibility.

The backend uses object-oriented design principles, including GRASP responsibility assignment and polymorphism, to keep cache operations independent of individual replacement algorithms.

The project emphasizes:
* Separation of concerns.
* Single responsibility.
* Encapsulation.
* Interface-based design.
* Dependency management.
* Automated testing.
* Reproducible development environments.
* Incremental integration.

The intention is to build a technically sound simulation backend before introducing the frontend visualization layer.

## Author
Stephen Anaba

Built publicly as part of a software engineering and systems architecture learning journey.

---

**CacheScope** — Explore, Simulate, and Visualize Cache Memory.

