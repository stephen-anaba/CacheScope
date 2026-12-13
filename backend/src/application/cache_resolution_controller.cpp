
#include "cache_resolution_controller.h"

CacheResolutionController::CacheResolutionController(
    Cache& cache,
    MetricsManager& metricsManager
)
    : cache_(cache),
      metricsManager_(metricsManager) {}

CacheAccessResult CacheResolutionController::resolve(
    uint64_t address,
    MemoryOperation operation
) {
    CacheAccessResult result =
        cache_.access(address, operation);

    metricsManager_.recordAccess(result);

    return result;
}

