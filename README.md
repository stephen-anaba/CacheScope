CacheScope
An Interactive Cache Memory Simulator

CacheScope is an interactive cache memory simulator designed to demonstrate and visualize how computer cache memory works. It models cache organization, memory address translation, cache hits and misses, replacement algorithms, and cache performance metrics.

The project aims to make cache-memory concepts easier to understand through simulation, visualization, and configurable cache architectures.

Table of Contents
Overview
Features
Cache Architecture
Replacement Policies
Address Translation
Cache Access Workflow
Performance Metrics
Technical Architecture
Project Structure
HashSet Implementation
Getting Started
Development Roadmap
Documentation
Overview
CacheScope provides a configurable environment for simulating cache-memory behavior.

Users can configure cache parameters, submit memory addresses, observe cache hits and misses, and investigate how different replacement algorithms affect cache performance.

The simulator separates cache-domain logic, application-level coordination, simulation management, and frontend visualization to maintain a modular and extensible architecture.

Project Objectives

Demonstrate how cache memory operates.
Visualize memory address decomposition.
Simulate cache hits and misses.
Compare cache replacement algorithms.
Track cache performance statistics.
Illustrate the relationship between cache organization and memory access patterns.
Provide an interactive environment for exploring computer architecture concepts.
Features
Cache Configuration

CacheScope supports configurable cache architectures using:

Cache size
Cache associativity
Block size
Replacement policy
The configuration is validated before being applied to the simulation.

Memory Address Translation

Memory addresses are decomposed into three components:

Tag: Identifies the memory block stored in a cache line.
Set Index: Identifies the cache set to search.
Block Offset: Identifies the position within a cache block.
Cache Access Simulation

The simulator supports:

Cache hit detection.
Cache miss detection.
Empty-line allocation.
Cache-line replacement.
Dirty cache-line tracking.
Cache state updates.
Cache Replacement Algorithms

The replacement-policy architecture supports interchangeable algorithms, including:

Least Recently Used (LRU)
First-In, First-Out (FIFO)
Random Replacement (planned)
Performance Metrics

CacheScope maintains simulation statistics, including:

Total memory accesses.
Cache hits.
Cache misses.
Hit rate.
Miss rate.
Visualization

The frontend is organized into components for displaying:

Cache organization and cache lines.
Memory address decomposition.
Cache access traces.
Simulation metrics.
Cache replacement and eviction events.
Simulation logs.
Cache Architecture
CacheScope models a set-associative cache.

A cache consists of multiple cache sets, and each set contains a configurable number of cache lines.

Each cache line maintains:

Tag
Valid bit
Dirty bit
Last-access timestamp
Insertion timestamp
The cache architecture follows this relationship:


text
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
The number of cache sets is calculated as:

Number of Sets
=
Cache Size
Associativity
×
Block Size
The current address-mapping implementation uses power-of-two block sizes, associativity, and set counts to support bitwise address decomposition.

Replacement Policies
CacheScope uses an abstract replacement-policy interface to separate replacement decisions from cache-set management.

Least Recently Used (LRU)

LRU selects the cache line that has not been accessed for the longest time.

It uses the last-access timestamp maintained by each cache line.

First-In, First-Out (FIFO)

FIFO selects the cache line that was inserted earliest, regardless of subsequent accesses.

It uses the insertion timestamp maintained by each cache line.

Random Replacement

Random replacement is planned as an additional implementation of the replacement-policy interface.

The policy-based architecture allows new algorithms to be introduced without changing the cache-resolution workflow.

Address Translation
CacheScope uses an AddressMapper to decompose memory addresses.

For a set-associative cache, the address is represented as:


text
+-------------------+-------------------+-------------------+
|        Tag        |     Set Index     |   Block Offset    |
+-------------------+-------------------+-------------------+
The number of bits allocated to each component is determined by the cache configuration.

Offset Bits
=
log
⁡
2
(
Block Size
)
Index Bits
=
log
⁡
2
(
Number of Sets
)
Tag Bits
=
64
−
Index Bits
−
Offset Bits
Cache Access Workflow
A memory access follows this general workflow:

The memory address is submitted.
The address-processing controller validates and parses the address.
The address mapper extracts the tag, set index, and block offset.
The cache-resolution controller coordinates the cache lookup.
The appropriate cache set searches for a matching tag.
The access is classified as a hit or miss.
If a miss occurs, an invalid line is used when available.
Otherwise, the replacement policy selects a victim.
The cache state and metrics are updated.
The resulting simulation state is made available for visualization.
Cache Hit

A cache hit occurs when a valid cache line contains the requested tag.

The cache line's access metadata is updated, and the hit counter is incremented.

Cache Miss

A cache miss occurs when no valid cache line contains the requested tag.

If an invalid line is available, the requested block is inserted without eviction.

If all lines are occupied, the configured replacement policy selects a victim.

Dirty eviction information is retained in the access result.

Performance Metrics
CacheScope tracks cache performance through its metrics subsystem.

Hit Rate

Hit Rate
=
Cache Hits
Total Accesses
Miss Rate

Miss Rate
=
Cache Misses
Total Accesses
The metrics subsystem updates access statistics during simulation execution.

Technical Architecture
CacheScope follows a layered architecture that separates domain logic, application coordination, simulation management, and frontend presentation.

Backend

The backend is implemented in C++.

Its main architectural layers include:

Domain Layer

Responsible for cache organization and memory-address operations.

Cache
CacheSet
CacheLine
AddressMapper
ReplacementPolicy
LRUPolicy
FIFOPolicy
RandomPolicy
Application Layer

Coordinates configuration, address processing, and cache resolution.

ConfigurationController
AddressProcessingController
CacheResolutionController
Simulation Layer

