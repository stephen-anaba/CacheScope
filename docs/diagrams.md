# Diagram Flows

## Use Case Diagram Flow
Primary Actor
* User
System Boundary
* CacheScope Core Simulation System
Use Case Relationships

<div align='center'>
  <img src="docs/images/use_case_diagram.png" height='600' width='110' alt="Use Case Diagram Flow">
  <p><b>Fig. 1:</b> Use Case Diagram Flow </p>
</div>

                    +----------------------------------+
                    |        CacheScope System         |
                    |----------------------------------|
                    |                                  |
User -------------->| (CUC-1 Configure Cache)          |
                    |                                  |
User -------------->| (CUC-2 Submit Memory Address)   |
                    |            |                     |
                    |            v                     |
                    |     (CUC-4 Input Address)        |
                    |            |                     |
                    |            v                     |
                    |     (CUC-5 Translate Address)   |
                    |            |                     |
                    |            v                     |
                    |     (CUC-6 Visualize Address)   |
                    |            |                     |
                    |            v                     |
                    |     (CUC-7 Search Cache Set)    |
                    |         /           \            |
                    |        v             v           |
                    | (CUC-8 Hit)   (CUC-9 Miss)      |
                    |                     |            |
                    |                     v            |
                    |          (CUC-12 Replace Line)  |
                    |             /           \        |
                    |            v             v       |
                    |      (CUC-10 LRU)  (CUC-11 FIFO)|
                    |                                  |
                    |     (CUC-3 Update Cache State)  |
                    |                |                 |
                    |                v                 |
                    |     (CUC-13 Render Cache State) |
                    |                |                 |
                    |                v                 |
                    |   (CUC-14 Highlight Events)     |
                    |                |                 |
                    |                v                 |
                    |    (CUC-15 Animate Evictions)   |
                    |                                  |
                    |    (CUC-16 Calculate Hit Rate)  |
                    |    (CUC-17 Calculate Miss Rate) |
                    |    (CUC-18 Display Metrics)     |
                    +----------------------------------+

Main Scenario Flow
Main Success Scenario — Cache Hit
Preconditions
* Cache has been configured.
* Simulation is initialized.
Flow
1. User configures cache parameters.
2. User submits memory address.
3. System validates hexadecimal input.
4. System decomposes address into:
    * tag
    * index
    * offset
5. System visualizes address bits.
6. System searches corresponding cache set.
7. Matching cache line is found.
8. System classifies access as cache hit.
9. System updates cache metadata.
10. System renders updated cache state.
11. System highlights hit visually.
12. System recalculates hit/miss statistics.
13. System displays live metrics.
Postconditions
* Cache state remains consistent.
* Metrics updated successfully.

Alternate Scenario Flow
Alternate Scenario — Cache Miss With Eviction
Trigger
* Requested cache line does not exist.
Flow
1. Cache set search fails.
2. System classifies access as miss.
3. System checks for available cache line.
4. If set is full:
    * invoke replacement policy.
5. LRU or FIFO eviction executed.
6. Existing cache line replaced.
7. Cache state updated.
8. Eviction animation rendered.
9. Miss statistics updated.
10. Live metrics refreshed.
Postconditions
* New memory block inserted.
* Evicted block removed correctly.

Failure Scenario Flow
Failure Scenario — Invalid Address Input
Trigger
* User enters malformed hexadecimal address.
Flow
1. User submits invalid address.
2. Input validation fails.
3. System rejects request.
4. Error message displayed:
    * invalid hexadecimal format
5. Simulation state remains unchanged.
Postconditions
* No cache mutation occurs.
* Metrics remain unchanged.

## System Sequence Diagrams (SSDs)
SSD — Configure Cache
User -> CacheScopeSystem:
    configureCache(size, associativity, blockSize, policy)

CacheScopeSystem -> User:
    configurationConfirmed()

SSD — Submit Memory Address
User -> CacheScopeSystem:
    submitAddress(hexAddress)

CacheScopeSystem -> User:
    displayAddressBreakdown()

CacheScopeSystem -> User:
    displayHitOrMiss()

CacheScopeSystem -> User:
    renderUpdatedCache()

CacheScopeSystem -> User:
    displayMetrics()

## Operations Contracts
OC-1 Configure Cache
Operation
configureCache(size, associativity, blockSize, policy)
Cross References
* CUC-1 Configure Cache
Preconditions
* Simulation not currently running.
* Parameters valid.
Postconditions
* Cache object created.
* Sets initialized.
* Replacement policy selected.
* Metrics reset.

OC-2 Submit Address
Operation
submitAddress(hexAddress)
Cross References
* CUC-2 Submit Memory Address
Preconditions
* Cache configured.
* Address valid hexadecimal.
Postconditions
* Address translated.
* Cache searched.
* Hit or miss recorded.
* Cache state updated.
* Visualization refreshed.
* Metrics recalculated.

OC-3 Replace Cache Line
Operation
replaceCacheLine(setIndex, newBlock)
Cross References
* CUC-12 Replace Cache Line
Preconditions
* Cache set full.
* Miss detected.
Postconditions
* Victim line selected.
* Existing line evicted.
* New line inserted.
* Eviction metadata updated.

