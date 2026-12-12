
#pragma once

#include "replacement_policy.h"

#include <stdexcept>

class LRUPolicy : public ReplacementPolicy {
public:
    size_t selectVictim(
        const std::vector<CacheLine>& lines
    ) const override {
        if (lines.empty()) {
            throw std::runtime_error("No cache lines available.");
        }

        size_t victim = 0;

        for (size_t i = 1; i < lines.size(); ++i) {
            if (lines[i].getLastAccessTime() <
                lines[victim].getLastAccessTime()) {
                victim = i;
            }
        }

        return victim;
    }

    void onAccess(
        CacheLine& line,
        uint64_t timestamp
    ) const override {
        line.access(timestamp);
    }

    const char* name() const override {
        return "LRU";
    }
};
