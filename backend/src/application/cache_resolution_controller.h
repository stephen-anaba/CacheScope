// This controller coordinates cache access and metrics updates.
// This implements the core behavior of OC-2 contract:
// Receive a validated address.
// Execute cache access.
// Determine hit or miss.
// Update cache state.
// Record metrics.]

#pragma once

#include "../cache/cache.h"
#include "../simulation/metrics_manager.h"

class CacheResolutionController {
private:
    Cache& cache_;
    MetricsManager& metricsManager_;

public:
    CacheResolutionController(
        Cache& cache,
        MetricsManager& metricsManager
    );

    CacheAccessResult resolve(
        uint64_t address,
        MemoryOperation operation
    );
};

