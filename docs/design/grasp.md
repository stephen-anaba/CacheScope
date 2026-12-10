# US-3.4 — Apply GRASP Principles
## Overview
Apply GRASP (General Responsibility Assignment Software Patterns) to assign responsibilities throughout CacheScope in a way that promotes maintainability, extensibility, low coupling, and high cohesion.
This artifact validates the design produced from:
* Functional Requirements (US-1.x)
* Use Cases (US-2.x)
* SSDs (US-3.1)
* Sequence Diagrams (US-3.2)
* Design Class Diagram (US-3.3)

The goal is to ensure that responsibilities are assigned to the most appropriate classes before implementation begins.

## User Story
As a software architect, I want responsibilities assigned using GRASP principles, so that CacheScope remains modular, extensible, testable, and easy to maintain.

## Objectives
* Assign responsibilities to appropriate classes.
* Minimize coupling between subsystems.
* Maximize cohesion within classes.
* Protect against future design changes.
* Validate controller assignments.
* Support future extensibility.

## Scope
Included:
* Information Expert
* Controller
* Low Coupling
* High Cohesion
* Polymorphism
* Protected Variations
* Pure Fabrication
* Indirection

Excluded:
* UI styling
* Deployment architecture
* Infrastructure concerns

## Candidate Classes

### 1) Boundary Layer
-------------
- CacheConfigurationView
- AddressInputView
- CacheVisualizationView
- MetricsPanelView

### 2) Control Layer
-------------
- ConfigurationController
- AddressProcessingController
- CacheResolutionController
- VisualizationController

### 3) Domain Layer
------------
- Cache
- CacheSet
- CacheLine
- AddressMapper
- Metrics
- HashSet
- Entry

### 4) Policy Layer
------------
- ReplacementPolicy
- LRUPolicy
- FIFOPolicy

## GRASP Principle 1 — Information Expert
### Definition
Assign responsibility to the class that has the information necessary to fulfill it.

### Cache
Responsibilities:
- Store cache structure
- Manage cache sets
- Apply configuration
- Allocate cache lines

#### Why?
The Cache object owns:
* cache size
* associativity
* block size
* replacement policy
* collection of cache sets
Therefore Cache is the expert for cache-level behavior.

### CacheSet
Responsibilities:

- Search cache lines
- Locate matching tags
- Identify empty lines

#### Why?
CacheSet directly owns CacheLines. Therefore CacheSet is the expert for:
* set lookup
* hit detection support
* empty-line discovery

### CacheLine
Responsibilities:

- Store tag
- Store validity
- Store replacement metadata

#### Why?
CacheLine owns its own state. Therefore CacheLine is the expert for line-level information.

### AddressMapper
Responsibilities:

- Address translation
- Tag extraction
- Index extraction
- Offset extraction

#### Why?
- AddressMapper owns all decomposition logic.
- No other class should calculate tag/index/offset values.

### HashSet
Responsibilities:

- Hash computation
- Robin Hood insertion
- Fingerprint management
- Tombstone management
- Membership lookup

#### Why?
HashSet owns:
* hash table
* probing logic
* fingerprints
* tombstones
Therefore HashSet is the expert for all hash-table operations.

## GRASP Principle 2 — Controller
### Definition
Assign responsibility for handling system events to a non-UI object representing the overall system or a major subsystem.

### ConfigurationController
System Events

- configureCache()
- validateConfiguration()
- applyConfiguration()

#### Why?
Coordinates cache-configuration workflows without embedding business logic in UI classes.

### AddressProcessingController
System Events

- inputAddress()
- translateAddress()

#### Why?
Coordinates address-processing workflows.

### CacheResolutionController
System Events

- searchCache()
- detectHit()
- detectMiss()
- updateCache()

#### Why?
Coordinates cache-resolution workflows.

### VisualizationController
System Events

- renderVisualization()
- refreshViews()

#### Why?
Coordinates rendering without placing rendering logic in domain classes.

## GRASP Principle 3 — Low Coupling
### Goal
Minimize dependencies between classes.

#### Example 1
```txt
AddressInputView
      |
      v
AddressProcessingController
      |
      v
AddressMapper
```
The UI never directly accesses AddressMapper.

#### Example 2
```txt
CacheVisualizationView
      |
      v
VisualizationController
      |
      v
AddressMapper
```
Visualization remains independent of address translation.

#### Example 3
```txt
Cache
      |
      v
ReplacementPolicy
```
Cache depends only on the abstraction.
Not:
```txt
Cache
      |
      +--> LRUPolicy
      |
      +--> FIFOPolicy
```

## GRASP Principle 4 — High Cohesion
### Goal
Keep responsibilities focused and related.

### High Cohesion Example 1
AddressMapper

Handles only:
- Address decomposition
- Bit extraction
- Address translation

