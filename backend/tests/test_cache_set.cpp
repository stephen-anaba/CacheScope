// tests % vim test_cache_set.cpp


#include <catch2/catch_test_macros.hpp>

#include "cache/cache_set.h"
#include "cache/fifo_policy.h"
#include "cache/lru_policy.h"
#include "cache/random_policy.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <stdexcept>

// --------------------------------------------------
// TEST HELPERS
// --------------------------------------------------

namespace {

std::shared_ptr<ReplacementPolicy> createFIFOPolicy() {
    return std::make_shared<FIFOPolicy>();
}

std::shared_ptr<ReplacementPolicy> createLRUPolicy() {
    return std::make_shared<LRUPolicy>();
}

} // namespace


// --------------------------------------------------
// INITIALIZATION
// --------------------------------------------------

TEST_CASE(
    "CacheSet initializes with the requested associativity",
    "[cache-set]"
) {
    CacheSet set(4, createFIFOPolicy());

    REQUIRE(set.getLines().size() == 4);

    for (const CacheLine& line : set.getLines()) {
        REQUIRE_FALSE(line.isValid());
        REQUIRE_FALSE(line.isDirty());
    }
}

TEST_CASE(
    "CacheSet rejects zero associativity",
    "[cache-set]"
) {
    REQUIRE_THROWS_AS(
        CacheSet(0, createFIFOPolicy()),
        std::invalid_argument
    );
}

TEST_CASE(
    "CacheSet rejects a null replacement policy",
    "[cache-set]"
) {
    REQUIRE_THROWS_AS(
        CacheSet(4, nullptr),
        std::invalid_argument
    );
}


// --------------------------------------------------
// FIRST INSERTION
// --------------------------------------------------

TEST_CASE(
    "CacheSet inserts a block into an available line",
    "[cache-set]"
) {
    CacheSet set(2, createFIFOPolicy());

    const CacheSetResult result =
        set.access(42, 10, false);

    REQUIRE_FALSE(result.hit);
    REQUIRE_FALSE(result.eviction);
    REQUIRE(result.way == 0);
    REQUIRE(result.evictedTag == 0);
    REQUIRE_FALSE(result.evictedDirty);

    REQUIRE(set.getLines()[0].isValid());
    REQUIRE(set.getLines()[0].getTag() == 42);
    REQUIRE_FALSE(set.getLines()[0].isDirty());
}

TEST_CASE(
    "CacheSet inserts blocks into available ways before eviction",
    "[cache-set]"
) {
    CacheSet set(3, createFIFOPolicy());

    const CacheSetResult first =
        set.access(10, 1, false);

    const CacheSetResult second =
        set.access(20, 2, false);

    const CacheSetResult third =
        set.access(30, 3, false);

    REQUIRE_FALSE(first.eviction);
    REQUIRE_FALSE(second.eviction);
    REQUIRE_FALSE(third.eviction);

    REQUIRE(first.way == 0);
    REQUIRE(second.way == 1);
    REQUIRE(third.way == 2);

    REQUIRE(set.getLines()[0].getTag() == 10);
    REQUIRE(set.getLines()[1].getTag() == 20);
    REQUIRE(set.getLines()[2].getTag() == 30);
}


// --------------------------------------------------
// CACHE HITS
// --------------------------------------------------

TEST_CASE(
    "CacheSet identifies an existing tag as a hit",
    "[cache-set]"
) {
    CacheSet set(2, createFIFOPolicy());

    set.access(42, 10, false);

    const CacheSetResult result =
        set.access(42, 20, false);

    REQUIRE(result.hit);
    REQUIRE_FALSE(result.eviction);
    REQUIRE(result.way == 0);

    REQUIRE(set.getLines()[0].getTag() == 42);
}

TEST_CASE(
    "CacheSet does not insert duplicate lines on a hit",
    "[cache-set]"
) {
    CacheSet set(2, createFIFOPolicy());

    set.access(42, 10, false);
    set.access(42, 20, false);

    size_t validLines = 0;

    for (const CacheLine& line : set.getLines()) {
        if (line.isValid()) {
            ++validLines;
        }
    }

    REQUIRE(validLines == 1);
}


// --------------------------------------------------
// CACHE MISSES
// --------------------------------------------------

TEST_CASE(
    "CacheSet identifies a missing tag as a miss",
    "[cache-set]"
) {
    CacheSet set(2, createFIFOPolicy());

    set.access(10, 1, false);

    const CacheSetResult result =
        set.access(20, 2, false);

    REQUIRE_FALSE(result.hit);
    REQUIRE_FALSE(result.eviction);
    REQUIRE(result.way == 1);
}


// --------------------------------------------------
// WRITE OPERATIONS
// --------------------------------------------------

TEST_CASE(
    "CacheSet marks newly inserted blocks dirty on writes",
    "[cache-set]"
) {
    CacheSet set(2, createFIFOPolicy());

    const CacheSetResult result =
        set.access(100, 10, true);

    REQUIRE_FALSE(result.hit);
    REQUIRE_FALSE(result.eviction);

    REQUIRE(set.getLines()[result.way].isValid());
    REQUIRE(set.getLines()[result.way].isDirty());
}

