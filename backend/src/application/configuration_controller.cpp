
#include "configuration_controller.h"

#include "../cache/lru_policy.h"
#include "../cache/fifo_policy.h"

#include <stdexcept>

std::shared_ptr<ReplacementPolicy>
ConfigurationController::createPolicy(
    const std::string& policyName
) const {
    if (policyName == "LRU") {
        return std::make_shared<LRUPolicy>();
    }

    if (policyName == "FIFO") {
        return std::make_shared<FIFOPolicy>();
    }

    throw std::invalid_argument(
        "Unsupported replacement policy: " + policyName
    );
}

std::unique_ptr<Cache>
ConfigurationController::configureCache(
    uint64_t cacheSize,
    uint64_t associativity,
    uint64_t blockSize,
    const std::string& policyName
) const {
    auto policy = createPolicy(policyName);

    return std::make_unique<Cache>(
        cacheSize,
        associativity,
        blockSize,
        policy
    );
}

