// backend/src/cache/address_mapper.h
// Responsibilities:
//  Responsibilities:
// Calculate tag.
// Calculate set index.
// Calculate block offset.
// Validate cache configuration.


#pragma once

#include <cstdint>
#include <limits>
#include <stdexcept>

// Represents the three components of a translated memory address.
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

    // Number of bits allocated to the block offset and set index.
    unsigned offsetBits_;
    unsigned indexBits_;

    // Checks whether a positive integer is a power of two.
    static bool isPowerOfTwo(uint64_t value) {
        return value != 0 &&
               (value & (value - 1)) == 0;
    }

public:
    // Initializes the mapper and validates the cache configuration.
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

        // Bit-based address decomposition requires power-of-two
        // block sizes and associativity.
        if (!isPowerOfTwo(blockSize) ||
            !isPowerOfTwo(associativity)) {

            throw std::invalid_argument(
                "Block size and associativity must be powers of two."
            );
        }

        // Prevent overflow in the associativity * blockSize product.
        if (associativity >
            std::numeric_limits<uint64_t>::max() / blockSize) {

            throw std::overflow_error(
                "Cache configuration dimensions overflow."
            );
        }

        const uint64_t bytesPerSet =
            associativity * blockSize;

        // Cache size must be divisible by the size of one set.
        if (cacheSize % bytesPerSet != 0) {
            throw std::invalid_argument(
                "Invalid cache configuration."
            );
        }

        const uint64_t calculatedSets =
            cacheSize / bytesPerSet;

        // The bit-mask indexing approach requires a power-of-two
        // number of sets.
        if (!isPowerOfTwo(calculatedSets)) {
            throw std::invalid_argument(
                "Number of cache sets must be a power of two."
            );
        }

        // Store the validated configuration.
        cacheSize_ = cacheSize;
        associativity_ = associativity;
        blockSize_ = blockSize;
        numberOfSets_ = calculatedSets;

        // Calculate the address bit allocation.
        offsetBits_ = calculateBits(blockSize_);
        indexBits_ = calculateBits(numberOfSets_);

        // The combined offset and index must fit in a 64-bit address.
        if (offsetBits_ + indexBits_ >= 64) {
            throw std::invalid_argument(
                "Cache configuration exceeds supported address width."
            );
        }
    }

    // Decomposes a memory address into tag, set index, and offset.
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

    // Returns the number of cache sets.
    uint64_t getNumberOfSets() const {
        return numberOfSets_;
    }

    // Returns the configured block size.
    uint64_t getBlockSize() const {
        return blockSize_;
    }

    // Returns the configured associativity.
    uint64_t getAssociativity() const {
        return associativity_;
    }

    // Returns the configured cache size.
    uint64_t getCacheSize() const {
        return cacheSize_;
    }

    // Calculates the number of bits required to represent
    // the positions of a power-of-two quantity.
    static unsigned calculateBits(uint64_t value) {
        unsigned bits = 0;

        while (value > 1) {
            value >>= 1;
            ++bits;
        }

        return bits;
    }
};

