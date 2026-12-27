// working_set_tracker.h
// Purpose: track unique memory blocks accessed throughtout a
// simulation. 
// Underlying storage: custom HashSet


#pragma once

#include "../data_structures/hash_set.h"

#include <cstddef>
#include <cstdint>

struct WorkingSetStatistics {
    uint64_t uniqueBlocks = 0;
    uint64_t repeatedAccesses = 0;
    uint64_t totalAccesses = 0;
    uint64_t compulsoryMisses = 0;

    double compulsoryMissRate = 0.0;
};

class WorkingSetTracker {
private:
    HashSet accessedBlocks_;

    uint64_t blockSize_;

    WorkingSetStatistics statistics_{};

public:
    explicit WorkingSetTracker(
        uint64_t blockSize,
        size_t initialCapacity = 16
    );

    // Records one memory access.
    // Returns true if the block is accessed for the first time.
    bool recordAccess(uint64_t address); 

    // Clears tracking state.
    void reset();

    // Returns working-set statistics.
    const WorkingSetStatistics& getStatistics() const;

    // Returns the number of unique blocks.
    size_t getUniqueBlockCount() const;

    // Returns the underlying HashSet statistics.
    size_t getHashSetCapacity() const;

    // Returns underlying HashSet load factor.
    double getHashSetLoadFactor() const;

    // Returns the maximum HashSet probe distance.
    size_t getMaximumProbeDistance() const;
};

