// cache.cpp


#include "cache.h"

#include <stdexcept>
#include <utility>

Cache::Cache(
    uint64_t cacheSize,
    uint64_t associativity,
    uint64_t blockSize,
    std::shared_ptr<ReplacementPolicy> policy
)
    : cacheSize_(cacheSize),
      associativity_(associativity),
      blockSize_(blockSize),
      timestamp_(0),
      addressMapper_(
          cacheSize,
          associativity,
          blockSize
      ),
      policy_(std::move(policy)) {

    if (!policy_) {
        throw std::invalid_argument(
            "Replacement policy cannot be null."
        );
    }

    sets_.reserve(addressMapper_.getNumberOfSets());

    for (uint64_t i = 0;
         i < addressMapper_.getNumberOfSets();
         ++i) {

        sets_.emplace_back(
            static_cast<size_t>(associativity_),
            policy_
        );
    }
}

CacheAccessResult Cache::access(
    uint64_t address,
    MemoryOperation operation
) {
    ++timestamp_;

    AddressComponents components =
        addressMapper_.translate(address);

    CacheSetResult result =
        sets_[components.setIndex].access(
            components.tag,
            timestamp_,
            operation == MemoryOperation::WRITE
        );

    return {
        result.hit,
        result.eviction,
        result.evictedDirty,
        address,
        components.tag,
        components.setIndex,
        components.blockOffset,
        result.way
    };
}

const std::vector<CacheSet>& Cache::getSets() const {
    return sets_;
}

const AddressMapper& Cache::getAddressMapper() const {
    return addressMapper_;
}

const ReplacementPolicy& Cache::getReplacementPolicy() const {
    return *policy_;
}
