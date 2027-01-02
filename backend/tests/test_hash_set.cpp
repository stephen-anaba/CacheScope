// backend/tests/test_hash_set.cpp

#include "data_structures/hash_set.h"
#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <functional>
#include <sstream>
#include <string>

#include <cstdint>
#include <limits>
#include <random>
#include <unordered_set>
#include <vector>

// anonimous namespace
namespace {

constexpr uint64_t MAX_KEY = std::numeric_limits<uint64_t>::max();

// Mirrors the production SplitMix64 hash algorithm.
// Used to independently verify expected bucket positions.
uint64_t referenceHash(uint64_t key) {

    uint64_t hash =
        key + 0x9E3779B97F4A7C15ULL;

    hash = (hash ^ (hash >> 30)) *
           0xBF58476D1CE4E5B9ULL;

    hash = (hash ^ (hash >> 27)) *
           0x94D049BB133111EBULL;

    return hash ^ (hash >> 31);
}

// Calculates the expected initial bucket for a key.
size_t referenceHome(uint64_t key, size_t capacity) {

    return static_cast<size_t>(
        referenceHash(key) % capacity
    );
}

HashSet createPopulatedHashSet() {
  HashSet set;

  set.Add(10);
  set.Add(20);
  set.Add(30);

  return set;
}

void verifyProbeDistances(const HashSet& set) {

    std::ostringstream output;
    set.Display(output);

    std::istringstream input(output.str());

    std::string token;

    // Skip "HashSet Table:"
    input >> token;
    input >> token;

    const size_t capacity = set.GetCapacity();

    REQUIRE(capacity > 0);

    size_t index = 0;
    size_t occupiedCount = 0;
    size_t maximumProbeDistance = 0;

    while (input >> token) {

        // Stop when the statistics section begins.
        if (token == "Capacity:") {
            break;
        }

        if (token == "EMPTY" || token == "DELETED") {
            ++index;
            continue;
        }

        const size_t openParen = token.find('(');
        const size_t closeParen = token.find(')');

        REQUIRE(openParen != std::string::npos);
        REQUIRE(closeParen != std::string::npos);
        REQUIRE(closeParen > openParen);

        const uint64_t key = std::stoull(
            token.substr(0, openParen)
        );

        const size_t actualDistance =
            static_cast<size_t>(
                std::stoull(
                    token.substr(
                        openParen + 1,
                        closeParen - openParen - 1
                    )
                )
            );

        const size_t home = referenceHome(key, capacity);

        const size_t expectedDistance =
            index >= home
                ? index - home
                : capacity - home + index;

        CAPTURE(key, index, home, actualDistance,
                expectedDistance);

        REQUIRE(actualDistance == expectedDistance);

        maximumProbeDistance = std::max(
            maximumProbeDistance,
            actualDistance
        );

        ++occupiedCount;
        ++index;
    }

    REQUIRE(index == capacity);
    REQUIRE(occupiedCount == set.GetSize());

    REQUIRE(
        maximumProbeDistance == set.GetMaxProbeDistance()
    );
}

} // namespace

// ==================================================
// 1. INITIALIZATION
// ==================================================

TEST_CASE("HashSet initializes empty", "[hash_set][initialization]") {
  HashSet set;

  REQUIRE(set.IsEmpty());
  REQUIRE(set.GetSize() == 0);
  REQUIRE(set.GetTombstoneCount() == 0);
  REQUIRE(set.GetLoadFactor() == 0.0);
  REQUIRE(set.GetCapacity() > 0);
}

// ==================================================
// 2. INSERTION
// ==================================================

TEST_CASE("HashSet inserts a new key", "[hash_set][insertion]") {
  HashSet set;

  set.Add(100);

  REQUIRE(set.Contains(100));
  REQUIRE(set.GetSize() == 1);
  REQUIRE_FALSE(set.IsEmpty());
}

TEST_CASE("HashSet prevents duplicate insertion", "[hash_set][insertion]") {
  HashSet set;

  set.Add(100);
  set.Add(100);
  set.Add(100);

  REQUIRE(set.Contains(100));
  REQUIRE(set.GetSize() == 1);
}

