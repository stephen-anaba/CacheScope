// test_simulation_manager.cpp

#include <catch2/catch_test_macros.hpp>
#include "simulation/simulation_manager.h"

#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
SimulationManager createConfiguredSimulation() {
    SimulationManager simulation;

    simulation.configure(
        64,     // Cache size
        4,      // Associativity
        8,      // Block size
        "FIFO"
    );

    return simulation;
}

std::vector<MemoryTraceEntry> createBasicTrace() {
    return {
        {0x1000, MemoryOperation::READ},
        {0x1000, MemoryOperation::READ},
        {0x2000, MemoryOperation::WRITE},
        {0x2000, MemoryOperation::READ}
    };
}

} // namespace


// ==================================================
// 1. INITIALIZATION AND CONFIGURATION
// ==================================================

TEST_CASE(
    "SimulationManager starts unconfigured",
    "[simulation_manager][configuration]"
) {
    SimulationManager simulation;

    REQUIRE_FALSE(simulation.isConfigured());

    REQUIRE(simulation.getMetrics().totalAccesses == 0);
    REQUIRE(simulation.getMetrics().hits == 0);
    REQUIRE(simulation.getMetrics().misses == 0);
}

TEST_CASE(
    "SimulationManager configures a cache successfully",
    "[simulation_manager][configuration]"
) {
    SimulationManager simulation;

    simulation.configure(64, 2, 8, "FIFO");

    REQUIRE(simulation.isConfigured());

    const auto& configuration = simulation.getConfiguration();

    REQUIRE(configuration.cacheSize == 64);
    REQUIRE(configuration.associativity == 2);
    REQUIRE(configuration.blockSize == 8);
    REQUIRE(configuration.policy == "FIFO");

    REQUIRE(simulation.getCache().getSets().size() == 4);
}

TEST_CASE(
    "SimulationManager rejects unsupported replacement policies",
    "[simulation_manager][configuration]"
) {
    SimulationManager simulation;

    REQUIRE_THROWS_AS(
        simulation.configure(64, 2, 8, "INVALID"),
        std::invalid_argument
    );

    REQUIRE_FALSE(simulation.isConfigured());
}

TEST_CASE(
    "SimulationManager preserves the existing cache when reconfiguration fails",
    "[simulation_manager][configuration]"
) {
    SimulationManager simulation;

    simulation.configure(64, 2, 8, "FIFO");

    simulation.submitAddress(
        "0x1000",
        MemoryOperation::READ
    );

    REQUIRE_THROWS_AS(
        simulation.configure(48, 2, 8, "FIFO"),
        std::invalid_argument
    );

    REQUIRE(simulation.isConfigured());

    REQUIRE(simulation.getMetrics().totalAccesses == 1);

    REQUIRE(
        simulation.getConfiguration().cacheSize == 64
    );

    REQUIRE(
        simulation.getCache().getReplacementPolicy().name() ==
        std::string("FIFO")
    );
}

TEST_CASE(
    "SimulationManager resets metrics after successful reconfiguration",
    "[simulation_manager][configuration]"
) {
    SimulationManager simulation = createConfiguredSimulation();

    simulation.submitAddress(
        "0x1000",
        MemoryOperation::READ
    );

    REQUIRE(simulation.getMetrics().totalAccesses == 1);

    simulation.configure(128, 2, 8, "LRU");

    REQUIRE(simulation.getMetrics().totalAccesses == 0);
    REQUIRE(simulation.getMetrics().hits == 0);
    REQUIRE(simulation.getMetrics().misses == 0);

    REQUIRE(simulation.getConfiguration().cacheSize == 128);

    REQUIRE(
        simulation.getCache().getReplacementPolicy().name() ==
        std::string("LRU")
    );
}


// ==================================================
// 2. INDIVIDUAL MEMORY ACCESS
// ==================================================

TEST_CASE(
    "SimulationManager rejects access before configuration",
    "[simulation_manager][access][errors]"
) {
    SimulationManager simulation;

    REQUIRE_THROWS_AS(
        simulation.submitAddress(
            "0x1000",
            MemoryOperation::READ
        ),
        std::logic_error
    );
}

