
#include "cache_set.h"

#include <stdexcept>
#include <utility>

CacheSet::CacheSet(
    size_t associativity,
    std::shared_ptr<ReplacementPolicy> policy
)
    : lines_(associativity),
      policy_(std::move(policy)) {

    // A cache set must contain at least one line and have a policy.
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
    // --------------------------------------------------
    // 1. Search for an existing cache line.
    // --------------------------------------------------

    for (size_t i = 0; i < lines_.size(); ++i) {
        if (lines_[i].matches(tag)) {

            // Update replacement metadata on a cache hit.
            policy_->onAccess(lines_[i], timestamp);

            // A write access marks the line as dirty.
            if (isWrite) {
                lines_[i].markDirty();
            }

            return {
                true,
                false,
                i,
                0,
                false
            };
        }
    }

    // --------------------------------------------------
    // 2. Look for an invalid cache line.
    // --------------------------------------------------

    for (size_t i = 0; i < lines_.size(); ++i) {
        if (!lines_[i].isValid()) {

            // Insert the requested block without eviction.
            lines_[i].insert(tag, timestamp);

            if (isWrite) {
                lines_[i].markDirty();
            }

            // Notify the replacement policy of the insertion.
            policy_->onInsert(lines_[i], timestamp);

            return {
                false,
                false,
                i,
                0,
                false
            };
        }
    }

    // --------------------------------------------------
    // 3. All lines are valid: select a replacement victim.
    // --------------------------------------------------

    const size_t victim =
        policy_->selectVictim(lines_);

    // Protect against invalid indices returned by a policy.
    if (victim >= lines_.size()) {
        throw std::out_of_range(
            "Replacement policy returned an invalid victim index."
        );
    }

    // Preserve the old line information before replacement.
    const uint64_t oldTag =
        lines_[victim].getTag();

    const bool oldDirty =
        lines_[victim].isDirty();

    // Replace the victim with the requested block.
    lines_[victim].insert(tag, timestamp);

    if (isWrite) {
        lines_[victim].markDirty();
    }

    // Notify the replacement policy about the new insertion.
    policy_->onInsert(lines_[victim], timestamp);

    return {
        false,
        true,
        victim,
        oldTag,
        oldDirty
    };
}

const std::vector<CacheLine>& CacheSet::getLines() const {
    return lines_;
}

void CacheSet::reset() {
    // Preserve associativity while recreating invalid cache lines.
    /*const size_t associativity = lines_.size();

    lines_.clear();
    lines_.resize(associativity);*/
    
    // Restore every cache line to its default invalid state.
    for (CacheLine& line : lines_) {
        line.invalidate();
    }
}