TEST_CASE("HashSet supports multiple unique keys", "[hash_set][insertion]") {
  HashSet set;

  for (uint64_t key = 1; key <= 100; ++key) {
    set.Add(key);
  }

  REQUIRE(set.GetSize() == 100);

  for (uint64_t key = 1; key <= 100; ++key) {
    REQUIRE(set.Contains(key));
  }
}

// ==================================================
// 3. 64-BIT KEY SUPPORT
// ==================================================

TEST_CASE("HashSet supports UINT64_MAX", "[hash_set][uint64]") {
  HashSet set;

  set.Add(MAX_KEY);

  REQUIRE(set.Contains(MAX_KEY));
  REQUIRE(set.GetSize() == 1);
}

TEST_CASE("HashSet supports the complete uint64_t range",
          "[hash_set][uint64]") {
  HashSet set;

  const std::vector<uint64_t> keys = {
      0, 1, 255, 65535, 0xFFFFFFFFULL, MAX_KEY - 1, MAX_KEY};

  for (uint64_t key : keys) {
    REQUIRE(set.Add(key));
  }

  REQUIRE(set.GetSize() == keys.size());

  for (uint64_t key : keys) {
    REQUIRE(set.Contains(key));
  }

  // Duplicate insertion must not increase the size.
  REQUIRE_FALSE(set.Add(MAX_KEY));

  REQUIRE(set.GetSize() == keys.size());
}

TEST_CASE("HashSet supports zero as a valid key", "[hash_set][uint64]") {
  HashSet set;

  set.Add(0);

  REQUIRE(set.Contains(0));
  REQUIRE(set.GetSize() == 1);
}

// ==================================================
// 4. LOOKUP
// ==================================================

TEST_CASE("HashSet identifies existing keys", "[hash_set][lookup]") {
  HashSet set = createPopulatedHashSet();

  REQUIRE(set.Contains(10));
  REQUIRE(set.Contains(20));
  REQUIRE(set.Contains(30));
}

TEST_CASE("HashSet rejects nonexistent keys", "[hash_set][lookup]") {
  HashSet set = createPopulatedHashSet();

  REQUIRE_FALSE(set.Contains(40));
  REQUIRE_FALSE(set.Contains(999));
}

// ==================================================
// 5. DELETION
// ==================================================

TEST_CASE("HashSet removes an existing key", "[hash_set][deletion]") {
  HashSet set = createPopulatedHashSet();

  set.Remove(20);

  REQUIRE_FALSE(set.Contains(20));
  REQUIRE(set.Contains(10));
  REQUIRE(set.Contains(30));
  REQUIRE(set.GetSize() == 2);
}

TEST_CASE("HashSet handles deletion of a nonexistent key",
          "[hash_set][deletion]") {
  HashSet set = createPopulatedHashSet();

  set.Remove(999);

  REQUIRE(set.GetSize() == 3);
  REQUIRE(set.Contains(10));
  REQUIRE(set.Contains(20));
  REQUIRE(set.Contains(30));
}

TEST_CASE("HashSet supports duplicate insertion after deletion",
          "[hash_set][deletion][regression]") {
  HashSet set;

  set.Add(100);
  set.Remove(100);

  REQUIRE_FALSE(set.Contains(100));

  set.Add(100);

  REQUIRE(set.Contains(100));
  REQUIRE(set.GetSize() == 1);
}

TEST_CASE("HashSet supports repeated deletion and insertion",
          "[hash_set][deletion][regression]") {
  HashSet set;

  for (int i = 0; i < 100; ++i) {
    set.Add(42);
    REQUIRE(set.Contains(42));

    set.Remove(42);
    REQUIRE_FALSE(set.Contains(42));
  }

  set.Add(42);

  REQUIRE(set.Contains(42));
  REQUIRE(set.GetSize() == 1);
}

// ==================================================
// 6. TOMBSTONE MANAGEMENT
// ==================================================

