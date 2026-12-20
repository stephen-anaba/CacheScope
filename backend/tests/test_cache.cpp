// test_cache.cpp


#include <catch2/catch_test_macros.hpp>

#include "cache/cache.h"
#include "cache/fifo_policy.h"
#include "cache/lru_policy.h"
#include "cache/random_policy.h"

#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <stdexcept>

namespace {

constexpr uint64_t CACHE_SIZE = 64;
constexpr uint64_t ASSOCIATIVITY = 2;
constexpr uint64_t BLOCK_SIZE = 8;

std::shared_ptr<ReplacementPolicy> createFIFOPolicy() {
    return std::make_shared<FIFOPolicy>();
}

std::shared_ptr<ReplacementPolicy> createLRUPolicy() {
    return std::make_shared<LRUPolicy>();
}

std::shared_ptr<ReplacementPolicy> createRandomPolicy() {
    return std::make_shared<RandomPolicy>(42);
}

Cache createDefaultCache() {
    return Cache(
        CACHE_SIZE,
        ASSOCIATIVITY,
        BLOCK_SIZE,
        createFIFOPolicy()
    );
}

} // namespace


// ==================================================
// 1. CACHE INITIALIZATION
// ==================================================

TEST_CASE("Cache initializes correctly", "[cache][initialization]") {
    Cache cache = createDefaultCache();

    REQUIRE(cache.getSets().size() == 4);

    for (const CacheSet& set : cache.getSets()) {
        REQUIRE(set.getLines().size() == 2);

        for (const CacheLine& line : set.getLines()) {
            REQUIRE_FALSE(line.isValid());
            REQUIRE_FALSE(line.isDirty());
        }
    }

    REQUIRE(cache.getAddressMapper().getCacheSize() == 64);
    REQUIRE(cache.getAddressMapper().getAssociativity() == 2);
    REQUIRE(cache.getAddressMapper().getBlockSize() == 8);
    REQUIRE(cache.getAddressMapper().getNumberOfSets() == 4);
}

TEST_CASE("Cache exposes its replacement policy", "[cache][initialization]") {
    Cache cache = createDefaultCache();

    REQUIRE(
        dynamic_cast<const FIFOPolicy*>(
            &cache.getReplacementPolicy()
        ) != nullptr
    );
}

TEST_CASE("Cache initializes with one set", "[cache][initialization]") {
    Cache cache(16, 2, 8, createFIFOPolicy());

    REQUIRE(cache.getSets().size() == 1);
    REQUIRE(cache.getSets()[0].getLines().size() == 2);
}


// ==================================================
// 2. CONFIGURATION VALIDATION
// ==================================================

TEST_CASE("Cache rejects zero cache size", "[cache][validation]") {
    REQUIRE_THROWS_AS(
        Cache(0, 2, 8, createFIFOPolicy()),
        std::invalid_argument
    );
}

TEST_CASE("Cache rejects zero associativity", "[cache][validation]") {
    REQUIRE_THROWS_AS(
        Cache(64, 0, 8, createFIFOPolicy()),
        std::invalid_argument
    );
}

TEST_CASE("Cache rejects zero block size", "[cache][validation]") {
    REQUIRE_THROWS_AS(
        Cache(64, 2, 0, createFIFOPolicy()),
        std::invalid_argument
    );
}

TEST_CASE("Cache rejects null replacement policy", "[cache][validation]") {
    REQUIRE_THROWS_AS(
        Cache(64, 2, 8, nullptr),
        std::invalid_argument
    );
}

TEST_CASE("Cache rejects invalid block size", "[cache][validation]") {
    REQUIRE_THROWS_AS(
        Cache(48, 2, 3, createFIFOPolicy()),
        std::invalid_argument
    );
}

TEST_CASE("Cache rejects invalid associativity", "[cache][validation]") {
    REQUIRE_THROWS_AS(
        Cache(96, 3, 8, createFIFOPolicy()),
        std::invalid_argument
    );
}

