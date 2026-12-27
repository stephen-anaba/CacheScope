// working_set_tracker.cpp


#include "working_set_tracker.h"

#include <stdexcept>

// --------------------------------------------------
// CONSTRUCTION
// --------------------------------------------------

WorkingSetTracker::WorkingSetTracker(
    uint64_t blockSize,
    size_t initialCapacity
)
    : accessedBlocks_(initialCapacity),
      blockSize_(blockSize) {

    if (blockSize_ == 0) {
        throw std::invalid_argument(
            "WorkingSetTracker block size must be greater than zero."
        );
    }
}

// --------------------------------------------------
// RECORD ACCESS
// --------------------------------------------------

bool WorkingSetTracker::recordAccess(uint64_t address) {

    // Convert the memory address into its cache block identifier.
    const uint64_t blockId = address / blockSize_;

    ++statistics_.totalAccesses;

    // Determine whether this block has been accessed before.
    const bool isFirstAccess = accessedBlocks_.Add(blockId);

    if (isFirstAccess) {

        ++statistics_.uniqueBlocks;

        // Every first-time block access is a compulsory miss
        // in the working-set model.
        ++statistics_.compulsoryMisses;

    } else {

        ++statistics_.repeatedAccesses;
    }

    // Update compulsory miss rate.
    statistics_.compulsoryMissRate =
        static_cast<double>(statistics_.compulsoryMisses) /
        static_cast<double>(statistics_.totalAccesses);

    return isFirstAccess;
}

// --------------------------------------------------
// RESET
// --------------------------------------------------

void WorkingSetTracker::reset() {

    accessedBlocks_.Clear();

    statistics_ = WorkingSetStatistics{};
}

// --------------------------------------------------
// STATISTICS
// --------------------------------------------------

const WorkingSetStatistics&
WorkingSetTracker::getStatistics() const {

    return statistics_;
}

size_t WorkingSetTracker::getUniqueBlockCount() const {

    return accessedBlocks_.GetSize();
}

size_t WorkingSetTracker::getHashSetCapacity() const {

    return accessedBlocks_.GetCapacity();
}

double WorkingSetTracker::getHashSetLoadFactor() const {

    return accessedBlocks_.GetLoadFactor();
}

size_t WorkingSetTracker::getMaximumProbeDistance() const {

    return accessedBlocks_.GetMaxProbeDistance();
}

/*void WorkingSetTracker::recordCompulsoryMiss() {

    ++statistics_.compulsoryMisses;

    statistics_.compulsoryMissRate =
        statistics_.totalAccesses > 0
            ? static_cast<double>(statistics_.compulsoryMisses) /
              static_cast<double>(statistics_.totalAccesses)
            : 0.0;
}*/
