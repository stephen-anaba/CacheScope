#pragma once

#include "hash_entry.h"

#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <vector>

class HashSet {
private:
    std::vector<HashEntry> table_;

    size_t capacity_;
    size_t size_;
    size_t tombstones_;

    static constexpr double MAX_LOAD_FACTOR = 0.70;

    // hash utilities
    uint64_t Hash(uint64_t key) const;
    uint8_t Fingerprint(uint64_t hash) const;

    // internal operations
    size_t ProbeIndex(size_t home, size_t distance) const;

    void Rehash(size_t newCapacity);

    // inserts into a table without tombstones or resizing
    void InsertRobinHood(uint64_t key);

    // checks whether another insertion would exceed
    // the maximum permitted load factor
    bool RequiresGrowth() const;

public:
    explicit HashSet(size_t initialCapacity = 16);

    // Core operations.
    bool Add(uint64_t key);
    bool Remove(uint64_t key);
    bool Contains(uint64_t key) const;

    void Clear();

    // Diagnostic output.
    void Display() const;
    void Display(std::ostream& output) const;

    // Statistics for testing and future visualization.
    size_t GetSize() const;
    size_t GetCapacity() const;
    size_t GetTombstoneCount() const;

    double GetLoadFactor() const;
    size_t GetMaxProbeDistance() const;
    double GetAverageProbeDistance() const;

    bool IsEmpty() const;
};
