// MetricsManager is the Information Expert for performance statistics.
// It does not need to know how addresses are translated or how cache lines are replaced.

#pragma once

#include "metrics.h"
#include "../cache/cache.h"

class MetricsManager {
private:
    Metrics metrics_;

public:
    void recordAccess(const CacheAccessResult& result);

    void reset();

    const Metrics& getMetrics() const;
};

