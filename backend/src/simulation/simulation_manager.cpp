/*
This implementation assumes ConfigurationController::configureCache() returns std::unique_ptr<Cache> and that MetricsManager::reset() is implemented.
*/

#include "simulation_manager.h"

#include <stdexcept>
#include <sstream>
#include <utility>
#include <vector>

// Configures a new cache.
void SimulationManager::configure(
    uint64_t cacheSize,
    uint64_t associativity,
    uint64_t blockSize,
    const std::string& policy
) {
    // Construct the new cache before replacing the existing one.
    // This preserves the previous cache if configuration fails.
    auto newCache =
        configurationController_.configureCache(
            cacheSize,
            associativity,
            blockSize,
            policy
        );

    // Replace the active cache.
    cache_ = std::move(newCache);

    // Save the configuration for future resets.
    configuration_ = {
        cacheSize,
        associativity,
        blockSize,
        policy
    };

    // A newly configured cache starts with fresh metrics.
    metricsManager_.reset();
}

std::vector<CacheAccessResult> SimulationManager::executeTrace(
     const std::vector<MemoryTraceEntry>& entries
 ) {
     // Ensure the cache has been configured.
     if (!cache_) {
         throw std::logic_error(
             "Configure the cache before executing a trace."
         );
     }
 
     std::vector<CacheAccessResult> results;
 
     // Reserve space for all expected access results.
     results.reserve(entries.size());
 
     // Process each trace entry in its original order.
     for (const MemoryTraceEntry& entry : entries) {
 
         // Convert the numerical address to hexadecimal text.
         // submitAddress() remains the single entry point for accesses.
         std::ostringstream addressStream;
 
         addressStream << "0x"
                       << std::hex
                       << entry.address;
 
         // Resolve the memory access through the normal workflow.
         CacheAccessResult result = submitAddress(
             addressStream.str(),
             entry.operation
         );
 
         results.push_back(result);
     } 
     return results;
 } // end of executeTrace()

// Processes one memory address.
CacheAccessResult SimulationManager::submitAddress(
    const std::string& hexAddress,
    MemoryOperation operation
) {
    if (!cache_) {
        throw std::logic_error(
            "Configure the cache before submitting addresses."
        );
    }

    // Parse the hexadecimal address.
    const uint64_t address =
        addressController_.parseAddress(hexAddress);

    // Delegate cache resolution and metric recording.
    CacheResolutionController controller(
        *cache_,
        metricsManager_
    );

    return controller.resolve(address, operation);
}

// Resets the simulation while preserving its configuration.
//  reset() directly resets the existing cache instead of
//  constructing another cache. This preserves the configured
//  replacement policy and avoids unnecessary allocation.
void SimulationManager::reset() {
    if (!cache_) {
        throw std::logic_error(
            "Cannot reset an unconfigured cache."
        );
    }

    // Reset cache lines and logical timestamp.
    cache_->reset();

    // Reset all simulation metrics.
    metricsManager_.reset();
}

// Checks whether the cache has been configured.
bool SimulationManager::isConfigured() const {
    return static_cast<bool>(cache_);
}

// Returns simulation metrics.
const Metrics& SimulationManager::getMetrics() const {
    return metricsManager_.getMetrics();
}

// Returns the active cache.
const Cache& SimulationManager::getCache() const {
    if (!cache_) {
        throw std::logic_error(
            "Cache is not configured."
        );
    }

    return *cache_;
}

// Returns the saved configuration.
const SimulationConfiguration&
SimulationManager::getConfiguration() const {
    if (!isConfigured()) {
        throw std::logic_error(
            "Cache is not configured."
        );
    }

    return configuration_;
}