TEST_CASE("HashSet records tombstones after deletion",
          "[hash_set][tombstone]") {
  HashSet set;

  set.Add(10);
  set.Add(20);
  set.Add(30);

  set.Remove(20);

  REQUIRE(set.GetSize() == 2);
  REQUIRE(set.GetTombstoneCount() > 0);
}

TEST_CASE("HashSet preserves lookups after deletion", "[hash_set][tombstone]") {
  HashSet set;

  for (uint64_t key = 1; key <= 50; ++key) {
    set.Add(key);
  }

  set.Remove(25);

  REQUIRE_FALSE(set.Contains(25));

  for (uint64_t key = 1; key <= 50; ++key) {
    if (key != 25) {
      REQUIRE(set.Contains(key));
    }
  }
}

TEST_CASE("HashSet rehashes tombstones before the next insertion",
          "[hash_set][tombstone][rehash]") {
  HashSet set;

  set.Add(10);
  set.Add(20);
  set.Add(30);

  set.Remove(20);

  REQUIRE(set.GetTombstoneCount() > 0);

  const uint64_t previousCapacity = set.GetCapacity();

  set.Add(40);

  REQUIRE(set.Contains(10));
  REQUIRE(set.Contains(30));
  REQUIRE(set.Contains(40));
  REQUIRE_FALSE(set.Contains(20));

  REQUIRE(set.GetSize() == 3);
  REQUIRE(set.GetTombstoneCount() == 0);

  // A tombstone cleanup should not require capacity growth.
  REQUIRE(set.GetCapacity() == previousCapacity);
}

// ==================================================
// 7. COLLISION AND PROBE BEHAVIOR
// ==================================================

TEST_CASE("HashSet preserves keys across large insertion sequences",
          "[hash_set][collision]") {
  HashSet set;

  constexpr uint64_t KEY_COUNT = 1000;

  for (uint64_t i = 0; i < KEY_COUNT; ++i) {
    set.Add(i * 64);
  }

  REQUIRE(set.GetSize() == KEY_COUNT);

  for (uint64_t i = 0; i < KEY_COUNT; ++i) {
    REQUIRE(set.Contains(i * 64));
  }

  REQUIRE(set.GetMaxProbeDistance() > 0);
}

TEST_CASE("HashSet maintains lookup chains after multiple deletions",
          "[hash_set][collision][tombstone]") {
  HashSet set;

  for (uint64_t i = 0; i < 200; ++i) {
    set.Add(i);
  }

  // Remove alternating keys.
  for (uint64_t i = 0; i < 200; i += 2) {
    set.Remove(i);
  }

  // All remaining keys must still be discoverable.
  for (uint64_t i = 1; i < 200; i += 2) {
    REQUIRE(set.Contains(i));
  }

  // Removed keys must not be reported.
  for (uint64_t i = 0; i < 200; i += 2) {
    REQUIRE_FALSE(set.Contains(i));
  }

  REQUIRE(set.GetSize() == 100);
}


// ==================================================
// 8. PROBE-DISTANCE INVARIANTS
// ==================================================

TEST_CASE(
    "HashSet maintains probe distances during displacement and wraparound",
    "[hash_set][probe][wraparound]"
) {
    HashSet set(8);

    std::vector<uint64_t> keys;

    // Find three distinct keys with the same home index.
    // Index 7 ensures that the probe sequence wraps around.
    for (uint64_t candidate = 0;
         keys.size() < 3;
         ++candidate) {

        const size_t home = referenceHome(candidate, 8);

        if (home == 7) {
            keys.push_back(candidate);
        }
    }

    for (uint64_t key : keys) {
        REQUIRE(set.Add(key));
    }

    REQUIRE(set.GetCapacity() == 8);
    REQUIRE(set.GetSize() == 3);

    REQUIRE(set.GetMaxProbeDistance() == 2);

    verifyProbeDistances(set);

    for (uint64_t key : keys) {
        REQUIRE(set.Contains(key));
    }
}