TEST_CASE(
    "CacheSet marks existing blocks dirty on write hits",
    "[cache-set]"
) {
    CacheSet set(2, createFIFOPolicy());

    set.access(100, 10, false);

    REQUIRE_FALSE(set.getLines()[0].isDirty());

    const CacheSetResult result =
        set.access(100, 20, true);

    REQUIRE(result.hit);
    REQUIRE(set.getLines()[0].isDirty());
}

TEST_CASE(
    "CacheSet preserves clean state on read hits",
    "[cache-set]"
) {
    CacheSet set(2, createFIFOPolicy());

    set.access(100, 10, false);
    set.access(100, 20, false);

    REQUIRE_FALSE(set.getLines()[0].isDirty());
}


// --------------------------------------------------
// EVICTION
// --------------------------------------------------

TEST_CASE(
    "CacheSet evicts the FIFO victim when all ways are occupied",
    "[cache-set]"
) {
    CacheSet set(2, createFIFOPolicy());

    set.access(10, 1, false);
    set.access(20, 2, false);

    const CacheSetResult result =
        set.access(30, 3, false);

    REQUIRE_FALSE(result.hit);
    REQUIRE(result.eviction);

    REQUIRE(result.way == 0);
    REQUIRE(result.evictedTag == 10);
    REQUIRE_FALSE(result.evictedDirty);

    REQUIRE(set.getLines()[0].getTag() == 30);
    REQUIRE(set.getLines()[0].isValid());

    REQUIRE(set.getLines()[1].getTag() == 20);
}

TEST_CASE(
    "CacheSet reports the correct dirty eviction state",
    "[cache-set]"
) {
    CacheSet set(2, createFIFOPolicy());

    // Insert a dirty block into the first way.
    set.access(10, 1, true);

    // Insert a clean block into the second way.
    set.access(20, 2, false);

    // FIFO selects the first inserted block.
    const CacheSetResult result =
        set.access(30, 3, false);

    REQUIRE(result.eviction);
    REQUIRE(result.evictedTag == 10);
    REQUIRE(result.evictedDirty);

    REQUIRE(set.getLines()[0].getTag() == 30);
    REQUIRE_FALSE(set.getLines()[0].isDirty());
}

TEST_CASE(
    "CacheSet correctly reports a clean eviction",
    "[cache-set]"
) {
    CacheSet set(1, createFIFOPolicy());

    set.access(100, 1, false);

    const CacheSetResult result =
        set.access(200, 2, false);

    REQUIRE(result.eviction);
    REQUIRE(result.evictedTag == 100);
    REQUIRE_FALSE(result.evictedDirty);
}


// --------------------------------------------------
// LRU INTEGRATION
// --------------------------------------------------

TEST_CASE(
    "CacheSet uses LRU metadata to select an eviction victim",
    "[cache-set]"
) {
    CacheSet set(2, createLRUPolicy());

    set.access(10, 1, false);
    set.access(20, 2, false);

    // Make tag 10 the most recently used block.
    set.access(10, 3, false);

    // Tag 20 should now be the least recently used.
    const CacheSetResult result =
        set.access(30, 4, false);

    REQUIRE(result.eviction);
    REQUIRE(result.way == 1);
    REQUIRE(result.evictedTag == 20);

    REQUIRE(set.getLines()[0].getTag() == 10);
    REQUIRE(set.getLines()[1].getTag() == 30);
}


// --------------------------------------------------
// RESET
// --------------------------------------------------

TEST_CASE(
    "CacheSet reset invalidates every cache line",
    "[cache-set]"
) {
    CacheSet set(3, createFIFOPolicy());

    set.access(10, 1, true);
    set.access(20, 2, false);
    set.access(30, 3, true);

    set.reset();

    REQUIRE(set.getLines().size() == 3);

    for (const CacheLine& line : set.getLines()) {
        REQUIRE_FALSE(line.isValid());
        REQUIRE_FALSE(line.isDirty());

        REQUIRE(line.getTag() == 0);
        REQUIRE(line.getLastAccessTime() == 0);
        REQUIRE(line.getInsertionTime() == 0);
    }
}

TEST_CASE(
    "CacheSet accepts new blocks after reset",
    "[cache-set]"
) {
    CacheSet set(2, createFIFOPolicy());

    set.access(10, 1, false);
    set.access(20, 2, false);

    set.reset();

    const CacheSetResult result =
        set.access(30, 3, false);

    REQUIRE_FALSE(result.hit);
    REQUIRE_FALSE(result.eviction);
    REQUIRE(result.way == 0);

    REQUIRE(set.getLines()[0].isValid());
    REQUIRE(set.getLines()[0].getTag() == 30);
}


// --------------------------------------------------
// RANDOM POLICY INTEGRATION
// --------------------------------------------------

TEST_CASE(
    "CacheSet works with Random replacement policy",
    "[cache-set]"
) {
    auto policy = std::make_shared<RandomPolicy>(42);

    CacheSet set(4, policy);

    set.access(10, 1, false);
    set.access(20, 2, false);
    set.access(30, 3, false);
    set.access(40, 4, false);

    const CacheSetResult result =
        set.access(50, 5, false);

    REQUIRE_FALSE(result.hit);
    REQUIRE(result.eviction);

    REQUIRE(result.way < 4);

    REQUIRE(result.evictedTag >= 10);
    REQUIRE(result.evictedTag <= 40);

    REQUIRE(set.getLines()[result.way].getTag() == 50);
}
