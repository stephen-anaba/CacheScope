#include "data_structures/hash_set.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <functional>
#include <iomanip>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

// --------------------------------------------------
// BENCHMARK CONFIGURATION
// --------------------------------------------------

// Number of keys used in each benchmark dataset.
constexpr size_t KEY_COUNT = 100'000;

// Number of repetitions for each timed operation.
constexpr size_t BENCHMARK_REPETITIONS = 5;

// Target load factors for HashSet experiments.
constexpr std::array<double, 4> LOAD_FACTORS = {
    0.25,
    0.40,
    0.55,
    0.70
};

// --------------------------------------------------
// DATASET DEFINITION
// --------------------------------------------------

using Dataset = std::vector<uint64_t>;

// --------------------------------------------------
// DATASET GENERATION
// --------------------------------------------------

// Generate sequential integer keys.
Dataset GenerateSequential() {

    Dataset keys;
    keys.reserve(KEY_COUNT);

    for (uint64_t i = 0; i < KEY_COUNT; ++i) {
        keys.push_back(i);
    }

    return keys;
}

// Generate reproducible random integer keys.
Dataset GenerateRandom() {

    Dataset keys;
    keys.reserve(KEY_COUNT);

    std::mt19937_64 generator(42);

    for (size_t i = 0; i < KEY_COUNT; ++i) {
        keys.push_back(generator());
    }

    return keys;
}

// Generate regularly spaced integer keys.
Dataset GenerateRegularlySpaced() {

    Dataset keys;
    keys.reserve(KEY_COUNT);

    for (uint64_t i = 0; i < KEY_COUNT; ++i) {
        keys.push_back(i * 64);
    }

    return keys;
}

// Generate four groups with different upper-bit patterns.
Dataset GenerateBoundaryOriented() {

    Dataset keys;
    keys.reserve(KEY_COUNT);

    constexpr uint64_t GROUP_SIZE = KEY_COUNT / 4;

    for (uint64_t i = 0; i < KEY_COUNT; ++i) {

        const uint64_t group = i / GROUP_SIZE;
        const uint64_t offset = i % GROUP_SIZE;

        const uint64_t key =
            (group << 57) | offset;

        keys.push_back(key);
    }

    return keys;
}

// --------------------------------------------------
// TIMING UTILITIES
// --------------------------------------------------

// Measures the execution time of a supplied operation.
//
// The operation is executed repeatedly, and each elapsed
// duration is returned in milliseconds.
template <typename Function>
std::vector<double> MeasureExecution(
    Function&& operation
) {

    std::vector<double> measurements;
    measurements.reserve(BENCHMARK_REPETITIONS);

    for (size_t i = 0;
         i < BENCHMARK_REPETITIONS;
         ++i) {

        const auto start =
            std::chrono::steady_clock::now();

        operation();

        const auto end =
            std::chrono::steady_clock::now();

        const double elapsedMilliseconds =
            std::chrono::duration<double, std::milli>(
                end - start
            ).count();

        measurements.push_back(elapsedMilliseconds);
    }

    return measurements;
}

// Calculate the median execution time.
double CalculateMedian(
    std::vector<double> measurements
) {

    if (measurements.empty()) {
        return 0.0;
    }

    std::sort(
        measurements.begin(),
        measurements.end()
    );

    const size_t middle = measurements.size() / 2;

    // Average the two middle values for even-sized samples.
    if (measurements.size() % 2 == 0) {

        return (
            measurements[middle - 1] +
            measurements[middle]
        ) / 2.0;
    }

    return measurements[middle];
}

// Convert elapsed milliseconds into operations per second.
double CalculateThroughput(
    size_t operationCount,
    double elapsedMilliseconds
) {

    if (elapsedMilliseconds <= 0.0) {
        return 0.0;
    }

    return static_cast<double>(operationCount) /
           (elapsedMilliseconds / 1000.0);
}


// --------------------------------------------------
// INSERTION BENCHMARK RESULTS
// --------------------------------------------------

struct InsertionResult {

    // Timing statistics across all repetitions.
    double medianMilliseconds = 0.0;
    double averageMilliseconds = 0.0;

    // Number of successful insertions per second.
    double throughput = 0.0;

    // Actual HashSet state after insertion.
    double finalLoadFactor = 0.0;

    size_t finalCapacity = 0;
    size_t finalSize = 0;
    size_t maximumProbeDistance = 0;
};

// Stores all measured durations and the final table state.
struct InsertionMeasurements {

    std::vector<double> durations;

    size_t finalCapacity = 0;
    size_t finalSize = 0;
    size_t maximumProbeDistance = 0;

