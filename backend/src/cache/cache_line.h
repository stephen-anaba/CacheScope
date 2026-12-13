// backend/src/cache/cache_line.h
// A cache line represents one memory block stored in the simulated cache.
//  Design decision: The line stores its own state, following the Information Expert principle.
// The timestamps will also support LRU and FIFO replacement policies.


#pragma once

#include <cstdint>

// Represents one cache line.
//
// A cache line stores the tag, validity state, dirty state,
// and replacement metadata required by LRU and FIFO.
class CacheLine {
private:
    uint64_t tag_;
    bool valid_;
    bool dirty_;

    // Used by LRU to track the most recent access.
    uint64_t lastAccessTime_;

    // Used by FIFO to track when the block was inserted.
    uint64_t insertionTime_;

public:
    // Initializes an empty and invalid cache line.
    CacheLine()
        : tag_(0),
          valid_(false),
          dirty_(false),
          lastAccessTime_(0),
          insertionTime_(0) {}

    // Returns whether this cache line contains a valid block.
    bool isValid() const {
        return valid_;
    }

    // Returns whether the cache line has been modified.
    bool isDirty() const {
        return dirty_;
    }

    // Returns the stored memory block tag.
    uint64_t getTag() const {
        return tag_;
    }

    // Returns the timestamp of the most recent access.
    uint64_t getLastAccessTime() const {
        return lastAccessTime_;
    }

    // Returns the timestamp of the original insertion.
    uint64_t getInsertionTime() const {
        return insertionTime_;
    }

    // Checks whether this line contains the requested tag.
    bool matches(uint64_t tag) const {
        return valid_ && tag_ == tag;
    }

    // Inserts a new block into this cache line.
    // Previous dirty state and replacement metadata are discarded.
    void insert(uint64_t tag, uint64_t timestamp) {
        tag_ = tag;
        valid_ = true;
        dirty_ = false;

        lastAccessTime_ = timestamp;
        insertionTime_ = timestamp;
    }

    // Updates the last-access timestamp.
    // Used by the LRU replacement policy.
    void access(uint64_t timestamp) {
        lastAccessTime_ = timestamp;
    }

    // Marks this cache line as modified.
    void markDirty() {
        dirty_ = true;
    }

    // Invalidates the cache line and clears its metadata.
    void invalidate() {
        tag_ = 0;
        valid_ = false;
        dirty_ = false;

        lastAccessTime_ = 0;
        insertionTime_ = 0;
    }
};

