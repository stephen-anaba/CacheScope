// cache.cpp


#include "cache.h"

#include <limits>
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

    // Ensure a replacement policy has been provided.
    if (!policy_) {
        throw std::invalid_argument(
            "Replacement policy cannot be null."
        );
    }

    // Validate the basic cache dimensions.
    if (cacheSize_ == 0 ||
        associativity_ == 0 ||
        blockSize_ == 0) {

        throw std::invalid_argument(
            "Cache dimensions must be greater than zero."
        );
    }

    // Obtain the number of sets calculated by AddressMapper.
    const uint64_t numberOfSets =
        addressMapper_.getNumberOfSets();

    if (numberOfSets == 0) {
        throw std::invalid_argument(
            "Cache must contain at least one set."
        );
    }

    // Ensure the number of sets can be represented by size_t.
    if (numberOfSets >
        static_cast<uint64_t>(
            std::numeric_limits<size_t>::max()
        )) {

        throw std::length_error(
            "Number of cache sets exceeds supported size."
        );
    }

    // Reserve memory for the cache sets.
    sets_.reserve(static_cast<size_t>(numberOfSets));

    // Initialize every set with the configured associativity.
    for (uint64_t i = 0; i < numberOfSets; ++i) {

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
    // Prevent logical timestamp overflow.
    if (timestamp_ == std::numeric_limits<uint64_t>::max()) {
        throw std::overflow_error(
            "Cache access timestamp overflow."
        );
    }

    // Increment the timestamp for this memory access.
    ++timestamp_;

    // Translate the memory address into tag, set index,
    // and block offset components.
    const AddressComponents components =
        addressMapper_.translate(address);

    // Validate the calculated set index.
    if (components.setIndex >= sets_.size()) {
        throw std::out_of_range(
            "Address mapper produced an invalid set index."
        );
    }

    // Determine whether the operation is a write.
    const bool isWrite =
        operation == MemoryOperation::WRITE;

    // Delegate the actual cache lookup and update to CacheSet.
    const CacheSetResult result =
        sets_[static_cast<size_t>(components.setIndex)].access(
            components.tag,
            timestamp_,
            isWrite
        );

    // Return a complete description of the cache access.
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

// Postcondition: restore every line to its default state.
// Reset operation should avoid division by zero when 
// calculating hit & miss rates.
void Cache::reset() {
    // Reset every cache set.
    for (CacheSet& set : sets_) {
        set.reset();
    }

    // Restart the logical access counter.
    timestamp_ = 0;
}