TEST_CASE("Cache rejects incompatible dimensions", "[cache][validation]") {
    REQUIRE_THROWS_AS(
        Cache(40, 2, 8, createFIFOPolicy()),
        std::invalid_argument
    );
}

TEST_CASE("Cache rejects non-power-of-two set count", "[cache][validation]") {
    REQUIRE_THROWS_AS(
        Cache(48, 1, 8, createFIFOPolicy()),
        std::invalid_argument
    );
}

TEST_CASE("Cache rejects overflowing dimensions", "[cache][validation]") {
    REQUIRE_THROWS_AS(
        Cache(
            std::numeric_limits<uint64_t>::max(),
            2,
            uint64_t{1} << 63,
            createFIFOPolicy()
        ),
        std::overflow_error
    );
}


// ==================================================
// 3. ADDRESS TRANSLATION
// ==================================================

TEST_CASE("Cache translates address components correctly", "[cache][address]") {
    Cache cache = createDefaultCache();

    const CacheAccessResult result =
        cache.access(4, MemoryOperation::READ);

    REQUIRE(result.address == 4);
    REQUIRE(result.tag == 0);
    REQUIRE(result.setIndex == 0);
    REQUIRE(result.blockOffset == 4);
    REQUIRE(result.way == 0);
}

TEST_CASE("Addresses in the same block produce a hit", "[cache][address]") {
    Cache cache = createDefaultCache();

    const auto first = cache.access(0, MemoryOperation::READ);
    const auto second = cache.access(4, MemoryOperation::READ);

    REQUIRE_FALSE(first.hit);
    REQUIRE(second.hit);

    REQUIRE(first.tag == second.tag);
    REQUIRE(first.setIndex == second.setIndex);
    REQUIRE(first.blockOffset == 0);
    REQUIRE(second.blockOffset == 4);
}

TEST_CASE("Cache maps addresses to correct sets", "[cache][address]") {
    Cache cache = createDefaultCache();

    const auto set0 = cache.access(0, MemoryOperation::READ);
    const auto set1 = cache.access(8, MemoryOperation::READ);
    const auto set2 = cache.access(16, MemoryOperation::READ);
    const auto set3 = cache.access(24, MemoryOperation::READ);

    REQUIRE(set0.setIndex == 0);
    REQUIRE(set1.setIndex == 1);
    REQUIRE(set2.setIndex == 2);
    REQUIRE(set3.setIndex == 3);

    REQUIRE_FALSE(set0.hit);
    REQUIRE_FALSE(set1.hit);
    REQUIRE_FALSE(set2.hit);
    REQUIRE_FALSE(set3.hit);
}

TEST_CASE("Different tags can occupy the same set", "[cache][address]") {
    Cache cache = createDefaultCache();

    const auto first = cache.access(0, MemoryOperation::READ);
    const auto second = cache.access(32, MemoryOperation::READ);

    REQUIRE(first.setIndex == second.setIndex);
    REQUIRE(first.tag != second.tag);

    REQUIRE_FALSE(first.hit);
    REQUIRE_FALSE(second.hit);

    REQUIRE(cache.getSets()[0].getLines()[0].isValid());
    REQUIRE(cache.getSets()[0].getLines()[1].isValid());
}


// ==================================================
// 4. CACHE HITS AND MISSES
// ==================================================

TEST_CASE("First access produces a miss", "[cache][access]") {
    Cache cache = createDefaultCache();

    const auto result = cache.access(0, MemoryOperation::READ);

    REQUIRE_FALSE(result.hit);
    REQUIRE_FALSE(result.eviction);
    REQUIRE_FALSE(result.dirtyEviction);
    REQUIRE(result.way == 0);
}

