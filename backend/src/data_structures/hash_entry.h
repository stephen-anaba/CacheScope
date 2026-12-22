#pragma once

#include <cstddef>
#include <cstdint>

#pragma once

#include <cstddef>
#include <cstdint>

// Represents the state of a hash-table slot.
enum class EntryState : uint8_t {
    EMPTY,
    OCCUPIED,
    DELETED
};

// Represents an individual hash-table entry.
struct HashEntry {
    uint64_t key = 0;

    // Seven-bit hash fingerprint.
    uint8_t fingerprint = 0;

    // Distance from the original hash position.
    size_t probeCount = 0;

    EntryState state = EntryState::EMPTY;
};