    double finalLoadFactor = 0.0;
};


// --------------------------------------------------
// CONTROLLED-CAPACITY INSERTION
// --------------------------------------------------

size_t CalculateInitialCapacity(
    size_t keyCount,
    double targetLoadFactor
) {
    if (targetLoadFactor <= 0.0 ||
        targetLoadFactor > 0.70) {

        throw std::invalid_argument(
            "Target load factor must be greater than 0 "
            "and no greater than 0.70."
        );
    }

    // Round upward so the requested occupancy is not exceeded.
    const double requiredCapacity =
        std::ceil(
            static_cast<double>(keyCount) /
            targetLoadFactor
        );

    return std::max(
        static_cast<size_t>(8),
        static_cast<size_t>(requiredCapacity)
    );
}

InsertionMeasurements BenchmarkControlledInsertion(
    const Dataset& keys,
    double targetLoadFactor
) {
    InsertionMeasurements measurements;

    measurements.durations.reserve(
        BENCHMARK_REPETITIONS
    );

    const size_t initialCapacity =
        CalculateInitialCapacity(
            keys.size(),
            targetLoadFactor
        );

    for (size_t repetition = 0;
         repetition < BENCHMARK_REPETITIONS;
         ++repetition) {

        // Create a fresh HashSet for every repetition.
        // Construction and allocation are excluded from timing.
        HashSet set(initialCapacity);

        const auto start =
            std::chrono::steady_clock::now();

        // Measure only the insertion operations.
        for (uint64_t key : keys) {

            if (!set.Add(key)) {

                throw std::runtime_error(
                    "Unexpected duplicate during insertion benchmark."
                );
            }
        }

        const auto end =
            std::chrono::steady_clock::now();

        const double elapsedMilliseconds =
            std::chrono::duration<double, std::milli>(
                end - start
            ).count();

        measurements.durations.push_back(
            elapsedMilliseconds
        );

        // Validate the result outside the timed section.
        if (set.GetSize() != keys.size()) {

            throw std::runtime_error(
                "Controlled insertion produced an incorrect size."
            );
        }

        if (set.GetCapacity() != initialCapacity) {

            throw std::runtime_error(
                "Controlled insertion unexpectedly triggered growth."
            );
        }

        // Preserve the final repetition's table statistics.
        measurements.finalCapacity = set.GetCapacity();
        measurements.finalSize = set.GetSize();

        measurements.finalLoadFactor =
            set.GetLoadFactor();

        measurements.maximumProbeDistance =
            set.GetMaxProbeDistance();
    }

    return measurements;
} // end of BenchmarkControlledInsertion()


// --------------------------------------------------
// RESIZING-INCLUSIVE INSERTION
// --------------------------------------------------
InsertionMeasurements BenchmarkResizingInsertion(
    const Dataset& keys
) {
    InsertionMeasurements measurements;

    measurements.durations.reserve(
        BENCHMARK_REPETITIONS
    );

    // Start small to ensure that automatic growth occurs.
    constexpr size_t INITIAL_CAPACITY = 16;

    for (size_t repetition = 0;
         repetition < BENCHMARK_REPETITIONS;
         ++repetition) {

        // A fresh HashSet ensures independent repetitions.
        HashSet set(INITIAL_CAPACITY);

        const auto start =
            std::chrono::steady_clock::now();

        // Include automatic growth and rehashing in the timing.
        for (uint64_t key : keys) {

            if (!set.Add(key)) {

                throw std::runtime_error(
                    "Unexpected duplicate during resizing benchmark."
                );
            }
        }

        const auto end =
            std::chrono::steady_clock::now();

        const double elapsedMilliseconds =
            std::chrono::duration<double, std::milli>(
                end - start
            ).count();

        measurements.durations.push_back(
            elapsedMilliseconds
        );

        // Verify the final contents outside the timed section.
        if (set.GetSize() != keys.size()) {

            throw std::runtime_error(
                "Resizing insertion produced an incorrect size."
            );
        }

        if (set.GetCapacity() <= INITIAL_CAPACITY) {

            throw std::runtime_error(
                "Expected automatic HashSet growth did not occur."
            );
        }

        measurements.finalCapacity = set.GetCapacity();
        measurements.finalSize = set.GetSize();

        measurements.finalLoadFactor =
            set.GetLoadFactor();

        measurements.maximumProbeDistance =
            set.GetMaxProbeDistance();
    }

    return measurements;
}


// --------------------------------------------------
// INSERTION STATISTICS
// --------------------------------------------------

