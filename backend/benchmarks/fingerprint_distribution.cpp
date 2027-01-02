// backend/benchmarks/fingerprint_distribution.cpp
// Measures hash quality, not hashSet performance

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <string_view>
#include <vector>

namespace {

constexpr size_t KEY_COUNT = 1'000'000;
constexpr size_t FINGERPRINT_COUNT = 128;

constexpr std::array<size_t, 3> BUCKET_CAPACITIES = {
    256, 1024, 4096
};

// --------------------------------------------------
// HASH GENERATION
// --------------------------------------------------

// Baseline: use the standard library hash function.
uint64_t BaselineHash(uint64_t key) {

    return static_cast<uint64_t>(
        std::hash<uint64_t>{}(key)
    );
}

// Alternative: use the SplitMix64 mixing sequence.
uint64_t SplitMix64Hash(uint64_t key) {

    // Unsigned arithmetic intentionally wraps modulo 2^64.
    uint64_t hash =
        key + 0x9E3779B97F4A7C15ULL;

    hash = (hash ^ (hash >> 30)) *
           0xBF58476D1CE4E5B9ULL;

    hash = (hash ^ (hash >> 27)) *
           0x94D049BB133111EBULL;

    return hash ^ (hash >> 31);
}

// --------------------------------------------------
// FINGERPRINT EXTRACTION
// --------------------------------------------------

// Extract seven bits from the upper portion of the hash.
uint8_t Fingerprint(uint64_t hash) {

    return static_cast<uint8_t>(
        (hash >> 57) & 0x7FULL
    );
}

// --------------------------------------------------
// DATASET GENERATION
// --------------------------------------------------

using Dataset = std::vector<uint64_t>;

// Generate sequential integer keys.
Dataset GenerateSequential() {

    Dataset keys;
    keys.reserve(KEY_COUNT);

    for (uint64_t i = 0; i < KEY_COUNT; ++i) {
        keys.push_back(i);
    }

    return keys;
}

// Generate reproducible random keys.
Dataset GenerateRandom() {

    Dataset keys;
    keys.reserve(KEY_COUNT);

    std::mt19937_64 generator(42);

    for (size_t i = 0; i < KEY_COUNT; ++i) {
        keys.push_back(generator());
    }

    return keys;
}

// Generate keys separated by 64.
Dataset GenerateRegularlySpaced() {

    Dataset keys;
    keys.reserve(KEY_COUNT);

    for (uint64_t i = 0; i < KEY_COUNT; ++i) {
        keys.push_back(i * 64);
    }

    return keys;
}

// Generate four groups with different upper-seven-bit values.
// Each group contains 250,000 keys.
Dataset GenerateBoundaryOriented() {

    Dataset keys;
    keys.reserve(KEY_COUNT);

    constexpr uint64_t GROUP_SIZE = KEY_COUNT / 4;

    for (uint64_t i = 0; i < KEY_COUNT; ++i) {

        const uint64_t group = i / GROUP_SIZE;
        const uint64_t offset = i % GROUP_SIZE;

        // Place the group identifier in the upper seven bits.
        const uint64_t key =
            (group << 57) | offset;

        keys.push_back(key);
    }

    return keys;
}

// --------------------------------------------------
// DISTRIBUTION ANALYSIS
// --------------------------------------------------

struct DistributionStats {

    size_t uniqueFingerprints = 0;

    size_t minimumFrequency = 0;
    size_t maximumFrequency = 0;

    double expectedFrequency = 0.0;
    double standardDeviation = 0.0;
    double chiSquared = 0.0;
    double collisionProbability = 0.0;

    std::array<size_t, FINGERPRINT_COUNT> frequencies{};
};

DistributionStats AnalyzeFingerprints(
    const Dataset& keys,
    uint64_t (*hashFunction)(uint64_t)
) {

    DistributionStats stats;

    // Count how often each fingerprint occurs.
    for (uint64_t key : keys) {

        const uint64_t hash = hashFunction(key);
        const uint8_t fingerprint = Fingerprint(hash);

        ++stats.frequencies[fingerprint];
    }

    stats.expectedFrequency =
        static_cast<double>(keys.size()) /
        FINGERPRINT_COUNT;

    stats.minimumFrequency = keys.size();
    stats.maximumFrequency = 0;

    double squaredDeviationSum = 0.0;

    long double matchingPairs = 0.0L;

    for (size_t frequency : stats.frequencies) {

        if (frequency > 0) {
            ++stats.uniqueFingerprints;
        }

        stats.minimumFrequency =
            std::min(stats.minimumFrequency, frequency);

        stats.maximumFrequency =
            std::max(stats.maximumFrequency, frequency);

        const double difference =
            static_cast<double>(frequency) -
            stats.expectedFrequency;

        squaredDeviationSum += difference * difference;

        // Count unordered pairs sharing the same fingerprint.
        // Convert before subtraction to avoid unsigned underflow.
        const long double count =
          static_cast<long double>(frequency);
        matchingPairs += count * (count - 1.0L) / 2.0L;
    }

    // Population standard deviation of fingerprint frequencies.
    stats.standardDeviation = std::sqrt(
        squaredDeviationSum / FINGERPRINT_COUNT
    );

    // Pearson chi-squared statistic against uniform distribution.
    for (size_t frequency : stats.frequencies) {

        const double difference =
            static_cast<double>(frequency) -
            stats.expectedFrequency;

        stats.chiSquared +=
            (difference * difference) /
            stats.expectedFrequency;
    }

    // Probability that two distinct sampled keys share a fingerprint.
    if (keys.size() > 1) {

        const long double totalPairs =
            static_cast<long double>(keys.size()) *
            static_cast<long double>(keys.size() - 1) / 2.0L;

        stats.collisionProbability =
            static_cast<double>(matchingPairs / totalPairs);
    }

    return stats;
}

// --------------------------------------------------
// BUCKET DISTRIBUTION
// --------------------------------------------------

struct BucketStats {