TEST_CASE(
    "HashSet recalculates probe distances after resizing",
    "[hash_set][probe][resizing]"
) {
    HashSet set(8);

    // The sixth insertion should trigger growth.
    for (uint64_t key = 0; key < 6; ++key) {
        REQUIRE(set.Add(key));
    }

    REQUIRE(set.GetCapacity() > 8);
    REQUIRE(set.GetSize() == 6);

    verifyProbeDistances(set);

    for (uint64_t key = 0; key < 6; ++key) {
        REQUIRE(set.Contains(key));
    }
}


TEST_CASE(
    "HashSet maintains probe distances after tombstone cleanup",
    "[hash_set][probe][tombstone][rehash]"
) {
    HashSet set(8);

    std::vector<uint64_t> keys;

    // Generate four keys with the same home index.
    for (uint64_t candidate = 0;
         keys.size() < 4;
         ++candidate) {

        if (referenceHome(candidate, 8) == 7) {
            keys.push_back(candidate);
        }
    }

    REQUIRE(set.Add(keys[0]));
    REQUIRE(set.Add(keys[1]));
    REQUIRE(set.Add(keys[2]));

    verifyProbeDistances(set);

    // Delete a displaced entry.
    REQUIRE(set.Remove(keys[1]));

    REQUIRE(set.GetTombstoneCount() == 1);

    // Remaining occupied entries must retain correct distances.
    verifyProbeDistances(set);

    // The next insertion triggers tombstone cleanup.
    REQUIRE(set.Add(keys[3]));

    REQUIRE(set.GetTombstoneCount() == 0);
    REQUIRE(set.GetSize() == 3);
    REQUIRE(set.GetCapacity() == 8);

    verifyProbeDistances(set);

    REQUIRE(set.Contains(keys[0]));
    REQUIRE_FALSE(set.Contains(keys[1]));
    REQUIRE(set.Contains(keys[2]));
    REQUIRE(set.Contains(keys[3]));
}


// ==================================================
// 8. DYNAMIC RESIZING
// ==================================================

TEST_CASE("HashSet increases capacity when necessary", "[hash_set][resizing]") {
  HashSet set;

  const uint64_t initialCapacity = set.GetCapacity();

  for (uint64_t i = 0; i < 1000; ++i) {
    set.Add(i);
  }

  REQUIRE(set.GetCapacity() > initialCapacity);
  REQUIRE(set.GetSize() == 1000);

  for (uint64_t i = 0; i < 1000; ++i) {
    REQUIRE(set.Contains(i));
  }
}

TEST_CASE("HashSet preserves elements through multiple resizes",
          "[hash_set][resizing]") {
  HashSet set;

  constexpr uint64_t KEY_COUNT = 10000;

  for (uint64_t i = 0; i < KEY_COUNT; ++i) {
    set.Add(i);
  }

  REQUIRE(set.GetSize() == KEY_COUNT);

  for (uint64_t i = 0; i < KEY_COUNT; ++i) {
    REQUIRE(set.Contains(i));
  }
}

// ==================================================
// 9. LOAD FACTOR AND STATISTICS
// ==================================================

TEST_CASE("HashSet calculates load factor correctly",
          "[hash_set][statistics]") {
  HashSet set;

  const double initialLoad = set.GetLoadFactor();

  REQUIRE(initialLoad == 0.0);

  set.Add(10);
  set.Add(20);

  const double expected = static_cast<double>(set.GetSize()) /
                          static_cast<double>(set.GetCapacity());

  REQUIRE(set.GetLoadFactor() == expected);
}

TEST_CASE("HashSet reports consistent capacity and size",
          "[hash_set][statistics]") {
  HashSet set;

  for (uint64_t i = 0; i < 100; ++i) {
    set.Add(i);
  }

  REQUIRE(set.GetCapacity() >= set.GetSize());
  REQUIRE(set.GetLoadFactor() > 0.0);
  REQUIRE(set.GetLoadFactor() <= 1.0);
}

// ==================================================
// 10. CLEAR AND REUSE
// ==================================================

