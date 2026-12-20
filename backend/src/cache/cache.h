// cache.h

#pragma once

#include "address_mapper.h"
#include "cache_set.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

// Defines the type of memory operation being performed.
enum class MemoryOperation {
    READ,
    WRITE
};

// Describes the result of one cache access.
struct CacheAccessResult {
    bool hit;
    bool eviction;
    bool dirtyEviction;

    uint64_t address;
    uint64_t tag;
    uint64_t setIndex;
    uint64_t blockOffset;

    size_t way;
    // uint64_t evictedTag;
};

class Cache {
private:
    // Cache configuration, expressed in bytes and cache lines.
    uint64_t cacheSize_;
    uint64_t associativity_;
    uint64_t blockSize_;

    // Logical timestamp used to track cache accesses.
    uint64_t timestamp_;

    // Responsible for translating memory addresses.
    AddressMapper addressMapper_;

    // Cache owns all its sets.
    std::vector<CacheSet> sets_;

    // Shared policy object.
    // This is safe for the current stateless LRU/FIFO implementations.
    std::shared_ptr<ReplacementPolicy> policy_;

public:
    // Constructs and initializes a cache.
    Cache(
        uint64_t cacheSize,
        uint64_t associativity,
        uint64_t blockSize,
        std::shared_ptr<ReplacementPolicy> policy
    );

    // Processes a memory access and returns its result.
    CacheAccessResult access(
        uint64_t address,
        MemoryOperation operation
    );

    // Returns read-only access to all cache sets.
    const std::vector<CacheSet>& getSets() const;

    // Returns the address mapper.
    const AddressMapper& getAddressMapper() const;

    // Returns the active replacement policy.
    const ReplacementPolicy& getReplacementPolicy() const;

    // Resets all cache lines and the logical access timestamp.
    void reset();
};