InsertionResult CalculateInsertionResult(
    const InsertionMeasurements& measurements
) {
    InsertionResult result;

    if (measurements.durations.empty()) {
        throw std::invalid_argument(
            "Cannot calculate results without measurements."
        );
    }

    double totalMilliseconds = 0.0;

    for (double duration : measurements.durations) {
        totalMilliseconds += duration;
    }

    result.averageMilliseconds =
        totalMilliseconds /
        measurements.durations.size();

    result.medianMilliseconds =
        CalculateMedian(measurements.durations);

    result.throughput =
        CalculateThroughput(
            measurements.finalSize,
            result.medianMilliseconds
        );

    result.finalLoadFactor =
        measurements.finalLoadFactor;

    result.finalCapacity =
        measurements.finalCapacity;

    result.finalSize =
        measurements.finalSize;

    result.maximumProbeDistance =
        measurements.maximumProbeDistance;

    return result;
}


// --------------------------------------------------
// INSERTION BENCHMARK REPORTING
// --------------------------------------------------

void PrintInsertionResult(
    const std::string& experiment,
    const InsertionResult& result
) {
    std::cout
        << "\nExperiment: " << experiment << '\n';

    std::cout
        << "Median insertion time: "
        << result.medianMilliseconds
        << " ms\n";

    std::cout
        << "Average insertion time: "
        << result.averageMilliseconds
        << " ms\n";

    std::cout
        << "Insertion throughput: "
        << std::fixed << std::setprecision(2)
        << result.throughput
        << " operations/second\n";

    std::cout
        << "Final load factor: "
        << result.finalLoadFactor << '\n';

    std::cout
        << "Final capacity: "
        << result.finalCapacity << '\n';

    std::cout
        << "Final size: "
        << result.finalSize << '\n';

    std::cout
        << "Maximum probe distance: "
        << result.maximumProbeDistance << '\n';
}

// Execute both insertion experiments for one dataset.
void RunInsertionBenchmarks(
    const std::string& datasetName,
    const Dataset& keys
) {
    std::cout
        << "\n========================================\n"
        << "INSERTION BENCHMARK: " << datasetName
        << "\n========================================\n";

    // Experiment A: controlled initial capacity.
    for (double loadFactor : LOAD_FACTORS) {

        std::cout
            << "\nTarget load factor: "
            << loadFactor << '\n';

        const InsertionMeasurements measurements =
            BenchmarkControlledInsertion(
                keys,
                loadFactor
            );

        const InsertionResult result =
            CalculateInsertionResult(measurements);

        PrintInsertionResult(
            "Controlled-capacity",
            result
        );
    }

    // Experiment B: automatic resizing.
    const InsertionMeasurements resizingMeasurements =
        BenchmarkResizingInsertion(keys);

    const InsertionResult resizingResult =
        CalculateInsertionResult(resizingMeasurements);

    PrintInsertionResult(
        "Resizing-inclusive",
        resizingResult
    );
}

// --------------------------------------------------
// INITIAL BENCHMARK REPORTING
// --------------------------------------------------

void PrintConfiguration() {

    std::cout
        << "\n========================================\n"
        << "CacheScope HashSet Performance Benchmark\n"
        << "========================================\n";

    std::cout
        << "Keys per dataset: "
        << KEY_COUNT << '\n';

    std::cout
        << "Benchmark repetitions: "
        << BENCHMARK_REPETITIONS << '\n';

    std::cout << "Target load factors: ";

    for (double factor : LOAD_FACTORS) {
        std::cout << factor << " ";
    }

    std::cout << "\n";
}

/*void PrintDatasetSummary(
    const std::string& name,
    const Dataset& keys
) {

    std::cout
        << "\nDataset: " << name
        << "\nKey count: " << keys.size()
        << "\n";
}*/

} // namespace

// --------------------------------------------------
// MAIN
// --------------------------------------------------


int main() {

    PrintConfiguration();

    // Generate all datasets before benchmarking.
    // This keeps dataset generation outside timed operations.
    const Dataset sequential = GenerateSequential();
    const Dataset random = GenerateRandom();
    const Dataset regularlySpaced = GenerateRegularlySpaced();
    const Dataset boundary = GenerateBoundaryOriented();

    // Run insertion benchmarks against each workload.
    RunInsertionBenchmarks(
        "Sequential",
        sequential
    );

    RunInsertionBenchmarks(
        "Random (seed 42)",
        random
    );

    RunInsertionBenchmarks(
        "Regularly spaced (x64)",
        regularlySpaced
    );

    RunInsertionBenchmarks(
        "Boundary-oriented",
        boundary
    );

    std::cout
        << "\n========================================\n"
        << "Insertion benchmarking completed.\n"
        << "========================================\n";

    return 0;
}
