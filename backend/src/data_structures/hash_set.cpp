#include "hash_set.h"

#include <iostream>
#include <limits>
#include <stdexcept>
#include <utility>

namespace {

constexpr size_t MINIMUM_CAPACITY = 8;

} // namespace

// --------------------------------------------------
// CONSTRUCTION
// --------------------------------------------------

HashSet::HashSet(size_t initialCapacity)
    : capacity_(initialCapacity),
      size_(0),
      tombstones_(0) {

    if (capacity_ < MINIMUM_CAPACITY) {
        throw std::invalid_argument(
            "HashSet capacity must be at least 8."
        );
    }

    table_.resize(capacity_);
}

// --------------------------------------------------
// HASH UTILITIES
// --------------------------------------------------

// SplitMix64 mising is used as a deterministic integer hash, not as a stateful random-number generator
// it combines: Addition to introduce variation,
// XOR and right shifts to mix bits,
// Multiplication to spread changes across the 64-bit result,
// A final XOR-shift to improve the output distribution.
uint64_t HashSet::Hash(uint64_t key) const {

    // Apply the SplitMix64 mixing sequence to the input key.
    // Unsigned arithmetic intentionally wraps modulo 2^64.
    uint64_t hash = key + 0x9E3779B97F4A7C15ULL;

    // First mixing round.
    hash = (hash ^ (hash >> 30)) *
           0xBF58476D1CE4E5B9ULL;

    // Second mixing round.
    hash = (hash ^ (hash >> 27)) *
           0x94D049BB133111EBULL;

    // Final avalanche step.
    return hash ^ (hash >> 31);
}


uint8_t HashSet::Fingerprint(uint64_t hash) const {

    return static_cast<uint8_t>(
        (hash >> 57) & 0x7FULL
    );
}

// Precondition: capacity_ > 0 and home < capacity_.
// Postcondition: returns the wrapped probe index
// without overflowing size_t arithmetic.
size_t HashSet::ProbeIndex(
    size_t home,
    size_t distance
) const {
    const size_t offset = distance % capacity_;
    return offset >= capacity_ - home
        ? offset - (capacity_ - home)
        : home + offset; 
} // avoids overflowing the addition

// --------------------------------------------------
// INTERNAL INSERTION
// --------------------------------------------------

void HashSet::InsertRobinHood(uint64_t key) {

    const uint64_t hash = Hash(key);

    HashEntry incoming;

    incoming.key = key;
    incoming.fingerprint = Fingerprint(hash);
    incoming.probeCount = 0;
    incoming.state = EntryState::OCCUPIED;

    const size_t home =
        static_cast<size_t>(hash % capacity_);

    size_t index = home;

    for (size_t i = 0; i < capacity_; ++i) {

        HashEntry& current = table_[index];

        // An empty slot terminates insertion.
        if (current.state == EntryState::EMPTY) {

            current = incoming;
            ++size_;

            return;
        }

        // Robin Hood displacement.
        if (current.probeCount < incoming.probeCount) {

            std::swap(current, incoming);
        }

        ++incoming.probeCount;

        index = (index + 1) % capacity_;
    }

    throw std::runtime_error(
        "HashSet insertion failed: table is full."
    );
}

// --------------------------------------------------
// RESIZING
// --------------------------------------------------
// Allocations happens b4 modifying the original table
// The original table remains available during reinsertion.
// If reinsertion throws, the original table & metadata are restored.
// On success, the old table is automatically destroyed.
bool HashSet::RequiresGrowth() const {

    return
        static_cast<double>(size_ + 1) /
        static_cast<double>(capacity_) >
        MAX_LOAD_FACTOR;
}

void HashSet::Rehash(size_t newCapacity) {
    if (newCapacity < MINIMUM_CAPACITY) {
        newCapacity = MINIMUM_CAPACITY;
    }

    // Allocate the replacement table before modifying
    // the existing HashSet.
    std::vector<HashEntry> newTable(newCapacity);

    // Preserve the original state for rollback.
    const size_t oldCapacity = capacity_;
    const size_t oldSize = size_;
    const size_t oldTombstones = tombstones_;

    // Exchange tables. newTable now owns the old table.
    table_.swap(newTable);

    capacity_ = newCapacity;
    size_ = 0;
    tombstones_ = 0;

    try {

        // Reinsert only occupied entries.
        for (const HashEntry& entry : newTable) {

            if (entry.state == EntryState::OCCUPIED) {
                InsertRobinHood(entry.key);
            }
        }
    // catch any exception, regardless of its type, ie `...`
    } catch (...) {

        // Restore the original table and metadata.
        table_.swap(newTable);

        capacity_ = oldCapacity;
        size_ = oldSize;
        tombstones_ = oldTombstones;

        throw;
    } 
}

