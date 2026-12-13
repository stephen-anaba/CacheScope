
#include "simulation_manager.h"

#include <stdexcept>

void SimulationManager::configure(
    uint64_t cacheSize,
    uint64_t associativity,
    uint64_t blockSize,
    const std::string& policy
) {
    // Construct first so an invalid configuration
    // does not destroy the existing cache.
    auto newCache =
        configurationController_.configureCache(
            cacheSize,
            associativity,
            blockSize,
            policy
        );

    cache_ = std::move(newCache);

    metricsManager_.reset(); // reset() is a placeholder, not a completed operation. Don't pass
} // zero configuraion values to the cache factory.

CacheAccessResult SimulationManager::submitAddress(
    const std::string& hexAddress,
    MemoryOperation operation
) {
    if (!cache_) {
        throw std::logic_error(
            "Configure the cache before submitting addresses."
        );
    }

    uint64_t address =
        addressController_.parseAddress(hexAddress);

    CacheResolutionController controller(
        *cache_,
        metricsManager_
    );

    return controller.resolve(address, operation);
}

// Postcondition: recreates the cache & resets its metrics using the original configuration
void SimulationManager::reset() {
    if (!cache_) {
        throw std::logic_error("Cache is not configured.");
    }

    configure(
        configuration_.cacheSize,
        configuration_.associativity,
        configuration_.blockSize,
        configuration_.policy
    );
}

bool SimulationManager::isConfigured() const {
    return static_cast<bool>(cache_);
}

const Metrics& SimulationManager::getMetrics() const {
    return metricsManager_.getMetrics();
}

const Cache& SimulationManager::getCache() const {
    if (!cache_) {
        throw std::logic_error("Cache is not configured.");
    }

    return *cache_;
}

