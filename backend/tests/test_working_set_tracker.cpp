// test_working_set_tracker
// This is the Catch2 v3 test implementation for WorkingSetTracker

#include <catch2/catch_test_macros.hpp>

#include "simulation/working_set_tracker.h"

#include <cstddef>
#include <cstdint>
#include <stdexcept>

// ==================================================
// 1. INITIALIZATION
// ==================================================

TEST_CASE(
    "WorkingSetTracker initializes with empty statistics",
    "[working_set_tracker][initialization]"
) {
    WorkingSetTracker tracker(8);

    REQUIRE(tracker.getUniqueBlockCount() == 0);

    const auto& statistics = tracker.getStatistics();

    REQUIRE(statistics.totalAccesses == 0);
    REQUIRE(statistics.uniqueBlocks == 0);
    REQUIRE(statistics.repeatedAccesses == 0);
    REQUIRE(statistics.compulsoryMisses == 0);
    REQUIRE(statistics.compulsoryMissRate == 0.0);

    REQUIRE(tracker.getHashSetCapacity() == 16);
    REQUIRE(tracker.getHashSetLoadFactor() == 0.0);
}

TEST_CASE(
    "WorkingSetTracker rejects zero block size",
    "[working_set_tracker][initialization][errors]"
) {
    REQUIRE_THROWS_AS(
        WorkingSetTracker(0),
        std::invalid_argument
    );
}

TEST_CASE(
    "WorkingSetTracker accepts a custom initial HashSet capacity",
    "[working_set_tracker][initialization]"
) {
    WorkingSetTracker tracker(8, 32);

    REQUIRE(tracker.getHashSetCapacity() == 32);
    REQUIRE(tracker.getUniqueBlockCount() == 0);
}


// ==================================================
// 2. INDIVIDUAL MEMORY ACCESS
// ==================================================

TEST_CASE(
    "WorkingSetTracker identifies first-time memory accesses",
    "[working_set_tracker][access]"
) {
    WorkingSetTracker tracker(8);

    const bool firstAccess = tracker.recordAccess(0x1000);

    REQUIRE(firstAccess);

    const auto& statistics = tracker.getStatistics();

    REQUIRE(statistics.totalAccesses == 1);
    REQUIRE(statistics.uniqueBlocks == 1);
    REQUIRE(statistics.repeatedAccesses == 0);
    REQUIRE(statistics.compulsoryMisses == 1);
    REQUIRE(statistics.compulsoryMissRate == 1.0);
}

TEST_CASE(
    "WorkingSetTracker identifies repeated memory accesses",
    "[working_set_tracker][access]"
) {
    WorkingSetTracker tracker(8);

    REQUIRE(tracker.recordAccess(0x1000));

    const bool repeatedAccess = tracker.recordAccess(0x1000);

    REQUIRE_FALSE(repeatedAccess);

    const auto& statistics = tracker.getStatistics();

    REQUIRE(statistics.totalAccesses == 2);
    REQUIRE(statistics.uniqueBlocks == 1);
    REQUIRE(statistics.repeatedAccesses == 1);
    REQUIRE(statistics.compulsoryMisses == 1);
    REQUIRE(statistics.compulsoryMissRate == 0.5);
}

TEST_CASE(
    "WorkingSetTracker recognizes addresses within the same block",
    "[working_set_tracker][access]"
) {
    WorkingSetTracker tracker(8);

    REQUIRE(tracker.recordAccess(0x1000));

    // Both addresses belong to the same 8-byte block.
    REQUIRE_FALSE(tracker.recordAccess(0x1001));
    REQUIRE_FALSE(tracker.recordAccess(0x1004));
    REQUIRE_FALSE(tracker.recordAccess(0x1007));

    const auto& statistics = tracker.getStatistics();

    REQUIRE(statistics.totalAccesses == 4);
    REQUIRE(statistics.uniqueBlocks == 1);
    REQUIRE(statistics.repeatedAccesses == 3);
}

