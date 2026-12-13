/*
This implementation assumes ConfigurationController::configureCache() returns std::unique_ptr<Cache> and that MetricsManager::reset() is implemented.
*/
#include "simulation_manager.h"

#include "metrics_manager.h"
#include "../application/cache_resolution_controller.h"

#include <stdexcept>
#include <utility>

void SimulationManager::configure(
    uint64_t cacheSize,
    uint64_t associativity,
    uint64_t blockSize,
    const std::string& policy
) {
    // Construct the new cache before modifying the current one.
    // If validation or construction fails, the existing cache survives.
    auto newCache =
        configurationController_.configureCache(
            cacheSize,
            associativity,
            blockSize,
            policy
        );

    // Reject an unsuccessful configuration result.
    if (!newCache) {
        throw std::runtime_error(
            "Cache configuration failed."
        );
    }

    // Replace the previous cache only after successful construction.
    cache_ = std::move(newCache);

    // Save the successfully applied configuration.
    // This is essential for restoring the simulation later.
    configuration_ = {
        cacheSize,
        associativity,
        blockSize,
        policy
    };

    // Clear statistics belonging to the previous simulation.
    metricsManager_.reset();
}

CacheAccessResult SimulationManager::submitAddress(
    const std::string& hexAddress,
    MemoryOperation operation
) {
    // A cache must be configured before processing memory accesses.
    if (!cache_) {
        throw std::logic_error(
            "Configure the cache before submitting addresses."
        );
    }

    // Parse and validate the hexadecimal memory address.
    const uint64_t address =
        addressController_.parseAddress(hexAddress);

    // Delegate cache resolution to the dedicated controller.
    // The controller is responsible for cache hits, misses,
    // evictions, and synchronous metrics updates.
    CacheResolutionController controller(
        *cache_,
        metricsManager_
    );

    return controller.resolve(address, operation);
}

void SimulationManager::reset() {
    // Reset is not valid before initial configuration.
    if (!cache_) {
        throw std::logic_error(
            "Cache is not configured."
        );
    }

    // Recreate the cache using the last successfully applied
    // configuration. This restores all cache lines to invalid.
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
        throw std::logic_error(
            "Cache is not configured."
        );
    }

    return *cache_;
}

const SimulationConfiguration&
SimulationManager::getConfiguration() const {
    return configuration_;
}