TEST_CASE(
    "SimulationManager processes an individual read",
    "[simulation_manager][access]"
) {
    SimulationManager simulation = createConfiguredSimulation();

    const CacheAccessResult result =
        simulation.submitAddress(
            "0x1000",
            MemoryOperation::READ
        );

    REQUIRE_FALSE(result.hit);
    REQUIRE_FALSE(result.eviction);
    REQUIRE_FALSE(result.dirtyEviction);

    REQUIRE(result.address == 0x1000);

    REQUIRE(simulation.getMetrics().totalAccesses == 1);
    REQUIRE(simulation.getMetrics().misses == 1);
    REQUIRE(simulation.getMetrics().hits == 0);
}

TEST_CASE(
    "SimulationManager processes an individual write",
    "[simulation_manager][access]"
) {
    SimulationManager simulation = createConfiguredSimulation();

    const CacheAccessResult result =
        simulation.submitAddress(
            "0x1000",
            MemoryOperation::WRITE
        );

    REQUIRE_FALSE(result.hit);

    const CacheLine& line =
        simulation.getCache()
            .getSets()[result.setIndex]
            .getLines()[result.way];

    REQUIRE(line.isValid());
    REQUIRE(line.isDirty());

    REQUIRE(simulation.getMetrics().totalAccesses == 1);
}

TEST_CASE(
    "SimulationManager correctly identifies repeated accesses",
    "[simulation_manager][access]"
) {
    SimulationManager simulation = createConfiguredSimulation();

    const auto first = simulation.submitAddress(
        "0x1000",
        MemoryOperation::READ
    );

    const auto second = simulation.submitAddress(
        "0x1000",
        MemoryOperation::READ
    );

    REQUIRE_FALSE(first.hit);
    REQUIRE(second.hit);

    REQUIRE(simulation.getMetrics().totalAccesses == 2);
    REQUIRE(simulation.getMetrics().misses == 1);
    REQUIRE(simulation.getMetrics().hits == 1);

    REQUIRE(simulation.getMetrics().hitRate == 0.5);
    REQUIRE(simulation.getMetrics().missRate == 0.5);
}

TEST_CASE(
    "SimulationManager accepts addresses without hexadecimal prefixes",
    "[simulation_manager][access]"
) {
    SimulationManager simulation = createConfiguredSimulation();

    const auto result = simulation.submitAddress(
        "1000",
        MemoryOperation::READ
    );

    REQUIRE(result.address == 0x1000);
}

TEST_CASE(
    "SimulationManager rejects malformed addresses without changing state",
    "[simulation_manager][access][errors]"
) {
    SimulationManager simulation = createConfiguredSimulation();

    simulation.submitAddress(
        "0x1000",
        MemoryOperation::READ
    );

    const auto previousAccesses =
        simulation.getMetrics().totalAccesses;

    REQUIRE_THROWS_AS(
        simulation.submitAddress(
            "0x12G4",
            MemoryOperation::READ
        ),
        std::invalid_argument
    );

    REQUIRE(
        simulation.getMetrics().totalAccesses ==
        previousAccesses
    );
}


// ==================================================
// 3. TRACE EXECUTION
// ==================================================

TEST_CASE(
    "SimulationManager rejects trace execution before configuration",
    "[simulation_manager][trace][errors]"
) {
    SimulationManager simulation;

    const auto entries = createBasicTrace();

    REQUIRE_THROWS_AS(
        simulation.executeTrace(entries),
        std::logic_error
    );
}

TEST_CASE(
    "SimulationManager executes a sequence of trace entries",
    "[simulation_manager][trace]"
) {
    SimulationManager simulation = createConfiguredSimulation();

    const auto entries = createBasicTrace();

    const auto results = simulation.executeTrace(entries);

    REQUIRE(results.size() == 4);

    // First access to 0x1000 is a miss.
    REQUIRE_FALSE(results[0].hit);

    // Repeated access to 0x1000 is a hit.
    REQUIRE(results[1].hit);

    // First write to 0x2000 is a miss.
    REQUIRE_FALSE(results[2].hit);

    // Read of the existing 0x2000 block is a hit.
    REQUIRE(results[3].hit);

    REQUIRE(simulation.getMetrics().totalAccesses == 4);
    REQUIRE(simulation.getMetrics().hits == 2);
    REQUIRE(simulation.getMetrics().misses == 2);
}