TEST_CASE("Repeated access produces a hit", "[cache][access]") {
    Cache cache = createDefaultCache();

    cache.access(0, MemoryOperation::READ);

    const auto result = cache.access(0, MemoryOperation::READ);

    REQUIRE(result.hit);
    REQUIRE_FALSE(result.eviction);
    REQUIRE_FALSE(result.dirtyEviction);
}

TEST_CASE("Cache does not create duplicate lines", "[cache][access]") {
    Cache cache = createDefaultCache();

    cache.access(0, MemoryOperation::READ);
    cache.access(0, MemoryOperation::READ);
    cache.access(4, MemoryOperation::READ);

    size_t validLines = 0;

    for (const CacheLine& line : cache.getSets()[0].getLines()) {
        if (line.isValid()) {
            ++validLines;
        }
    }

    REQUIRE(validLines == 1);
}

TEST_CASE("Different sets maintain independent contents", "[cache][access]") {
    Cache cache = createDefaultCache();

    cache.access(0, MemoryOperation::READ);
    cache.access(8, MemoryOperation::READ);

    REQUIRE(cache.access(0, MemoryOperation::READ).hit);
    REQUIRE(cache.access(8, MemoryOperation::READ).hit);
}


// ==================================================
// 5. READ OPERATIONS
// ==================================================

TEST_CASE("Read miss inserts a clean line", "[cache][read]") {
    Cache cache = createDefaultCache();

    const auto result = cache.access(0, MemoryOperation::READ);

    const CacheLine& line =
        cache.getSets()[result.setIndex].getLines()[result.way];

    REQUIRE_FALSE(result.hit);
    REQUIRE(line.isValid());
    REQUIRE_FALSE(line.isDirty());
}

TEST_CASE("Read hit preserves clean state", "[cache][read]") {
    Cache cache = createDefaultCache();

    cache.access(0, MemoryOperation::READ);

    const auto result = cache.access(0, MemoryOperation::READ);

    REQUIRE(result.hit);
    REQUIRE_FALSE(cache.getSets()[0].getLines()[0].isDirty());
}


// ==================================================
// 6. WRITE OPERATIONS
// ==================================================

TEST_CASE("Write miss inserts a dirty line", "[cache][write]") {
    Cache cache = createDefaultCache();

    const auto result = cache.access(0, MemoryOperation::WRITE);

    const CacheLine& line =
        cache.getSets()[result.setIndex].getLines()[result.way];

    REQUIRE_FALSE(result.hit);
    REQUIRE(line.isValid());
    REQUIRE(line.isDirty());
}

TEST_CASE("Write hit marks an existing line dirty", "[cache][write]") {
    Cache cache = createDefaultCache();

    cache.access(0, MemoryOperation::READ);

    const auto result = cache.access(0, MemoryOperation::WRITE);

    REQUIRE(result.hit);
    REQUIRE(cache.getSets()[0].getLines()[0].isDirty());
}

TEST_CASE("Read hit preserves an existing dirty flag", "[cache][write]") {
    Cache cache = createDefaultCache();

    cache.access(0, MemoryOperation::WRITE);
    cache.access(0, MemoryOperation::READ);

    REQUIRE(cache.getSets()[0].getLines()[0].isDirty());
}


// ==================================================
// 7. FIFO REPLACEMENT
// ==================================================