// --------------------------------------------------
// ADD
// --------------------------------------------------
bool HashSet::Add(uint64_t key) {

    // Remove tombstones before performing Robin Hood
    // insertion. This also preserves duplicate detection.
    if (tombstones_ > 0) {

        Rehash(capacity_);
    }

    // Reject duplicate keys.
    if (Contains(key)) {

        return false;
    }

    // Grow before exceeding the maximum load factor.
    if (RequiresGrowth()) {

        if (capacity_ >
            std::numeric_limits<size_t>::max() / 2) {

            throw std::length_error(
                "HashSet capacity overflow."
            );
        }

        Rehash(capacity_ * 2);
    }

    InsertRobinHood(key);

    return true;
}

// --------------------------------------------------
// CONTAINS
// --------------------------------------------------
bool HashSet::Contains(uint64_t key) const {

    const uint64_t hash = Hash(key);

    const uint8_t fingerprint =
        Fingerprint(hash);

    const size_t home =
        static_cast<size_t>(hash % capacity_);

    for (size_t i = 0; i < capacity_; ++i) {

        const size_t index =
            ProbeIndex(home, i);

        const HashEntry& entry =
            table_[index];

        // An empty slot means the key was never inserted
        // further along this probe sequence.
        if (entry.state == EntryState::EMPTY) {

            return false;
        }

        if (entry.state == EntryState::DELETED) {

            continue;
        }

        // Fingerprint avoids unnecessary full-key comparisons.
        if (entry.fingerprint == fingerprint &&
            entry.key == key) {

            return true;
        }
    }

    return false;
}

// --------------------------------------------------
// REMOVE
// --------------------------------------------------
bool HashSet::Remove(uint64_t key) {

    const uint64_t hash = Hash(key);

    const uint8_t fingerprint =
        Fingerprint(hash);

    const size_t home =
        static_cast<size_t>(hash % capacity_);

    for (size_t i = 0; i < capacity_; ++i) {

        const size_t index =
            ProbeIndex(home, i);

        HashEntry& entry =
            table_[index];

        if (entry.state == EntryState::EMPTY) {

            return false;
        }

        if (entry.state == EntryState::DELETED) {

            continue;
        }

        if (entry.fingerprint == fingerprint &&
            entry.key == key) {

            entry.state = EntryState::DELETED;

            --size_;
            ++tombstones_;

            return true;
        }
    }

    return false;
}

// --------------------------------------------------
// CLEAR
// --------------------------------------------------
void HashSet::Clear() {

    table_.assign(capacity_, HashEntry{});

    size_ = 0;
    tombstones_ = 0;
}

// --------------------------------------------------
// STATISTICS
// --------------------------------------------------

size_t HashSet::GetSize() const {

    return size_;
}

size_t HashSet::GetCapacity() const {

    return capacity_;
}

size_t HashSet::GetTombstoneCount() const {

    return tombstones_;
}

double HashSet::GetLoadFactor() const {

    return static_cast<double>(size_) /
           static_cast<double>(capacity_);
}

// Returns average probe distance
size_t HashSet::GetMaxProbeDistance() const {

    size_t maximum = 0;

    for (const HashEntry& entry : table_) {

        if (entry.state == EntryState::OCCUPIED &&
            entry.probeCount > maximum) {

            maximum = entry.probeCount;
        }
    }

    return maximum;
}


double HashSet::GetAverageProbeDistance() const {

    // An empty HashSet has no probe distances to average.
    if (size_ == 0) {
        return 0.0;
    }

    // Use long double to reduce accumulation error
    // when summing probe distances.
    long double totalDistance = 0.0L;

    for (const HashEntry& entry : table_) {

        // Only occupied entries contribute to the average.
        if (entry.state == EntryState::OCCUPIED) {
            totalDistance += entry.probeCount;
        }
    }

    return static_cast<double>(
        totalDistance / static_cast<long double>(size_)
    );
} // end of GetAverageProbeDistance()


bool HashSet::IsEmpty() const {

    return size_ == 0;
}

// --------------------------------------------------
// DISPLAY
// --------------------------------------------------

void HashSet::Display() const {

    Display(std::cout);
}

void HashSet::Display(std::ostream& output) const {

    output << "HashSet Table: ";

    for (const HashEntry& entry : table_) {

        if (entry.state == EntryState::EMPTY) {

            output << "EMPTY ";

        } else if (entry.state == EntryState::DELETED) {

            output << "DELETED ";

        } else {

            output << entry.key
                   << "(" << entry.probeCount << ") ";
        }
    }

    output << "\nCapacity: " << capacity_
           << "\nElements: " << size_
           << "\nTombstones: " << tombstones_
           << "\nLoad factor: " << GetLoadFactor()
           << "\nMaximum probe distance: "
           << GetMaxProbeDistance()
           << '\n';
}