TEST_CASE(
    "SimulationManager preserves trace execution order",
    "[simulation_manager][trace]"
) {
    SimulationManager simulation = createConfiguredSimulation();

    const std::vector<MemoryTraceEntry> entries = {
        {0x1000, MemoryOperation::READ},
        {0x2000, MemoryOperation::READ},
        {0x1000, MemoryOperation::READ},
        {0x3000, MemoryOperation::WRITE}
    };

    const auto results = simulation.executeTrace(entries);

    REQUIRE(results.size() == 4);

    REQUIRE(results[0].address == 0x1000);
    REQUIRE(results[1].address == 0x2000);
    REQUIRE(results[2].address == 0x1000);
    REQUIRE(results[3].address == 0x3000);

    REQUIRE_FALSE(results[0].hit);
    REQUIRE_FALSE(results[1].hit);
    REQUIRE(results[2].hit);
    REQUIRE_FALSE(results[3].hit);
}

TEST_CASE(
    "SimulationManager handles an empty trace",
    "[simulation_manager][trace][empty]"
) {
    SimulationManager simulation = createConfiguredSimulation();

    const std::vector<MemoryTraceEntry> entries;

    const auto results = simulation.executeTrace(entries);

    REQUIRE(results.empty());

    REQUIRE(simulation.getMetrics().totalAccesses == 0);
    REQUIRE(simulation.getMetrics().hits == 0);
    REQUIRE(simulation.getMetrics().misses == 0);
}

TEST_CASE(
    "SimulationManager handles write and read operations in one trace",
    "[simulation_manager][trace]"
) {
    SimulationManager simulation = createConfiguredSimulation();

    const std::vector<MemoryTraceEntry> entries = {
        {0x1000, MemoryOperation::WRITE},
        {0x1000, MemoryOperation::READ}
    };

    const auto results = simulation.executeTrace(entries);

    REQUIRE(results.size() == 2);

    REQUIRE_FALSE(results[0].hit);
    REQUIRE(results[1].hit);

    const CacheLine& line =
        simulation.getCache()
            .getSets()[results[0].setIndex]
            .getLines()[results[0].way];

    REQUIRE(line.isValid());
    REQUIRE(line.isDirty());

    REQUIRE(simulation.getMetrics().totalAccesses == 2);
}


// ==================================================
// 4. METRICS INTEGRATION
// ==================================================

TEST_CASE(
    "SimulationManager records metrics for every trace access",
    "[simulation_manager][metrics]"
) {
    SimulationManager simulation = createConfiguredSimulation();

    const std::vector<MemoryTraceEntry> entries = {
        {0x1000, MemoryOperation::READ},
        {0x1000, MemoryOperation::READ},
        {0x2000, MemoryOperation::READ},
        {0x3000, MemoryOperation::WRITE}
    };

    simulation.executeTrace(entries);

    const Metrics& metrics = simulation.getMetrics();

    REQUIRE(metrics.totalAccesses == 4);
    REQUIRE(metrics.hits == 1);
    REQUIRE(metrics.misses == 3);

    REQUIRE(metrics.evictions == 0);
    REQUIRE(metrics.dirtyEvictions == 0);

    REQUIRE(metrics.hitRate == 0.25);
    REQUIRE(metrics.missRate == 0.75);
}

TEST_CASE(
    "SimulationManager records dirty evictions",
    "[simulation_manager][metrics]"
) {
    SimulationManager simulation;

    // One set with two cache lines.
    simulation.configure(16, 2, 8, "FIFO");

    simulation.submitAddress(
        "0x0",
        MemoryOperation::WRITE
    );

    simulation.submitAddress(
        "0x10",
        MemoryOperation::READ
    );

    const auto result = simulation.submitAddress(
        "0x20",
        MemoryOperation::READ
    );

    REQUIRE(result.eviction);
    REQUIRE(result.dirtyEviction);

    REQUIRE(simulation.getMetrics().totalAccesses == 3);
    REQUIRE(simulation.getMetrics().evictions == 1);
    REQUIRE(simulation.getMetrics().dirtyEvictions == 1);
}


// ==================================================
// 5. RESET BEHAVIOR
// ==================================================

TEST_CASE(
    "SimulationManager rejects reset before configuration",
    "[simulation_manager][reset][errors]"
) {
    SimulationManager simulation;

    REQUIRE_THROWS_AS(
        simulation.reset(),
        std::logic_error
    );
}

