
#include "metrics_manager.h"

void MetricsManager::recordAccess(
    const CacheAccessResult& result
) {
    ++metrics_.totalAccesses;

    if (result.hit) {
        ++metrics_.hits;
    } else {
        ++metrics_.misses;
    }

    if (result.eviction) {
        ++metrics_.evictions;
    }

    if (result.dirtyEviction) {
        ++metrics_.dirtyEvictions;
    }

    if (metrics_.totalAccesses > 0) {
        metrics_.hitRate =
            static_cast<double>(metrics_.hits) /
            metrics_.totalAccesses;

        metrics_.missRate =
            static_cast<double>(metrics_.misses) /
            metrics_.totalAccesses;
    }
}

void MetricsManager::reset() {
    metrics_ = Metrics{};
}

const Metrics& MetricsManager::getMetrics() const {
    return metrics_;
}