TEST_CASE("Cache integrates FIFO replacement",
          "[cache][replacement][fifo]") {

    Cache cache(
        32,
        4,
        8,
        createFIFOPolicy()
    );

    // Insert tags 0, 1, 2, and 3.
    cache.access(0, MemoryOperation::READ);
    cache.access(8, MemoryOperation::READ);
    cache.access(16, MemoryOperation::READ);
    cache.access(24, MemoryOperation::READ);

    // Insert tag 4, forcing FIFO eviction.
    const CacheAccessResult result =
        cache.access(32, MemoryOperation::READ);

    REQUIRE_FALSE(result.hit);
    REQUIRE(result.eviction);
    REQUIRE_FALSE(result.dirtyEviction);

    // Verify the actual contents of the cache.
    bool foundTag0 = false;
    bool foundTag1 = false;
    bool foundTag2 = false;
    bool foundTag3 = false;
    bool foundTag4 = false;

    for (const CacheLine& line :
         cache.getSets()[0].getLines()) {

        if (!line.isValid()) {
            continue;
        }

        switch (line.getTag()) {
            case 0: foundTag0 = true; break;
            case 1: foundTag1 = true; break;
            case 2: foundTag2 = true; break;
            case 3: foundTag3 = true; break;
            case 4: foundTag4 = true; break;
        }
    }

    REQUIRE_FALSE(foundTag0);
    REQUIRE(foundTag1);
    REQUIRE(foundTag2);
    REQUIRE(foundTag3);
    REQUIRE(foundTag4);
}

// ==================================================
// 8. LRU REPLACEMENT
// ==================================================

TEST_CASE("Cache integrates LRU replacement",
          "[cache][replacement][lru]") {

    Cache cache(
        32,
        4,
        8,
        createLRUPolicy()
    );

    // Insert tags 0, 1, 2, and 3.
    cache.access(0, MemoryOperation::READ);
    cache.access(8, MemoryOperation::READ);
    cache.access(16, MemoryOperation::READ);
    cache.access(24, MemoryOperation::READ);

    // Make tag 0 the most recently used.
    cache.access(0, MemoryOperation::READ);

    // Insert tag 4, forcing LRU eviction.
    const CacheAccessResult result =
        cache.access(32, MemoryOperation::READ);

    REQUIRE_FALSE(result.hit);
    REQUIRE(result.eviction);
    REQUIRE_FALSE(result.dirtyEviction);

    // Verify the actual contents of the cache.
    bool foundTag0 = false;
    bool foundTag1 = false;
    bool foundTag2 = false;
    bool foundTag3 = false;
    bool foundTag4 = false;

    for (const CacheLine& line :
         cache.getSets()[0].getLines()) {

        if (!line.isValid()) {
            continue;
        }

        switch (line.getTag()) {
            case 0: foundTag0 = true; break;
            case 1: foundTag1 = true; break;
            case 2: foundTag2 = true; break;
            case 3: foundTag3 = true; break;
            case 4: foundTag4 = true; break;
        }
    }

    REQUIRE(foundTag0);
    REQUIRE_FALSE(foundTag1);
    REQUIRE(foundTag2);
    REQUIRE(foundTag3);
    REQUIRE(foundTag4);
}

// ==================================================
// 9. RANDOM REPLACEMENT
// ==================================================

TEST_CASE("Cache integrates Random replacement policy", "[cache][replacement][random]") {
    Cache cache(32, 4, 8, createRandomPolicy());

    cache.access(0, MemoryOperation::READ);
    cache.access(8, MemoryOperation::READ);
    cache.access(16, MemoryOperation::READ);
    cache.access(24, MemoryOperation::READ);

    const auto result = cache.access(32, MemoryOperation::READ);

    REQUIRE_FALSE(result.hit);
    REQUIRE(result.eviction);
    REQUIRE(result.setIndex == 0);
    REQUIRE(result.way < 4);
    REQUIRE(result.tag == 4);

    REQUIRE(
        cache.getSets()[0].getLines()[result.way].getTag() == 4
    );
}


// ==================================================
// 10. DIRTY EVICTION
// ==================================================

TEST_CASE("Cache reports dirty FIFO eviction",
          "[cache]") {

    Cache cache(
        32,
        4,
        8,
        createFIFOPolicy()
    );

    // Insert the first block as a dirty line.
    cache.access(0, MemoryOperation::WRITE);

    cache.access(8, MemoryOperation::READ);
    cache.access(16, MemoryOperation::READ);
    cache.access(24, MemoryOperation::READ);

    const CacheAccessResult result =
        cache.access(32, MemoryOperation::READ);

    REQUIRE(result.hit == false);
    REQUIRE(result.eviction == true);
    REQUIRE(result.dirtyEviction == true);
}

