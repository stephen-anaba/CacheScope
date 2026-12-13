// metrics.h

#pragma once

#include <cstdint>

struct Metrics {
    uint64_t totalAccesses = 0;
    uint64_t hits = 0;
    uint64_t misses = 0;
    uint64_t evictions = 0;
    uint64_t dirtyEvictions = 0;

    double hitRate = 0.0;
    double missRate = 0.0;
};
