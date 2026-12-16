

#include "configuration_controller.h"

#include "../cache/lru_policy.h"
#include "../cache/fifo_policy.h"
#include "../cache/random_policy.h"

#include <stdexcept>

// Creates the requested replacement policy.
//
// Each supported policy is constructed independently and
// returned through the common ReplacementPolicy interface.
std::shared_ptr<ReplacementPolicy>
ConfigurationController::createPolicy(
    const std::string& policyName
) const {

    // Least Recently Used replacement.
    if (policyName == "LRU") {
        return std::make_shared<LRUPolicy>();
    }

    // First In First Out replacement.
    if (policyName == "FIFO") {
        return std::make_shared<FIFOPolicy>();
    }

    // Random replacement.
    if (policyName == "RANDOM") {
        return std::make_shared<RandomPolicy>();
    }

    // Reject unsupported replacement strategies.
    throw std::invalid_argument(
        "Unsupported replacement policy: " + policyName
    );
}

// Constructs a cache using the requested configuration.
std::unique_ptr<Cache>
ConfigurationController::configureCache(
    uint64_t cacheSize,
    uint64_t associativity,
    uint64_t blockSize,
    const std::string& policyName
) const {

    // Create the replacement policy first.
    auto policy = createPolicy(policyName);

    // Transfer shared policy ownership to the cache.
    // Cache sets share this policy instance.
    return std::make_unique<Cache>(
        cacheSize,
        associativity,
        blockSize,
        policy
    );
}