## Sequence Diagram — Cache Hit
User
 |
 | submitAddress()
 v
UIController
 |
 | validateInput()
 v
AddressTranslator
 |
 | decomposeAddress()
 v
CacheController
 |
 | searchSet()
 v
CacheSet
 |
 | containsTag()
 v
CacheLine

CacheLine --> CacheSet : hitFound

CacheSet --> CacheController : hit

CacheController --> MetricsManager :
    incrementHit()

CacheController --> VisualizationEngine :
    renderHit()

VisualizationEngine --> User :
    updatedVisualization()

## Sequence Diagram — Cache Miss + Eviction
User
 |
 | submitAddress()
 v
UIController
 |
 v
AddressTranslator
 |
 v
CacheController
 |
 | searchSet()
 v
CacheSet
 |
 | missDetected
 v
ReplacementPolicy
 |
 | selectVictim()
 v
CacheLine

ReplacementPolicy --> CacheController :
    victimSelected

CacheController --> CacheSet :
    replaceLine()

CacheController --> MetricsManager :
    incrementMiss()

CacheController --> VisualizationEngine :
    animateEviction()

VisualizationEngine --> User :
    evictionRendered()

## Core Conceptual Class Diagram
+-------------------+
| Cache             |
+-------------------+
| size              |
| associativity     |
| blockSize         |
+-------------------+
| accessAddress()   |
| updateState()     |
+-------------------+
          |
          | contains
          v
+-------------------+
| CacheSet          |
+-------------------+
| index             |
| lines             |
+-------------------+
| searchLine()      |
| replaceLine()     |
+-------------------+
          |
          | contains
          v
+-------------------+
| CacheLine         |
+-------------------+
| tag               |
| validBit          |
| timestamp         |
+-------------------+
| updateMetadata()  |
+-------------------+

+-------------------+
| AddressTranslator |
+-------------------+
| translate()       |
| visualizeBits()   |
+-------------------+

+----------------------+
| ReplacementPolicy    |
+----------------------+
| selectVictim()       |
+----------------------+
           ^
           |
   -----------------
   |               |
+---------+   +---------+
| LRU     |   | FIFO    |
+---------+   +---------+

+-------------------+
| MetricsManager    |
+-------------------+
| hitCount          |
| missCount         |
+-------------------+
| calculateRates()  |
+-------------------+

+----------------------+
| VisualizationEngine  |
+----------------------+
| renderCache()        |
| highlightEvents()    |
| animateEviction()    |
+----------------------+

## Boundary / Control / Entity Class Diagram
Boundary Classes
* SimulationUI
* MetricsDashboard
* CacheVisualizer

Control Classes
* CacheController
* AddressTranslator
* SimulationManager
* MetricsManager

Entity Classes
* Cache
* CacheSet
* CacheLine
* Address
* ReplacementPolicy

## Package Diagram Flow
+----------------------+
| Presentation Layer   |
|----------------------|
| UI                   |
| Visualization        |
+----------------------+
           |
           v
+----------------------+
| Application Layer    |
|----------------------|
| CacheController      |
| SimulationManager    |
| MetricsManager       |
+----------------------+
           |
           v
+----------------------+
| Domain Layer         |
|----------------------|
| Cache                |
| CacheSet             |
| CacheLine            |
| AddressTranslator    |
| ReplacementPolicy    |
+----------------------+
           |
           v
+----------------------+
| Infrastructure Layer |
|----------------------|
| Rendering Engine     |
| Persistence (future) |
+----------------------+

## Package Dependency Flow
Presentation
    ↓
Application
    ↓
Domain
    ↓
Infrastructure

## Important Architectural Properties
* Unidirectional dependency flow
* High cohesion within packages
* Loose coupling between subsystems
* Replaceable visualization layer
* Extensible replacement-policy subsystem

## GRASP Principles Applied
### 1. Information Expert
Applied To
* CacheSet
* Cache
Reason
They contain cache lines and therefore own search/replacement responsibilities.

### 2. Controller
Applied To
* CacheController
* SimulationManager
Reason
Coordinate system operations between UI and domain objects.

### 3. Low Coupling
Applied Through
* Separation of:
    * visualization
    * analytics
    * replacement policy
    * cache domain logic
Result
Subsystems remain independently modifiable.

### 4. High Cohesion
Applied Through
* Dedicated responsibilities:
    * AddressTranslator only handles mapping.
    * MetricsManager only handles statistics.
    * VisualizationEngine only handles rendering.

### 5. Polymorphism
Applied To
* ReplacementPolicy
Reason
LRU and FIFO implement different eviction behaviors using a common interface.

### 6. Pure Fabrication
Applied To
* MetricsManager
* VisualizationEngine
Reason
These classes improve separation of concerns and reduce domain-object overload.

### 7. Indirection
Applied Through
* CacheController
Reason
Acts as intermediary between UI and cache domain.

### 8. Protected Variations
Applied To
* Replacement policy abstraction
* Visualization subsystem abstraction
Reason
Future policies (Random, LFU) can be added without altering core cache logic.
