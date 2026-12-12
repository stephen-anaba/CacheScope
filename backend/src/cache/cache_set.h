// cache_set.h
// Responsibilities:
// 1. Own cache lines.
// 2. Search for matching tags.
// 3. Find invalid lines.
// 4. Select eviction victims.
// 5. Insert cache blocks.


#pragma once

#include "cache_line.h"
#include "replacement_policy.h"

#include <cstdint>
#include <memory>
#include <vector>

struct CacheSetResult {
    bool hit;
    bool eviction;
    size_t way;
    uint64_t evictedTag;
    bool evictedDirty;
};

class CacheSet {
private:
    std::vector<CacheLine> lines_;
    std::shared_ptr<ReplacementPolicy> policy_;

public:
    CacheSet(
        size_t associativity,
        std::shared_ptr<ReplacementPolicy> policy
    );

    CacheSetResult access(
        uint64_t tag,
        uint64_t timestamp,
        bool isWrite
    );

    const std::vector<CacheLine>& getLines() const;
};
