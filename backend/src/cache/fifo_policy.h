
#pragma once

#include "replacement_policy.h"

#include <stdexcept>

class FIFOPolicy : public ReplacementPolicy {
public:
    size_t selectVictim(
        const std::vector<CacheLine>& lines
    ) const override {
        if (lines.empty()) {
            throw std::runtime_error("No cache lines available.");
        }

        size_t victim = 0;

        for (size_t i = 1; i < lines.size(); ++i) {
            if (lines[i].getInsertionTime() <
                lines[victim].getInsertionTime()) {
                victim = i;
            }
        }

        return victim;
    }

    void onAccess(
        CacheLine&,
        uint64_t
    ) const override {
        // FIFO does not update insertion order on access.
    }

    const char* name() const override {
        return "FIFO";
    }
};
