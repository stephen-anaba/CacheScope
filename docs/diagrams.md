# Diagram Flows

## Use Case Diagram Flow
Primary Actor
* User
System Boundary
* CacheScope Core Simulation System
Use Case Relationships

<div align='center'>
  <img src="images/use_case_diagram.png" height='200' width='600' alt="Use Case Diagram Flow">
  <p><b>Fig. 1:</b> Use Case Diagram Flow </p>
</div> 

### Main Scenario Flow

#### Main Success Scenario — Cache Hit

Preconditions
* Cache has been configured.
* Simulation is initialized.

#### Flow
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

#### Postconditions
* Cache state remains consistent.
* Metrics updated successfully.

### Alternate Scenario Flow

#### Alternate Scenario — Cache Miss With Eviction

#### Trigger
* Requested cache line does not exist.

#### Flow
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

#### Postconditions
* New memory block inserted.
* Evicted block removed correctly.

### Failure Scenario Flow
Failure Scenario — Invalid Address Input

#### Trigger
* User enters malformed hexadecimal address.

#### Flow
1. User submits invalid address.
2. Input validation fails.
3. System rejects request.
4. Error message displayed:
    * invalid hexadecimal format
5. Simulation state remains unchanged.

#### Postconditions
* No cache mutation occurs.
* Metrics remain unchanged.

## System Sequence Diagrams (SSDs)
### SSD — Configure Cache
<div align='center'>
  <img src="images/ssd_ConfigureCache.png" height='300' width='400' alt="SSD - Configure Cache">
  <p><b>Fig. 2:</b> Configure Cache </p>
</div>

### SSD — Submit Memory Address
<div align='center'>
  <img src="images/ssd_SubmitMemoryAddress.png" height='400' width='300' alt="SSD - Submit Memory Address">
  <p><b>Fig. 3:</b> Submit Memory Address </p>
</div>

## Operations Contracts
### OC-1 Configure Cache
#### Operation
configureCache(size, associativity, blockSize, policy)
#### Cross References
* CUC-1 Configure Cache
#### Preconditions
* Simulation not currently running.
* Parameters valid.
#### Postconditions
* Cache object created.
* Sets initialized.
* Replacement policy selected.
* Metrics reset.

### OC-2 Submit Address
#### Operation
submitAddress(hexAddress)
#### Cross References
* CUC-2 Submit Memory Address
#### Preconditions
* Cache configured.
* Address valid hexadecimal.
#### Postconditions
* Address translated.
* Cache searched.
* Hit or miss recorded.
* Cache state updated.
* Visualization refreshed.
* Metrics recalculated.

### OC-3 Replace Cache Line
#### Operation
replaceCacheLine(setIndex, newBlock)
#### Cross References
* CUC-12 Replace Cache Line
#### Preconditions
* Cache set full.
* Miss detected.
#### Postconditions
* Victim line selected.
* Existing line evicted.
* New line inserted.
* Eviction metadata updated.

## Sequence Diagram — Cache Hit

<div align='center'>
  <img src="images/sd_CacheHit.png" height='300' width='400' alt="SD - Cache Hit">
  <p><b>Fig. 4:</b> Cache Hit </p>
</div>

## Sequence Diagram — Cache Miss + Eviction
<div align='center'>
  <img src="images/sd_CacheMissAndEviction.png" height='300' width='500' alt="SD - Cache Miss & Eviction">
  <p><b>Fig. 5:</b> Cache Miss and Eviction </p>
</div>

## Core Conceptual Class Diagram
<div align='center'>
  <img src="images/core_conceptual_class_diagram.png" height='350' width='400' alt="Core Conceptual Class Diagram">
  <p><b>Fig. 6:</b> Core Conceptual Class Diagram </p>
</div>

## Boundary / Control / Entity Class Diagram
### Boundary Classes
* SimulationUI
* MetricsDashboard
* CacheVisualizer

### Control Classes
* CacheController
* AddressTranslator
* SimulationManager
* MetricsManager

### Entity Classes
* Cache
* CacheSet
* CacheLine
* Address
* ReplacementPolicy

## Package Diagram Flow
<div align='center'>
  <img src="images/package_diagram.png" height='400' width='400' alt="Package Diagram">
  <p><b>Fig. 7:</b> Package Diagram </p>
</div>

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
