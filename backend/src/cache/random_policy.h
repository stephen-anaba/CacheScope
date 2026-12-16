/* RandomPolicy class - provides:
- Uniform victim selection.
- A 64-bit pseudorandom generator.
- No modulo bias.
- Optional deterministic seeding for reproducible simulations.
- Compatibility with your existing CacheSet.

Reason for chosing a seedable constructor: If you simulate the same memory trace twice with the same random seed, you can reproduce the same replacement decisions. This is useful when comparing LRU, FIFO, and Random.
*/

#pragma once

#include "replacement_policy.h"

#include <cstddef>
#include <cstdint>
#include <random>
#include <stdexcept>
#include <vector>

// Random replacement policy.
//
// Selects a valid cache-line index uniformly at random.
// Unlike LRU and FIFO, this policy does not use timestamps.
class RandomPolicy : public ReplacementPolicy {
private:
    // Mutable because selectVictim() is const in the base interface.
    // The generator's internal state changes whenever a victim is selected.
    mutable std::mt19937_64 generator_;

public:
    // Initializes the generator using a nondeterministic seed.
    RandomPolicy()
        : generator_(std::random_device{}()) {}

    // Allows a fixed seed for reproducible simulations and debugging.
    explicit RandomPolicy(uint64_t seed)
        : generator_(seed) {}

    // Selects a cache line uniformly at random.
    size_t selectVictim(
        const std::vector<CacheLine>& lines
    ) const override {

        // A victim cannot be selected from an empty set.
        if (lines.empty()) {
            throw std::runtime_error(
                "No cache lines available for random replacement."
            );
        }

        // Generate a uniformly distributed index.
        std::uniform_int_distribution<size_t> distribution(
            0,
            lines.size() - 1
        );

        return distribution(generator_);
    }

    // Random replacement does not track individual access history.
    void onAccess(
        CacheLine&,
        uint64_t
    ) const override {
        // No metadata update is required.
    }

    // Returns the replacement-policy name.
    const char* name() const override {
        return "Random";
    }
};

