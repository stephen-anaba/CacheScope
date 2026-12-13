// This controller implements OC-1: Configure Cache.
// It creates the cache using the selected replacement policy.


#pragma once

#include "../cache/cache.h"

#include <memory>
#include <string>

class ConfigurationController {
public:
    std::shared_ptr<ReplacementPolicy> createPolicy(
        const std::string& policyName
    ) const;

    std::unique_ptr<Cache> configureCache(
        uint64_t cacheSize,
        uint64_t associativity,
        uint64_t blockSize,
        const std::string& policyName
    ) const;
};

