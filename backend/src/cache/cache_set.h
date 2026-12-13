// cache_set.h
// Responsibilities:
// 1. Own cache lines.
// 2. Search for matching tags.
// 3. Find invalid lines.
// 4. Select eviction victims.
// 5. Insert cache blocks.
//  Bounds checking for victim selection.
// An insertion notification.
// A reset operation.
// Explicit handling of invalid configurations.


#pragma once

#include "cache_line.h"
#include "replacement_policy.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

// Contains the result of accessing one cache set.
struct CacheSetResult {
    bool hit;
    bool eviction;
    size_t way;
    uint64_t evictedTag;
    bool evictedDirty;
};

class CacheSet {
private:
    // Cache lines belonging to this set.
    std::vector<CacheLine> lines_;

    // Replacement algorithm used by this set.
    std::shared_ptr<ReplacementPolicy> policy_;

public:
    // Creates a cache set with the specified associativity.
    CacheSet(
        size_t associativity,
        std::shared_ptr<ReplacementPolicy> policy
    );

    // Searches for a tag and inserts or replaces a cache line.
    CacheSetResult access(
        uint64_t tag,
        uint64_t timestamp,
        bool isWrite
    );

    // Returns read-only access to the cache lines.
    const std::vector<CacheLine>& getLines() const;

    // Restores all lines to their default invalid state.
    void reset();
};

