// backend/src/cache/address_mapper.h
// Responsibilities:
//  Responsibilities:
// Calculate tag.
// Calculate set index.
// Calculate block offset.
// Validate cache configuration.


#pragma once

#include <cstdint>
#include <stdexcept>

struct AddressComponents {
    uint64_t tag;
    uint64_t setIndex;
    uint64_t blockOffset;
};

class AddressMapper {
private:
    uint64_t cacheSize_;
    uint64_t associativity_;
    uint64_t blockSize_;

    uint64_t numberOfSets_;

    unsigned offsetBits_;
    unsigned indexBits_;

public:
    AddressMapper(
        uint64_t cacheSize,
        uint64_t associativity,
        uint64_t blockSize
    ) {
        if (cacheSize == 0 ||
            associativity == 0 ||
            blockSize == 0) {
            throw std::invalid_argument(
                "Cache parameters must be positive."
            );
        }

        if ((blockSize & (blockSize - 1)) != 0 ||
            (associativity & (associativity - 1)) != 0) {
            throw std::invalid_argument(
                "Block size and associativity must be powers of two."
            );
        }

        if (cacheSize % (associativity * blockSize) != 0) {
            throw std::invalid_argument(
                "Invalid cache configuration."
            );
        }

        cacheSize_ = cacheSize;
        associativity_ = associativity;
        blockSize_ = blockSize;

        numberOfSets_ =
            cacheSize_ / (associativity_ * blockSize_);

        offsetBits_ = calculateBits(blockSize_);
        indexBits_ = calculateBits(numberOfSets_);
    }

    AddressComponents translate(uint64_t address) const {
        const uint64_t offsetMask = blockSize_ - 1;
        const uint64_t indexMask = numberOfSets_ - 1;

        AddressComponents result{};

        result.blockOffset = address & offsetMask;

        result.setIndex =
            (address >> offsetBits_) & indexMask;

        result.tag =
            address >> (offsetBits_ + indexBits_);

        return result;
    }

    uint64_t getNumberOfSets() const {
        return numberOfSets_;
    }

    uint64_t getBlockSize() const {
        return blockSize_;
    }

    static unsigned calculateBits(uint64_t value) {
        unsigned bits = 0;

        while (value > 1) {
            value >>= 1;
            ++bits;
        }

        return bits;
    }
};
