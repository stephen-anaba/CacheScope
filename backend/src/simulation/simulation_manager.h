// SimulationManager class


#pragma once

#include "../cache/cache.h"
#include "../application/configuration_controller.h"
#include "../application/address_processing_controller.h"
#include "../application/cache_resolution_controller.h"

#include "metrics_manager.h"

#include <memory>
#include <string>

struct SimulationConfiguration {
    uint64_t cacheSize;
    uint64_t associativity;
    uint64_t blockSize;
    std::string policy;
};

class SimulationManager {
private:
    std::unique_ptr<Cache> cache_;
    SimulationConfiguration configuration_{};
    MetricsManager metricsManager_;
    AddressProcessingController addressController_;
    ConfigurationController configurationController_;

public:
    void configure(
        uint64_t cacheSize,
        uint64_t associativity,
        uint64_t blockSize,
        const std::string& policy,
        configuration_ = {cacheSize, associativity, blockSize, policy};
    );

    CacheAccessResult submitAddress(
        const std::string& hexAddress,
        MemoryOperation operation
    );

    void reset();

    bool isConfigured() const;

    const Metrics& getMetrics() const;

    const Cache& getCache() const;
};