TEST_CASE(
    "WorkingSetTracker identifies different memory blocks",
    "[working_set_tracker][access]"
) {
    WorkingSetTracker tracker(8);

    REQUIRE(tracker.recordAccess(0x1000));
    REQUIRE(tracker.recordAccess(0x1008));
    REQUIRE(tracker.recordAccess(0x1010));

    const auto& statistics = tracker.getStatistics();

    REQUIRE(statistics.totalAccesses == 3);
    REQUIRE(statistics.uniqueBlocks == 3);
    REQUIRE(statistics.repeatedAccesses == 0);
    REQUIRE(statistics.compulsoryMisses == 3);
    REQUIRE(statistics.compulsoryMissRate == 1.0);
}

TEST_CASE(
    "WorkingSetTracker accepts address zero",
    "[working_set_tracker][access]"
) {
    WorkingSetTracker tracker(8);

    REQUIRE(tracker.recordAccess(0));

    REQUIRE_FALSE(tracker.recordAccess(0));

    REQUIRE(tracker.getUniqueBlockCount() == 1);
    REQUIRE(tracker.getStatistics().repeatedAccesses == 1);
}

TEST_CASE(
    "WorkingSetTracker supports the complete uint64_t address range",
    "[working_set_tracker][access]"
) {
    WorkingSetTracker tracker(8);

    const uint64_t maximumAddress = UINT64_MAX;

    REQUIRE(tracker.recordAccess(maximumAddress));

    REQUIRE_FALSE(tracker.recordAccess(maximumAddress));

    REQUIRE(tracker.getUniqueBlockCount() == 1);

    REQUIRE(
        tracker.getStatistics().totalAccesses == 2
    );
}


// ==================================================
// 3. WORKING-SET STATISTICS
// ==================================================

TEST_CASE(
    "WorkingSetTracker calculates working-set statistics correctly",
    "[working_set_tracker][statistics]"
) {
    WorkingSetTracker tracker(8);

    const uint64_t addresses[] = {
        0x1000,
        0x1004,
        0x1008,
        0x1010,
        0x1000
    };

    for (uint64_t address : addresses) {
        tracker.recordAccess(address);
    }

    const auto& statistics = tracker.getStatistics();

    REQUIRE(statistics.totalAccesses == 5);
    REQUIRE(statistics.uniqueBlocks == 3);
    REQUIRE(statistics.repeatedAccesses == 2);
    REQUIRE(statistics.compulsoryMisses == 3);

    REQUIRE(statistics.compulsoryMissRate == 0.6);

    REQUIRE(
        statistics.uniqueBlocks +
        statistics.repeatedAccesses ==
        statistics.totalAccesses
    );
}

TEST_CASE(
    "WorkingSetTracker exposes HashSet statistics",
    "[working_set_tracker][statistics]"
) {
    WorkingSetTracker tracker(8, 16);

    REQUIRE(tracker.getHashSetCapacity() == 16);
    REQUIRE(tracker.getHashSetLoadFactor() == 0.0);

    tracker.recordAccess(0x1000);
    tracker.recordAccess(0x1008);
    tracker.recordAccess(0x1010);
    tracker.recordAccess(0x1018);

    REQUIRE(tracker.getUniqueBlockCount() == 4);
    REQUIRE(tracker.getHashSetCapacity() == 16);

    REQUIRE(
        tracker.getHashSetLoadFactor() == 0.25
    );

    // The probe distance is implementation-dependent.
    // It must nevertheless be a valid non-negative value.
    REQUIRE(tracker.getMaximumProbeDistance() >= 0);
}


// ==================================================
// 4. HASHSET RESIZING
// ==================================================

