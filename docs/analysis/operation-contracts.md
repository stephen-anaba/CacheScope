# Operations Contracts

## OC-1 Configure Cache
### Operation
configureCache(size, associativity, blockSize, policy)

### Cross References
* CUC-1 Configure Cache

### Preconditions
* Simulation not currently running.
* Parameters valid.

### Postconditions
* Cache object created.
* Sets initialized.
* Replacement policy selected.
* Metrics reset.

---

## OC-2 Submit Address
### Operation
submitAddress(hexAddress)

### Cross References
* CUC-2 Submit Memory Address

### Preconditions
* Cache configured.
* Address valid hexadecimal.

### Postconditions
* Address translated.
* Cache searched.
* Hit or miss recorded.
* Cache state updated.
* Visualization refreshed.
* Metrics recalculated.

---

## OC-3 Replace Cache Line
### Operation
replaceCacheLine(setIndex, newBlock)

### Cross References
* CUC-12 Replace Cache Line

### Preconditions
* Cache set full.
* Miss detected.

### Postconditions
* Victim line selected.
* Existing line evicted.
* New line inserted.
* Eviction metadata updated.

