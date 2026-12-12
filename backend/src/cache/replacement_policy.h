// replacement_policy.h
//  This is the abstraction that protects Cache from changes in replacement algorithms.


#pragma once

#include "cache_line.h"

#include <cstddef>
#include <vector>

class ReplacementPolicy {
public:
    virtual ~ReplacementPolicy() = default;

    virtual size_t selectVictim(
        const std::vector<CacheLine>& lines
    ) const = 0;

    virtual void onAccess(
        CacheLine& line,
        uint64_t timestamp
    ) const = 0;

    virtual const char* name() const = 0;
};