TEST_CASE(
    "WorkingSetTracker maintains statistics after HashSet resizing",
    "[working_set_tracker][resizing]"
) {
    WorkingSetTracker tracker(8, 8);

    constexpr uint64_t NUMBER_OF_BLOCKS = 100;

    for (uint64_t i = 0; i < NUMBER_OF_BLOCKS; ++i) {

        const uint64_t address = i * 8;

        REQUIRE(tracker.recordAccess(address));
    }

    const auto& statistics = tracker.getStatistics();

    REQUIRE(statistics.totalAccesses == NUMBER_OF_BLOCKS);
    REQUIRE(statistics.uniqueBlocks == NUMBER_OF_BLOCKS);
    REQUIRE(statistics.repeatedAccesses == 0);
    REQUIRE(statistics.compulsoryMisses == NUMBER_OF_BLOCKS);
    REQUIRE(statistics.compulsoryMissRate == 1.0);

    REQUIRE(tracker.getUniqueBlockCount() == NUMBER_OF_BLOCKS);

    // Capacity must have increased beyond the initial 8 slots.
    REQUIRE(tracker.getHashSetCapacity() > 8);

    REQUIRE(tracker.getHashSetLoadFactor() <= 0.70);
}

TEST_CASE(
    "WorkingSetTracker correctly detects repeated accesses after resizing",
    "[working_set_tracker][resizing]"
) {
    WorkingSetTracker tracker(8, 8);

    for (uint64_t i = 0; i < 100; ++i) {
        REQUIRE(tracker.recordAccess(i * 8));
    }

    // Access blocks that have already been inserted.
    for (uint64_t i = 0; i < 100; ++i) {
        REQUIRE_FALSE(tracker.recordAccess(i * 8));
    }

    const auto& statistics = tracker.getStatistics();

    REQUIRE(statistics.totalAccesses == 200);
    REQUIRE(statistics.uniqueBlocks == 100);
    REQUIRE(statistics.repeatedAccesses == 100);
    REQUIRE(statistics.compulsoryMisses == 100);

    REQUIRE(statistics.compulsoryMissRate == 0.5);
}


// ==================================================
// 5. RESET BEHAVIOR
// ==================================================

TEST_CASE(
    "WorkingSetTracker reset clears all statistics",
    "[working_set_tracker][reset]"
) {
    WorkingSetTracker tracker(8);

    tracker.recordAccess(0x1000);
    tracker.recordAccess(0x1000);
    tracker.recordAccess(0x1008);

    REQUIRE(tracker.getStatistics().totalAccesses == 3);

    tracker.reset();

    const auto& statistics = tracker.getStatistics();

    REQUIRE(statistics.totalAccesses == 0);
    REQUIRE(statistics.uniqueBlocks == 0);
    REQUIRE(statistics.repeatedAccesses == 0);
    REQUIRE(statistics.compulsoryMisses == 0);
    REQUIRE(statistics.compulsoryMissRate == 0.0);

    REQUIRE(tracker.getUniqueBlockCount() == 0);
}

TEST_CASE(
    "WorkingSetTracker reset preserves HashSet capacity",
    "[working_set_tracker][reset]"
) {
    WorkingSetTracker tracker(8, 8);

    for (uint64_t i = 0; i < 100; ++i) {
        tracker.recordAccess(i * 8);
    }

    const size_t previousCapacity =
        tracker.getHashSetCapacity();

    REQUIRE(previousCapacity > 8);

    tracker.reset();

    REQUIRE(
        tracker.getHashSetCapacity() == previousCapacity
    );

    REQUIRE(tracker.getHashSetLoadFactor() == 0.0);
}

TEST_CASE(
    "WorkingSetTracker accepts new accesses after reset",
    "[working_set_tracker][reset]"
) {
    WorkingSetTracker tracker(8);

    tracker.recordAccess(0x1000);
    tracker.recordAccess(0x1000);

    tracker.reset();

    // The previously accessed block becomes new again.
    REQUIRE(tracker.recordAccess(0x1000));

    const auto& statistics = tracker.getStatistics();

    REQUIRE(statistics.totalAccesses == 1);
    REQUIRE(statistics.uniqueBlocks == 1);
    REQUIRE(statistics.repeatedAccesses == 0);
    REQUIRE(statistics.compulsoryMisses == 1);
    REQUIRE(statistics.compulsoryMissRate == 1.0);
}