TEST_CASE(
    "SimulationManager reset clears cache and metrics",
    "[simulation_manager][reset]"
) {
    SimulationManager simulation = createConfiguredSimulation();

    simulation.executeTrace(createBasicTrace());

    REQUIRE(simulation.getMetrics().totalAccesses == 4);

    simulation.reset();

    REQUIRE(simulation.isConfigured());

    REQUIRE(simulation.getMetrics().totalAccesses == 0);
    REQUIRE(simulation.getMetrics().hits == 0);
    REQUIRE(simulation.getMetrics().misses == 0);
    REQUIRE(simulation.getMetrics().evictions == 0);
    REQUIRE(simulation.getMetrics().dirtyEvictions == 0);

    for (const CacheSet& set : simulation.getCache().getSets()) {
        for (const CacheLine& line : set.getLines()) {
            REQUIRE_FALSE(line.isValid());
            REQUIRE_FALSE(line.isDirty());
        }
    }
}

TEST_CASE(
    "SimulationManager reset preserves its configuration",
    "[simulation_manager][reset]"
) {
    SimulationManager simulation = createConfiguredSimulation();

    simulation.submitAddress(
        "0x1000",
        MemoryOperation::READ
    );

    simulation.reset();

    const auto& configuration = simulation.getConfiguration();

    REQUIRE(configuration.cacheSize == 64);
    REQUIRE(configuration.associativity == 4);
    REQUIRE(configuration.blockSize == 8);
    REQUIRE(configuration.policy == "FIFO");
}

TEST_CASE(
    "SimulationManager can execute another trace after reset",
    "[simulation_manager][reset][trace]"
) {
    SimulationManager simulation = createConfiguredSimulation();

    simulation.executeTrace(createBasicTrace());

    simulation.reset();

    const auto results = simulation.executeTrace(
        {
            {0x1000, MemoryOperation::READ}
        }
    );

    REQUIRE(results.size() == 1);
    REQUIRE_FALSE(results[0].hit);

    REQUIRE(simulation.getMetrics().totalAccesses == 1);
    REQUIRE(simulation.getMetrics().misses == 1);
}


// ==================================================
// 6. CONFIGURATION AND STATE CONSISTENCY
// ==================================================

TEST_CASE(
    "SimulationManager replaces cache contents on reconfiguration",
    "[simulation_manager][configuration]"
) {
    SimulationManager simulation = createConfiguredSimulation();

    simulation.submitAddress(
        "0x1000",
        MemoryOperation::READ
    );

    simulation.configure(128, 2, 8, "LRU");

    REQUIRE(simulation.getMetrics().totalAccesses == 0);

    const auto result = simulation.submitAddress(
        "0x1000",
        MemoryOperation::READ
    );

    REQUIRE_FALSE(result.hit);

    REQUIRE(
        simulation.getCache().getReplacementPolicy().name() ==
        std::string("LRU")
    );
}

TEST_CASE(
    "SimulationManager preserves metrics after an invalid access",
    "[simulation_manager][state][errors]"
) {
    SimulationManager simulation = createConfiguredSimulation();

    simulation.submitAddress(
        "0x1000",
        MemoryOperation::READ
    );

    simulation.submitAddress(
        "0x1000",
        MemoryOperation::READ
    );

    const Metrics before = simulation.getMetrics();

    REQUIRE_THROWS_AS(
        simulation.submitAddress(
            "INVALID",
            MemoryOperation::WRITE
        ),
        std::invalid_argument
    );

    const Metrics& after = simulation.getMetrics();

    REQUIRE(after.totalAccesses == before.totalAccesses);
    REQUIRE(after.hits == before.hits);
    REQUIRE(after.misses == before.misses);
    REQUIRE(after.evictions == before.evictions);
    REQUIRE(after.dirtyEvictions == before.dirtyEvictions);
}


 // ==================================================
 // WORKING-SET TRACKER INTEGRATION
 // ==================================================

TEST_CASE(
    "SimulationManager records unique memory blocks",
    "[simulation_manager][working_set]"
) {
    SimulationManager simulation =
        createConfiguredSimulation();

    simulation.submitAddress(
        "0x1000",
        MemoryOperation::READ
    );

    simulation.submitAddress(
        "0x1008",
        MemoryOperation::READ
    );

    simulation.submitAddress(
        "0x1010",
        MemoryOperation::READ
    );

    const auto& statistics =
        simulation.getWorkingSetStatistics();

    REQUIRE(statistics.totalAccesses == 3);
    REQUIRE(statistics.uniqueBlocks == 3);
    REQUIRE(statistics.repeatedAccesses == 0);
    REQUIRE(statistics.compulsoryMisses == 3);
}

