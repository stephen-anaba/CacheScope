// cache.h

#pragma once

#include "address_mapper.h"
#include "cache_set.h"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

enum class MemoryOperation {
    READ,
    WRITE
};

struct CacheAccessResult {
    bool hit;
    bool eviction;
    bool dirtyEviction;

    uint64_t address;
    uint64_t tag;
    uint64_t setIndex;
    uint64_t blockOffset;

    size_t way;
};

class Cache {
private:
    uint64_t cacheSize_;
    uint64_t associativity_;
    uint64_t blockSize_;

    uint64_t timestamp_;

    AddressMapper addressMapper_;

    std::vector<CacheSet> sets_;

    std::shared_ptr<ReplacementPolicy> policy_;

public:
    Cache(
        uint64_t cacheSize,
        uint64_t associativity,
        uint64_t blockSize,
        std::shared_ptr<ReplacementPolicy> policy
    );

    CacheAccessResult access(
        uint64_t address,
        MemoryOperation operation
    );

    const std::vector<CacheSet>& getSets() const;

    const AddressMapper& getAddressMapper() const;

    const ReplacementPolicy& getReplacementPolicy() const;
};

