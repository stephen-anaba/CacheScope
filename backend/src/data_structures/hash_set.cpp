#include "hash_set.h"

#include <functional>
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

uint64_t HashSet::Hash(uint64_t key) const {

    return static_cast<uint64_t>(
        std::hash<uint64_t>{}(key)
    );
}

uint8_t HashSet::Fingerprint(uint64_t hash) const {

    return static_cast<uint8_t>(
        (hash >> 57) & 0x7FULL
    );
}

size_t HashSet::ProbeIndex(
    size_t home,
    size_t distance
) const {

    return (home + distance) % capacity_;
}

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

    std::vector<HashEntry> oldTable =
        std::move(table_);

    table_.clear();

    capacity_ = newCapacity;
    size_ = 0;
    tombstones_ = 0;

    table_.resize(capacity_);

    for (const HashEntry& entry : oldTable) {

        if (entry.state == EntryState::OCCUPIED) {

            InsertRobinHood(entry.key);
        }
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
