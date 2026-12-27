
#pragma once

#include "../cache/cache.h"
#include "../application/configuration_controller.h"
#include "../application/address_processing_controller.h"
#include "../application/cache_resolution_controller.h"
#include "working_set_tracker.h"

#include "metrics_manager.h"
#include "../utils/trace_parser.h"
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

// Stores the configuration used to initialize the cache.
struct SimulationConfiguration {
    uint64_t cacheSize = 0;
    uint64_t associativity = 0;
    uint64_t blockSize = 0;
    std::string policy;
};

class SimulationManager {
private:
    // Owns the active cache instance.
    std::unique_ptr<Cache> cache_;

    // Preserves the configuration for subsequent resets.
    SimulationConfiguration configuration_{};

    // Tracks simulation metrics.
    MetricsManager metricsManager_;

    // Tracks unique and repeated memory-block accesses.
    // `std::unique_ptr` is used cos the tracker can't be 
    // constructed meaningfully until the cache block size is known.
    std::unique_ptr<WorkingSetTracker> workingSetTracker_;

    // Handles memory address parsing.
    AddressProcessingController addressController_;

    // Creates caches and replacement policies.
    ConfigurationController configurationController_;

public:
    SimulationManager() = default;

    // Provides read-only access to working-set statistics.
    const WorkingSetStatistics& getWorkingSetStatistics() const;

    // Provides working-set HashSet diagnostics.
    size_t getWorkingSetHashSetCapacity() const;

    double getWorkingSetHashSetLoadFactor() const;

    size_t getWorkingSetMaximumProbeDistance() const; 

    // Executes a sequence of parsed memory accesses.
    std::vector<CacheAccessResult> executeTrace(
        const std::vector<MemoryTraceEntry>& entries
    );

    // Configures the cache and stores its configuration.
    void configure(
        uint64_t cacheSize,
        uint64_t associativity,
        uint64_t blockSize,
        const std::string& policy
    );

    // Processes one memory access.
    CacheAccessResult submitAddress(
        const std::string& hexAddress,
        MemoryOperation operation
    );

    // Resets cache contents and metrics.
    void reset();

    // Indicates whether a cache has been configured.
    bool isConfigured() const;

    // Provides read-only access to simulation metrics.
    const Metrics& getMetrics() const;

    // Provides read-only access to the active cache.
    const Cache& getCache() const;

    // Provides access to the active configuration.
    const SimulationConfiguration& getConfiguration() const;
};

