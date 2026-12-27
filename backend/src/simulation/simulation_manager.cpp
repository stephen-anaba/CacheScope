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
    // Construct the new cache first.
    auto newCache =
        configurationController_.configureCache(
            cacheSize,
            associativity,
            blockSize,
            policy
        );

    // Construct a tracker using the new cache block size.
    // Both objects must be successfully constructed before
    // replacing the existing simulation state.
    auto newWorkingSetTracker =
        std::make_unique<WorkingSetTracker>(blockSize);

    // Commit the new configuration.
    cache_ = std::move(newCache);

    workingSetTracker_ =
        std::move(newWorkingSetTracker);

    configuration_ = {
        cacheSize,
        associativity,
        blockSize,
        policy
    };

    // Reset existing metrics for the new simulation.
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
    if (!cache_ || !workingSetTracker_) {
        throw std::logic_error(
            "Configure the cache before submitting addresses."
        );
    }

    // Parse the hexadecimal memory address.
    const uint64_t address =
        addressController_.parseAddress(hexAddress);

    // Resolve the cache access through the existing workflow.
    CacheResolutionController controller(
        *cache_,
        metricsManager_
    );

    CacheAccessResult result =
        controller.resolve(address, operation);

   // Working-set statistics are independent of cache behavior.
   // The tracker counts each first-time block reference once.
   // Actual cache hits and misses remain the responsibility
   // of MetricsManager. 
    workingSetTracker_->recordAccess(address);

    return result;
}

// Resets the simulation while preserving its configuration.
//  reset() directly resets the existing cache instead of
//  constructing another cache. This preserves the configured
//  replacement policy and avoids unnecessary allocation.
void SimulationManager::reset() {
    if (!cache_ || !workingSetTracker_) {
        throw std::logic_error(
            "Cannot reset an unconfigured cache."
        );
    }

    // Reset cache contents and replacement metadata.
    cache_->reset();

    // Reset cache-access metrics.
    metricsManager_.reset();

    // Reset unique and repeated memory-block tracking.
    workingSetTracker_->reset();
}

// Checks whether the cache has been configured.
bool SimulationManager::isConfigured() const {
    return static_cast<bool>(cache_);
}

// Returns simulation metrics.
const Metrics& SimulationManager::getMetrics() const {
    return metricsManager_.getMetrics();
}

size_t SimulationManager::getWorkingSetHashSetCapacity() const {

    if (!workingSetTracker_) {
        throw std::logic_error(
            "Working-set tracker is not configured."
        );
    }

    return workingSetTracker_->getHashSetCapacity();
}


double SimulationManager::getWorkingSetHashSetLoadFactor() const {

    if (!workingSetTracker_) {
        throw std::logic_error(
            "Working-set tracker is not configured."
        );
    }
    return workingSetTracker_->getHashSetLoadFactor();
}


size_t SimulationManager::getWorkingSetMaximumProbeDistance() const {

    if (!workingSetTracker_) {
        throw std::logic_error(
            "Working-set tracker is not configured."
        );
    }
    return workingSetTracker_->getMaximumProbeDistance();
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

// The statistics accessor
const WorkingSetStatistics&
SimulationManager::getWorkingSetStatistics() const {

    if (!workingSetTracker_) {
        throw std::logic_error(
            "Working-set tracker is not configured."
        );
    }

    return workingSetTracker_->getStatistics();
}