TEST_CASE("Cache reports clean eviction", "[cache][eviction]") {
    Cache cache(16, 2, 8, createFIFOPolicy());

    cache.access(0, MemoryOperation::READ);
    cache.access(16, MemoryOperation::READ);

    const auto result = cache.access(32, MemoryOperation::READ);

    REQUIRE(result.eviction);
    REQUIRE_FALSE(result.dirtyEviction);
}


// ==================================================
// 11. CACHE RESET
// ==================================================

TEST_CASE("Cache reset invalidates every line", "[cache][reset]") {
    Cache cache = createDefaultCache();

    cache.access(0, MemoryOperation::WRITE);
    cache.access(8, MemoryOperation::READ);
    cache.access(16, MemoryOperation::WRITE);
    cache.access(24, MemoryOperation::READ);

    cache.reset();

    REQUIRE(cache.getSets().size() == 4);

    for (const CacheSet& set : cache.getSets()) {
        for (const CacheLine& line : set.getLines()) {
            REQUIRE_FALSE(line.isValid());
            REQUIRE_FALSE(line.isDirty());

            REQUIRE(line.getTag() == 0);
            REQUIRE(line.getLastAccessTime() == 0);
            REQUIRE(line.getInsertionTime() == 0);
        }
    }
}

TEST_CASE("Cache reset makes old contents miss", "[cache][reset]") {
    Cache cache = createDefaultCache();

    cache.access(0, MemoryOperation::READ);
    cache.reset();

    const auto result = cache.access(0, MemoryOperation::READ);

    REQUIRE_FALSE(result.hit);
    REQUIRE_FALSE(result.eviction);
    REQUIRE(result.way == 0);
}

TEST_CASE(
    "Cache reset restarts timestamps",
    "[cache]"
) {
    auto policy = std::make_shared<LRUPolicy>();

    Cache cache(32, 2, 8, policy);

    cache.access(0, MemoryOperation::READ);
    cache.access(0, MemoryOperation::READ);

    REQUIRE(
        cache.getSets()[0].getLines()[0].getLastAccessTime() == 2
    );

    cache.reset();

    // Every line should have returned to its initial state.
    for (const CacheLine& line : cache.getSets()[0].getLines()) {
        REQUIRE_FALSE(line.isValid());
        REQUIRE(line.getLastAccessTime() == 0);
        REQUIRE(line.getInsertionTime() == 0);
    }

    // First post-reset access should have timestamp 1.
    cache.access(0, MemoryOperation::READ);

    REQUIRE(
        cache.getSets()[0].getLines()[0].getLastAccessTime() == 1
    );

    // Second access should update the timestamp to 2.
    cache.access(0, MemoryOperation::READ);

    REQUIRE(
        cache.getSets()[0].getLines()[0].getLastAccessTime() == 2
    );
}

TEST_CASE("Cache accepts writes after reset", "[cache][reset]") {
    Cache cache = createDefaultCache();

    cache.access(0, MemoryOperation::WRITE);
    cache.reset();

    const auto result = cache.access(0, MemoryOperation::WRITE);

    REQUIRE_FALSE(result.hit);
    REQUIRE_FALSE(result.eviction);
    REQUIRE(cache.getSets()[0].getLines()[0].isDirty());
}

TEST_CASE("Cache reset preserves configuration", "[cache][reset]") {
    Cache cache = createDefaultCache();

    cache.access(0, MemoryOperation::READ);
    cache.reset();

    REQUIRE(cache.getSets().size() == 4);
    REQUIRE(cache.getAddressMapper().getCacheSize() == 64);
    REQUIRE(cache.getAddressMapper().getAssociativity() == 2);
    REQUIRE(cache.getAddressMapper().getBlockSize() == 8);
}