TEST_CASE(
    "SimulationManager identifies repeated memory blocks",
    "[simulation_manager][working_set]"
) {
    SimulationManager simulation =
        createConfiguredSimulation();

    simulation.submitAddress(
        "0x1000",
        MemoryOperation::READ
    );

    simulation.submitAddress(
        "0x1004",
        MemoryOperation::READ
    );

    simulation.submitAddress(
        "0x1000",
        MemoryOperation::WRITE
    );

    const auto& statistics =
        simulation.getWorkingSetStatistics();

    REQUIRE(statistics.totalAccesses == 3);
    REQUIRE(statistics.uniqueBlocks == 1);
    REQUIRE(statistics.repeatedAccesses == 2);
    REQUIRE(statistics.compulsoryMisses == 1);

    REQUIRE(statistics.compulsoryMissRate == 1.0 / 3.0);
}

TEST_CASE(
    "SimulationManager tracks working set during trace execution",
    "[simulation_manager][working_set][trace]"
) {
    SimulationManager simulation =
        createConfiguredSimulation();

    const std::vector<MemoryTraceEntry> entries = {
        {0x1000, MemoryOperation::READ},
        {0x1004, MemoryOperation::READ},
        {0x1008, MemoryOperation::WRITE},
        {0x1000, MemoryOperation::READ}
    };

    const auto results = simulation.executeTrace(entries);

    REQUIRE(results.size() == 4);

    const auto& statistics =
        simulation.getWorkingSetStatistics();

    REQUIRE(statistics.totalAccesses == 4);
    REQUIRE(statistics.uniqueBlocks == 2);
    REQUIRE(statistics.repeatedAccesses == 2);
    REQUIRE(statistics.compulsoryMisses == 2);

    REQUIRE(statistics.compulsoryMissRate == 0.5);
}

TEST_CASE(
    "SimulationManager resets working-set statistics",
    "[simulation_manager][working_set][reset]"
) {
    SimulationManager simulation =
        createConfiguredSimulation();

    simulation.executeTrace(createBasicTrace());

    REQUIRE(
        simulation.getWorkingSetStatistics().totalAccesses == 4
    );

    simulation.reset();

    const auto& statistics =
        simulation.getWorkingSetStatistics();

    REQUIRE(statistics.totalAccesses == 0);
    REQUIRE(statistics.uniqueBlocks == 0);
    REQUIRE(statistics.repeatedAccesses == 0);
    REQUIRE(statistics.compulsoryMisses == 0);
    REQUIRE(statistics.compulsoryMissRate == 0.0);
}

TEST_CASE(
    "SimulationManager resets working-set state after reconfiguration",
    "[simulation_manager][working_set][configuration]"
) {
    SimulationManager simulation =
        createConfiguredSimulation();

    simulation.submitAddress(
        "0x1000",
        MemoryOperation::READ
    );

    REQUIRE(
        simulation.getWorkingSetStatistics().uniqueBlocks == 1
    );

    simulation.configure(128, 2, 16, "LRU");

    const auto& statistics =
        simulation.getWorkingSetStatistics();

    REQUIRE(statistics.totalAccesses == 0);
    REQUIRE(statistics.uniqueBlocks == 0);
    REQUIRE(statistics.repeatedAccesses == 0);
}

TEST_CASE(
    "SimulationManager preserves working-set state after malformed address",
    "[simulation_manager][working_set][errors]"
) {
    SimulationManager simulation =
        createConfiguredSimulation();

    simulation.submitAddress(
        "0x1000",
        MemoryOperation::READ
    );

    REQUIRE_THROWS_AS(
        simulation.submitAddress(
            "INVALID",
            MemoryOperation::READ
        ),
        std::invalid_argument
    );

    const auto& statistics =
        simulation.getWorkingSetStatistics();

    REQUIRE(statistics.totalAccesses == 1);
    REQUIRE(statistics.uniqueBlocks == 1);
    REQUIRE(statistics.repeatedAccesses == 0);
}

TEST_CASE(
    "WorkingSetTracker distinguishes adjacent memory blocks",
    "[simulation_manager][working_set]"
) {
    SimulationManager simulation =
        createConfiguredSimulation();

    simulation.submitAddress(
        "0x1007",
        MemoryOperation::READ
    );

    simulation.submitAddress(
        "0x1008",
        MemoryOperation::READ
    );

    const auto& statistics =
        simulation.getWorkingSetStatistics();

    REQUIRE(statistics.totalAccesses == 2);
    REQUIRE(statistics.uniqueBlocks == 2);
    REQUIRE(statistics.repeatedAccesses == 0);
}