    size_t emptyBuckets = 0;
    size_t maximumOccupancy = 0;
};

BucketStats AnalyzeBuckets(
    const Dataset& keys,
    size_t capacity,
    uint64_t (*hashFunction)(uint64_t)
) {

    BucketStats stats;

    std::vector<size_t> buckets(capacity, 0);

    for (uint64_t key : keys) {

        const size_t index =
            static_cast<size_t>(
                hashFunction(key) % capacity
            );

        ++buckets[index];
    }

    for (size_t occupancy : buckets) {

        if (occupancy == 0) {
            ++stats.emptyBuckets;
        }

        stats.maximumOccupancy =
            std::max(stats.maximumOccupancy, occupancy);
    }

    return stats;
}

// --------------------------------------------------
// REPORTING
// --------------------------------------------------

void PrintResults(
    const std::string& datasetName,
    const std::string& hashName,
    const Dataset& keys,
    uint64_t (*hashFunction)(uint64_t)
) {

    const DistributionStats stats =
        AnalyzeFingerprints(keys, hashFunction);
    // Theoretical collision probability for a uniform
    // distribution across 128 fingerprint values.
    constexpr double EXPECTED_COLLISION_PROBABILITY =
        1.0 / FINGERPRINT_COUNT;

    std::cout << "\nDataset: " << datasetName << '\n';
    std::cout << "Hash: " << hashName << '\n';

    std::cout << "Keys: " << keys.size() << '\n';

    std::cout << "Unique fingerprints: "
              << stats.uniqueFingerprints
              << "/128\n";

    std::cout << std::fixed << std::setprecision(4);

    std::cout << "Expected frequency: "
              << stats.expectedFrequency << '\n';

    std::cout << "Minimum frequency: "
              << stats.minimumFrequency << '\n';

    std::cout << "Maximum frequency: "
              << stats.maximumFrequency << '\n';

    std::cout << "Frequency standard deviation: "
              << stats.standardDeviation << '\n';

    std::cout << "Chi-squared statistic: "
              << stats.chiSquared << '\n';

    std::cout << "Fingerprint collision probability: "
              << stats.collisionProbability << '\n';
    
    std::cout << "Expected collision probability: "
              << EXPECTED_COLLISION_PROBABILITY
              << '\n';

    std::cout << "Bucket distribution:\n";

    for (size_t capacity : BUCKET_CAPACITIES) {

        const BucketStats bucketStats =
            AnalyzeBuckets(keys, capacity, hashFunction);

        std::cout
            << "  Capacity " << capacity
            << ": empty=" << bucketStats.emptyBuckets
            << ", maximum occupancy="
            << bucketStats.maximumOccupancy
            << '\n';
    }
}

// --------------------------------------------------
// ENVIRONMENT INFORMATION
// --------------------------------------------------
void PrintEnvironment() {

    std::cout << "\nBenchmark environment:\n";

#if defined(__clang__)
    std::cout << "Compiler: Clang "
              << __clang_major__ << '.'
              << __clang_minor__ << '.'
              << __clang_patchlevel__ << '\n';

#elif defined(__GNUC__)
    std::cout << "Compiler: GCC "
              << __GNUC__ << '.'
              << __GNUC_MINOR__ << '.'
              << __GNUC_PATCHLEVEL__ << '\n';

#elif defined(_MSC_VER)
    std::cout << "Compiler: MSVC "
              << _MSC_VER << '\n';

#else
    std::cout << "Compiler: Unknown\n";
#endif

#if defined(__APPLE__)
    std::cout << "Platform: Apple\n";
#elif defined(__linux__)
    std::cout << "Platform: Linux\n";
#elif defined(_WIN32)
    std::cout << "Platform: Windows\n";
#else
    std::cout << "Platform: Unknown\n";
#endif
}

// --------------------------------------------------
// BENCHMARK EXECUTION
// --------------------------------------------------

void RunDataset(
    const std::string& name,
    const Dataset& keys
) {

    PrintResults(
        name,
        "std::hash<uint64_t>",
        keys,
        BaselineHash
    );

    std::cout << "\n----------------------------------------\n";

    PrintResults(
        name,
        "SplitMix64",
        keys,
        SplitMix64Hash
    );

    std::cout << "\n========================================\n";
}

} // namespace

int main() {

    PrintEnvironment();

    std::cout
        << "CacheScope Fingerprint Distribution Benchmark\n"
        << "Keys per dataset: " << KEY_COUNT
        << "\nFingerprint bits: 7"
        << "\nFingerprint possibilities: "
        << FINGERPRINT_COUNT
        << "\n";

    const Dataset sequential = GenerateSequential();
    const Dataset random = GenerateRandom();
    const Dataset regularlySpaced = GenerateRegularlySpaced();
    const Dataset boundary = GenerateBoundaryOriented();

    RunDataset("Sequential", sequential);
    RunDataset("Random (seed 42)", random);
    RunDataset("Regularly spaced (x64)", regularlySpaced);
    RunDataset("Boundary-oriented", boundary);

    return 0;
}