TEST_CASE("HashSet clears all stored elements", "[hash_set][clear]") {
  HashSet set = createPopulatedHashSet();

  set.Clear();

  REQUIRE(set.IsEmpty());
  REQUIRE(set.GetSize() == 0);
  REQUIRE(set.GetTombstoneCount() == 0);
  REQUIRE(set.GetLoadFactor() == 0.0);
}

TEST_CASE("HashSet can be reused after Clear", "[hash_set][clear]") {
  HashSet set = createPopulatedHashSet();

  set.Clear();

  set.Add(999);

  REQUIRE(set.GetSize() == 1);
  REQUIRE(set.Contains(999));

  REQUIRE_FALSE(set.Contains(10));
  REQUIRE_FALSE(set.Contains(20));
  REQUIRE_FALSE(set.Contains(30));
}

TEST_CASE("HashSet supports clearing an already empty set",
          "[hash_set][clear]") {
  HashSet set;

  set.Clear();
  set.Clear();

  REQUIRE(set.IsEmpty());
  REQUIRE(set.GetSize() == 0);
}

// ==================================================
// 11. RANDOMIZED DIFFERENTIAL TESTING
// ==================================================
// Deterministic testing
TEST_CASE("HashSet matches std::unordered_set under randomized operations",
          "[hash_set][randomized][differential]") {
  constexpr uint64_t OPERATION_COUNT = 20000;

  const std::vector<uint64_t> SPECIAL_KEYS = {
      0, 1, 2, 7, 8, 255, 65535, 0xFFFFFFFFULL, MAX_KEY - 1, MAX_KEY};

  // Fixed seeds guarantee reproducible test failures.
  const std::vector<uint64_t> SEEDS = {42, 12345, 987654321, 0xDEADBEEF};

  for (uint64_t seed : SEEDS) {

    HashSet actual;
    std::unordered_set<uint64_t> expected;

    std::mt19937_64 generator(seed);

    std::uniform_int_distribution<int> operationDistribution(0, 2);

    std::uniform_int_distribution<int> specialDistribution(
        0, static_cast<int>(SPECIAL_KEYS.size() - 1));

    std::uniform_int_distribution<int> keyTypeDistribution(0, 4);

    for (uint64_t i = 0; i < OPERATION_COUNT; ++i) {

      uint64_t key;

      const int keyType = keyTypeDistribution(generator);

      if (keyType == 0) {
        key = SPECIAL_KEYS[specialDistribution(generator)];
      } else {
        key = generator();
      }

      const int operation = operationDistribution(generator);

      CAPTURE(seed, i, key, operation);

      if (operation == 0) {

        // INSERTION
        const bool actualResult = actual.Add(key);

        const bool expectedResult = expected.insert(key).second;

        REQUIRE(actualResult == expectedResult);

      } else if (operation == 1) {

        // DELETION
        const bool actualResult = actual.Remove(key);

        const bool expectedResult = expected.erase(key) != 0;

        REQUIRE(actualResult == expectedResult);

      } else {

        // LOOKUP
        const bool actualResult = actual.Contains(key);

        const bool expectedResult = expected.find(key) != expected.end();

        REQUIRE(actualResult == expectedResult);
      }

      // Verify structural statistics after every operation.
      REQUIRE(actual.GetSize() == expected.size());

      REQUIRE(actual.IsEmpty() == expected.empty());

      REQUIRE(actual.GetLoadFactor() <= 0.70);

      // Periodically verify all reference-set elements.
      if (i % 257 == 0) {

        for (uint64_t existingKey : expected) {
          REQUIRE(actual.Contains(existingKey));
        }
      }
    }

    // Final verification.
    REQUIRE(actual.GetSize() == expected.size());

    for (uint64_t existingKey : expected) {
      REQUIRE(actual.Contains(existingKey));
    }

    // Verify special keys against the reference implementation.
    for (uint64_t specialKey : SPECIAL_KEYS) {

      REQUIRE(actual.Contains(specialKey) ==
              (expected.find(specialKey) != expected.end()));
    }
  }
}
