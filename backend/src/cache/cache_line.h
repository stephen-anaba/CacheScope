// backend/src/cache/cache_line.h
// A cache line represents one memory block stored in the simulated cache.
//  Design decision: The line stores its own state, following the Information Expert principle.
// The timestamps will also support LRU and FIFO replacement policies.

#pragma once

#include <cstdint>

class CacheLine {
private:
    uint64_t tag_;
    bool valid_;
    bool dirty_;

    uint64_t lastAccessTime_;
    uint64_t insertionTime_;

public:
    CacheLine()
        : tag_(0),
          valid_(false),
          dirty_(false),
          lastAccessTime_(0),
          insertionTime_(0) {}

    bool isValid() const {
        return valid_;
    }

    bool isDirty() const {
        return dirty_;
    }

    uint64_t getTag() const {
        return tag_;
    }

    uint64_t getLastAccessTime() const {
        return lastAccessTime_;
    }

    uint64_t getInsertionTime() const {
        return insertionTime_;
    }

    bool matches(uint64_t tag) const {
        return valid_ && tag_ == tag;
    }

    void insert(uint64_t tag, uint64_t timestamp) {
        tag_ = tag;
        valid_ = true;
        dirty_ = false;

        lastAccessTime_ = timestamp;
        insertionTime_ = timestamp;
    }

    void access(uint64_t timestamp) {
        lastAccessTime_ = timestamp;
    }

    void markDirty() {
        dirty_ = true;
    }

    void invalidate() {
        valid_ = false;
        dirty_ = false;
    }
};
