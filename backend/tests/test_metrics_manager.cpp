// test_metrics_manager.cpp


#include <catch2/catch_test_macros.hpp>

#include "simulation/metrics_manager.h"

#include <cmath>
#include <cstdint>

namespace {

CacheAccessResult makeResult(
    bool hit,
    bool eviction = false,
    bool dirtyEviction = false
) {
    return {
        hit,
        eviction,
        dirtyEviction,
        0x1000,
        0,
        0,
        0,
        0
    };
}

} // namespace


// ==================================================
// 1. INITIALIZATION
// ==================================================

TEST_CASE(
    "MetricsManager initializes with zero metrics",
    "[metrics_manager][initialization]"
) {
    MetricsManager manager;

    const Metrics& metrics = manager.getMetrics();

    REQUIRE(metrics.totalAccesses == 0);
    REQUIRE(metrics.hits == 0);
    REQUIRE(metrics.misses == 0);
    REQUIRE(metrics.evictions == 0);
    REQUIRE(metrics.dirtyEvictions == 0);

    REQUIRE(metrics.hitRate == 0.0);
    REQUIRE(metrics.missRate == 0.0);
}


// ==================================================
// 2. ACCESS RECORDING
// ==================================================

TEST_CASE(
    "MetricsManager records a cache hit",
    "[metrics_manager][access]"
) {
    MetricsManager manager;

    manager.recordAccess(makeResult(true));

    const Metrics& metrics = manager.getMetrics();

    REQUIRE(metrics.totalAccesses == 1);
    REQUIRE(metrics.hits == 1);
    REQUIRE(metrics.misses == 0);

    REQUIRE(metrics.hitRate == 1.0);
    REQUIRE(metrics.missRate == 0.0);
}

TEST_CASE(
    "MetricsManager records a cache miss",
    "[metrics_manager][access]"
) {
    MetricsManager manager;

    manager.recordAccess(makeResult(false));

    const Metrics& metrics = manager.getMetrics();

    REQUIRE(metrics.totalAccesses == 1);
    REQUIRE(metrics.hits == 0);
    REQUIRE(metrics.misses == 1);

    REQUIRE(metrics.hitRate == 0.0);
    REQUIRE(metrics.missRate == 1.0);
}

TEST_CASE(
    "MetricsManager accumulates multiple accesses",
    "[metrics_manager][access]"
) {
    MetricsManager manager;

    manager.recordAccess(makeResult(false));
    manager.recordAccess(makeResult(true));
    manager.recordAccess(makeResult(false));
    manager.recordAccess(makeResult(true));

    const Metrics& metrics = manager.getMetrics();

    REQUIRE(metrics.totalAccesses == 4);
    REQUIRE(metrics.hits == 2);
    REQUIRE(metrics.misses == 2);

    REQUIRE(metrics.hitRate == 0.5);
    REQUIRE(metrics.missRate == 0.5);
}

TEST_CASE(
    "MetricsManager calculates fractional hit and miss rates",
    "[metrics_manager][access]"
) {
    MetricsManager manager;

    manager.recordAccess(makeResult(true));
    manager.recordAccess(makeResult(false));
    manager.recordAccess(makeResult(false));

    const Metrics& metrics = manager.getMetrics();

    REQUIRE(metrics.totalAccesses == 3);
    REQUIRE(metrics.hits == 1);
    REQUIRE(metrics.misses == 2);

    REQUIRE(std::abs(metrics.hitRate - (1.0 / 3.0)) < 1e-12);
    REQUIRE(std::abs(metrics.missRate - (2.0 / 3.0)) < 1e-12);
}


// ==================================================
// 3. EVICTION METRICS
// ==================================================

TEST_CASE(
    "MetricsManager records clean evictions",
    "[metrics_manager][eviction]"
) {
    MetricsManager manager;

    manager.recordAccess(makeResult(
        false,
        true,
        false
    ));

    const Metrics& metrics = manager.getMetrics();

    REQUIRE(metrics.totalAccesses == 1);
    REQUIRE(metrics.misses == 1);
    REQUIRE(metrics.evictions == 1);
    REQUIRE(metrics.dirtyEvictions == 0);
}

TEST_CASE(
    "MetricsManager records dirty evictions",
    "[metrics_manager][eviction]"
) {
    MetricsManager manager;

    manager.recordAccess(makeResult(
        false,
        true,
        true
    ));

    const Metrics& metrics = manager.getMetrics();

    REQUIRE(metrics.totalAccesses == 1);
    REQUIRE(metrics.misses == 1);
    REQUIRE(metrics.evictions == 1);
    REQUIRE(metrics.dirtyEvictions == 1);
}

TEST_CASE(
    "MetricsManager does not count ordinary accesses as evictions",
    "[metrics_manager][eviction]"
) {
    MetricsManager manager;

    manager.recordAccess(makeResult(false));
    manager.recordAccess(makeResult(true));

    const Metrics& metrics = manager.getMetrics();

    REQUIRE(metrics.totalAccesses == 2);
    REQUIRE(metrics.evictions == 0);
    REQUIRE(metrics.dirtyEvictions == 0);
}

TEST_CASE(
    "MetricsManager accumulates dirty and clean evictions",
    "[metrics_manager][eviction]"
) {
    MetricsManager manager;

    manager.recordAccess(makeResult(false, true, false));
    manager.recordAccess(makeResult(false, true, true));
    manager.recordAccess(makeResult(true));

    const Metrics& metrics = manager.getMetrics();

    REQUIRE(metrics.totalAccesses == 3);
    REQUIRE(metrics.misses == 2);
    REQUIRE(metrics.hits == 1);

    REQUIRE(metrics.evictions == 2);
    REQUIRE(metrics.dirtyEvictions == 1);

    REQUIRE(metrics.hitRate == (1.0 / 3.0));
    REQUIRE(metrics.missRate == (2.0 / 3.0));
}


// ==================================================
// 4. RESET
// ==================================================

TEST_CASE(
    "MetricsManager resets all counters and rates",
    "[metrics_manager][reset]"
) {
    MetricsManager manager;

    manager.recordAccess(makeResult(false, true, true));
    manager.recordAccess(makeResult(true));
    manager.recordAccess(makeResult(false));

    manager.reset();

    const Metrics& metrics = manager.getMetrics();

    REQUIRE(metrics.totalAccesses == 0);
    REQUIRE(metrics.hits == 0);
    REQUIRE(metrics.misses == 0);
    REQUIRE(metrics.evictions == 0);
    REQUIRE(metrics.dirtyEvictions == 0);

    REQUIRE(metrics.hitRate == 0.0);
    REQUIRE(metrics.missRate == 0.0);
}

TEST_CASE(
    "MetricsManager records accesses correctly after reset",
    "[metrics_manager][reset]"
) {
    MetricsManager manager;

    manager.recordAccess(makeResult(false));
    manager.recordAccess(makeResult(true));

    manager.reset();

    manager.recordAccess(makeResult(true));

    const Metrics& metrics = manager.getMetrics();

    REQUIRE(metrics.totalAccesses == 1);
    REQUIRE(metrics.hits == 1);
    REQUIRE(metrics.misses == 0);

    REQUIRE(metrics.hitRate == 1.0);
    REQUIRE(metrics.missRate == 0.0);
}

