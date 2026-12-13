// replacement_policy.h
//  This is the abstraction that protects Cache from changes in replacement algorithms.

#pragma once

#include "cache_line.h"

#include <cstddef>
#include <cstdint>
#include <vector>

// Abstract interface for cache replacement algorithms.
//
// Each policy receives the cache lines belonging to one set.
// The current LRU and FIFO implementations are stateless because
// replacement metadata is maintained inside CacheLine.

class ReplacementPolicy {
public:
    virtual ~ReplacementPolicy() = default;
    // Selects the index of the cache line to evict.

    virtual size_t selectVictim(
        const std::vector<CacheLine>& lines
    ) const = 0;

    // Updates replacement metadata when an existing line is accessed.

    virtual void onAccess(
        CacheLine& line,
        uint64_t timestamp
    ) const = 0;

    // Optional hook called when a cache line is inserted.
    // Existing LRU/FIFO implementations can use the default behavior
    // because CacheLine::insert already records insertion metadata.
    virtual void onInsert(
        CacheLine& line,
        uint64_t timestamp
    ) const {
        (void)line;
        (void)timestamp;
    }

    // Returns the human-readable replacement algorithm name.
    virtual const char* name() const = 0;
};


