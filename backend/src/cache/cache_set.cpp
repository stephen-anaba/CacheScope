
#include "cache_set.h"

#include <stdexcept>

CacheSet::CacheSet(
    size_t associativity,
    std::shared_ptr<ReplacementPolicy> policy
)
    : lines_(associativity),
      policy_(std::move(policy)) {

    if (associativity == 0 || !policy_) {
        throw std::invalid_argument(
            "Invalid cache set configuration."
        );
    }
}

CacheSetResult CacheSet::access(
    uint64_t tag,
    uint64_t timestamp,
    bool isWrite
) {
    // Search for an existing cache line.
    for (size_t i = 0; i < lines_.size(); ++i) {
        if (lines_[i].matches(tag)) {
            policy_->onAccess(lines_[i], timestamp);

            if (isWrite) {
                lines_[i].markDirty();
            }

            return {
                true, false, i, 0, false
            };
        }
    }

    // Search for an invalid cache line.
    for (size_t i = 0; i < lines_.size(); ++i) {
        if (!lines_[i].isValid()) {
            lines_[i].insert(tag, timestamp);

            if (isWrite) {
                lines_[i].markDirty();
            }

            return {
                false, false, i, 0, false
            };
        }
    }

    // All lines are valid: perform replacement.
    size_t victim = policy_->selectVictim(lines_);

    uint64_t oldTag = lines_[victim].getTag();
    bool oldDirty = lines_[victim].isDirty();

    lines_[victim].insert(tag, timestamp);

    if (isWrite) {
        lines_[victim].markDirty();
    }

    return {
        false, true, victim, oldTag, oldDirty
    };
}

const std::vector<CacheLine>& CacheSet::getLines() const {
    return lines_;
}