Does NOT:
- Render UI
- Update cache
- Compute metrics

### High Cohesion Example 2
Metrics

Handles only:
- Hit count
- Miss count
- Rate calculations

### High Cohesion Example 3
HashSet

Handles only:
- Hashing
- Probing
- Insertion
- Deletion
- Resizing

No cache simulation logic.

## GRASP Principle 5 — Polymorphism
### Definition
Assign alternative behavior to separate implementations sharing a common interface.

ReplacementPolicy

```txt
ReplacementPolicy
      ▲
      |
 ┌────┴────┐
 |         |
LRUPolicy FIFOPolicy
```
#### Benefits
Cache does not need:

`if(policy == "LRU")`

or

`if(policy == "FIFO")`

Instead:

`policy->SelectVictim();`

#### Current Implementations

- LRUPolicy
- FIFOPolicy

#### Future Implementations

- RandomPolicy
- LFUPolicy
- MRUPolicy

without changing Cache.

## GRASP Principle 6 — Protected Variations
### Goal
Protect the system from anticipated change.

### Replacement Policies
Variation:

- LRU (least recently used)
- FIFO (first in first out)
- LFU (least frequently used)
- Random

Protected by:

ReplacementPolicy

### Hashing Strategy
Variation:

- Linear probing
- Quadratic probing
- Double hashing

Protected by:

HashSet

through:

- Hash()
- ProbeIndex()
- Fingerprint()

#### Visualization Layer
Variation:

- Grid view
- Compact view
- Educational view

Protected by:

VisualizationController

## GRASP Principle 7 — Pure Fabrication
### Definition
Introduce a class that does not naturally belong to the domain but improves design quality.

#### ConfigurationController
Created to:
- Reduce coupling
- Increase cohesion
- Coordinate workflows

#### VisualizationController
It is not part of cache architecture, but is created solely to manage rendering workflows.

#### AddressProcessingController
Created to coordinate translation workflows.

## GRASP Principle 8 — Indirection
### Goal
Introduce an intermediate object to reduce direct dependencies.

Example
Without Indirection:
```txt
AddressInputView
      |
      v
Cache
```

With Indirection:
```txt
AddressInputView
      |
      v
AddressProcessingController
      |
      v
CacheResolutionController
      |
      v
Cache
```
Benefits:
* lower coupling
* easier testing
* easier maintenance

## GRASP Responsibility Matrix

| Class                       | Primary GRASP Role                  |
| :---                        | :---                                |
| Cache                       | Information Expert                  |
| CacheSet                    | Information Expert                  |
| CacheLine                   | Information Expert                  |
| AddressMapper               | Information Expert                  |
| HashSet                     | Information Expert                  |
| ConfigurationController     | Controller / Pure Fabrication       |
| AddressProcessingController | Controller / Indirection            |
| CacheResolutionController   | Controller / Indirection            |
| VisualizationController     | Controller / Pure Fabrication       |
| ReplacementPolicy           | Polymorphism / Protected Variations |
| LRUPolicy                   | Polymorphism                        |
| FIFOPolicy                  | Polymorphism                        |
| Metrics                     | High Cohesion                       |
| Entry                       | High Cohesion                       |


| Validation Checklist         | Check Status |
| :---                         | :---         |
| Controllers assigned         | ✓            |
| Experts assigned             | ✓            |
| Low coupling validated       | ✓            |
| High cohesion validated      | ✓            |
| Polymorphism applied         | ✓            |
| Protected variations applied | ✓            |
| Pure fabrication justified   | ✓            |
| Indirection justified        | ✓            |


## Traceability Mapping
| Source Artifact             | Supported By                        |
| :---                        | :---                                |
| US-1.1 Cache Configuration  | ConfigurationController, Cache      |
| US-1.2 Address Mapping      | AddressMapper                       |
| US-1.3 Cache Resolution     | CacheResolutionController, CacheSet |
| US-1.4 Replacement Policies | ReplacementPolicy                   |
| US-1.5 Visualization        | VisualizationController             |
| US-1.6 Metrics              | Metrics                             |
| HashSet Implementation      | HashSet, Entry                      |

## Acceptance Criteria
* All major classes have assigned responsibilities.
* Controller classes are identified.
* Information Experts are justified.
* Low coupling is demonstrated.
* High cohesion is demonstrated.
* Polymorphism is applied to replacement policies.
* Protected variations are documented.
* Pure Fabrication classes are justified.
* Indirection is documented.
* Traceability to requirements is established.

## Technical Notes
Store in:

docs/design/grasp.md

This artifact completes the major OOAD design phase and serves as the rationale behind the Design Class Diagram, Sequence Diagrams, and future implementation decisions. The next logical artifact is Operation Contracts, which bridge SSD system operations to concrete postconditions and state changes in the domain model.