Coordinates simulation execution and performance statistics.

SimulationManager
MetricsManager
Metrics
Supporting Infrastructure

TraceParser
HashSet
Frontend

The frontend is organized into reusable TypeScript components.

Its responsibilities include:

Capturing simulation configuration.
Submitting memory addresses.
Rendering cache contents.
Displaying address decomposition.
Presenting performance metrics.
Displaying memory-access traces.
Showing simulation events and logs.
The frontend communicates with the backend through the API service.

Project Structure

```text
cache-scope/
│
├── CMakeLists.txt
|
├── build/
|
├── frontend/
│   └── src/
│       ├── components/
│       │   ├── ui.ts
│       │   ├── visualization.ts
│       │   ├── rendering-engine.ts
│       │   ├── cache-grid.ts
│       │   ├── control-panel.ts
│       │   ├── metrics-panel.ts
│       │   ├── trace-viewer.ts
│       │   ├── memory-map.ts
│       │   └── simulation-log.ts
│       │
│       ├── services/
│       │   └── api.ts
│       │
│       ├── styles/
│       │   └── global.css
│       │
│       ├── types/
│       │   └── simulation.ts
│       │
│       └── utils/
│           └── formatter.ts
│
├── backend/
│   └── src/
│       ├── api/
|       |   ├── routes.hc
│       │   └── routes.cpp
|       |--- CMakeLists.txt
│       │
|       └── tests/
|       |   ├── CMakeLists.txt
|       |   ├── test_cache_line.cpp
|       |
│       ├── application/
│       │   ├── configuration_controller.h
│       │   ├── configuration_controller.cpp
│       │   ├── address_processing_controller.h
│       │   ├── address_processing_controller.cpp
│       │   ├── cache_resolution_controller.h
│       │   └── cache_resolution_controller.cpp
│       │
│       ├── cache/
│       │   ├── cache.h
│       │   ├── cache.cpp
│       │   ├── cache_set.h
│       │   ├── cache_set.cpp
│       │   ├── cache_line.h
│       │   ├── address_mapper.h
│       │   ├── replacement_policy.h
│       │   ├── lru_policy.h
│       │   ├── fifo_policy.h
│       │   └── random_policy.h
│       │
│       ├── hash/
│       │   ├── hash_set.h
│       │   └── hash_set.cpp
│       │
│       ├── simulation/
│       │   ├── simulation_manager.h
│       │   ├── simulation_manager.cpp
│       │   ├── metrics_manager.h
│       │   ├── metrics_manager.cpp
│       │   └── metrics.h
│       │
│       ├── utils/
│       │   ├── trace_parser.h
│       │   └── trace_parser.cpp
│       │
│       └── main.cpp
│
└── docs/
    ├── requirements/
    ├── use-cases/
    ├── analysis/
    ├── design/
    └── decisions/
    ```
HashSet Implementation
CacheScope includes a custom HashSet implementation built from scratch using modern C++ practices.

The implementation uses Robin Hood hashing with open addressing.

Features

Open addressing without chaining.
Robin Hood hashing to balance probe lengths.
64-bit hashing using std::hash.
7-bit fingerprint optimization.
Dynamic resizing and rehashing.
Tombstone-based deletion.
Separate header and implementation files.
Supported Operations


Operation	Description
Add	Inserts an element
Remove	Removes an element
Contains	Checks whether an element exists
Clear	Removes all elements
Display	Displays the stored elements
The HashSet is maintained as an independent data structure rather than replacing the cache's direct-indexed set organization.

Getting Started
Prerequisites

The project uses:

A C++ compiler supporting the selected modern C++ standard.
A frontend development environment compatible with the project's TypeScript setup.
Any additional dependencies required by the backend API and frontend build configuration.
Building the Backend

Backend build instructions will be provided once the project build configuration and external dependencies have been finalized.

Running the Application

The intended application workflow is:

Start the backend application.
Start the frontend development environment.
Open the frontend application.
Configure the cache.
Submit memory addresses or load a supported trace.
Observe cache behavior and performance metrics.
Development Roadmap
The following features represent the intended development direction.

CacheLine implementation.
AddressMapper implementation.
CacheSet implementation.
LRU replacement policy.
FIFO replacement policy.
Metrics data structure and MetricsManager.
ConfigurationController.
AddressProcessingController.
CacheResolutionController.
SimulationManager.
Custom Robin Hood HashSet.
Finalize Cache integration and reset behavior.
Implement Random replacement policy.
Complete trace parsing and processing.
Complete backend API integration.
Complete frontend integration.
Implement simulation snapshot delivery.
Complete end-to-end integration and validation.
Documentation
Project documentation is maintained under docs/.

The documentation is organized into:

requirements/ — Functional and non-functional requirements.
use-cases/ — System use cases and workflows.
analysis/ — Analysis models and design considerations.
design/ — Architecture, class diagrams, and sequence diagrams.
decisions/ — Architectural decisions and their justifications.
Project Philosophy
CacheScope is designed around modularity, separation of responsibilities, and extensibility.

The backend uses object-oriented design principles, including GRASP responsibility assignment and polymorphism, to keep cache operations independent of individual replacement algorithms.
Backend Build command:  cmake --build build --target cachescope_backend --parallel 2
Backend Run command:  ./build/backend/cachescope_backend
Server is found at http://localhost:18080

The frontend focuses on presenting simulation results in an understandable and interactive manner.

By combining accurate cache behavior with visual feedback, CacheScope aims to provide a practical learning environment for understanding computer memory hierarchies.

CacheScope — Explore, Simulate, and Visualize Cache Memory.

## Author
Built publicly as part of a software engineering and systems architecture learning journey.
