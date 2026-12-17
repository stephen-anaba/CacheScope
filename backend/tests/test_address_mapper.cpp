// test_address_mapper.cpp


#include <catch2/catch_test_macros.hpp>

#include "cache/address_mapper.h"

#include <cstdint>
#include <limits>
#include <stdexcept>

// --------------------------------------------------
// TEST CONFIGURATION
// --------------------------------------------------

// 1024-byte cache:
// 4-way associativity
// 16-byte blocks
// 16 cache sets
//
// Address decomposition:
// [ Tag: 56 bits ][ Index: 4 bits ][ Offset: 4 bits ]

static constexpr uint64_t CACHE_SIZE = 1024;
static constexpr uint64_t ASSOCIATIVITY = 4;
static constexpr uint64_t BLOCK_SIZE = 16;


// --------------------------------------------------
// INITIALIZATION
// --------------------------------------------------

TEST_CASE(
    "AddressMapper initializes with valid configuration",
    "[address-mapper]"
) {
    AddressMapper mapper(
        CACHE_SIZE,
        ASSOCIATIVITY,
        BLOCK_SIZE
    );

    REQUIRE(mapper.getCacheSize() == 1024);
    REQUIRE(mapper.getAssociativity() == 4);
    REQUIRE(mapper.getBlockSize() == 16);
    REQUIRE(mapper.getNumberOfSets() == 16);
}


// --------------------------------------------------
// NUMBER OF CACHE SETS
// --------------------------------------------------

TEST_CASE(
    "AddressMapper calculates the correct number of sets",
    "[address-mapper]"
) {
    SECTION("Direct-mapped cache") {
        AddressMapper mapper(1024, 1, 16);

        REQUIRE(mapper.getNumberOfSets() == 64);
    }

    SECTION("Four-way associative cache") {
        AddressMapper mapper(1024, 4, 16);

        REQUIRE(mapper.getNumberOfSets() == 16);
    }

    SECTION("Fully associative cache") {
        AddressMapper mapper(1024, 64, 16);

        REQUIRE(mapper.getNumberOfSets() == 1);
    }
}


// --------------------------------------------------
// BLOCK OFFSET
// --------------------------------------------------

TEST_CASE(
    "AddressMapper extracts the correct block offset",
    "[address-mapper]"
) {
    AddressMapper mapper(
        CACHE_SIZE,
        ASSOCIATIVITY,
        BLOCK_SIZE
    );

    SECTION("First address in a block") {
        const auto result = mapper.translate(0);

        REQUIRE(result.blockOffset == 0);
    }

    SECTION("Address within a block") {
        const auto result = mapper.translate(10);

        REQUIRE(result.blockOffset == 10);
    }

    SECTION("Last address in a block") {
        const auto result = mapper.translate(15);

        REQUIRE(result.blockOffset == 15);
    }

    SECTION("First address of the next block") {
        const auto result = mapper.translate(16);

        REQUIRE(result.blockOffset == 0);
    }
}


// --------------------------------------------------
// SET INDEX
// --------------------------------------------------

TEST_CASE(
    "AddressMapper extracts the correct set index",
    "[address-mapper]"
) {
    AddressMapper mapper(
        CACHE_SIZE,
        ASSOCIATIVITY,
        BLOCK_SIZE
    );

    SECTION("First cache set") {
        const auto result = mapper.translate(0);

        REQUIRE(result.setIndex == 0);
    }

    SECTION("Second cache set") {
        const auto result = mapper.translate(16);

        REQUIRE(result.setIndex == 1);
    }

    SECTION("Last cache set") {
        const auto result = mapper.translate(240);

        REQUIRE(result.setIndex == 15);
    }

    SECTION("Set index wraps around") {
        const auto result = mapper.translate(256);

        REQUIRE(result.setIndex == 0);
    }
}


// --------------------------------------------------
// TAG EXTRACTION
// --------------------------------------------------

TEST_CASE(
    "AddressMapper extracts the correct memory tag",
    "[address-mapper]"
) {
    AddressMapper mapper(
        CACHE_SIZE,
        ASSOCIATIVITY,
        BLOCK_SIZE
    );

    SECTION("Initial memory region") {
        const auto result = mapper.translate(0);

        REQUIRE(result.tag == 0);
    }

    SECTION("First address in the next tag region") {
        const auto result = mapper.translate(256);

        REQUIRE(result.tag == 1);
    }

    SECTION("Different memory regions have different tags") {
        const auto first = mapper.translate(0);
        const auto second = mapper.translate(4096);

        REQUIRE(first.tag != second.tag);
    }
}


// --------------------------------------------------
// COMPLETE ADDRESS DECOMPOSITION
// --------------------------------------------------

TEST_CASE(
    "AddressMapper correctly decomposes a complete address",
    "[address-mapper]"
) {
    AddressMapper mapper(
        CACHE_SIZE,
        ASSOCIATIVITY,
        BLOCK_SIZE
    );

    // 0xABC:
    // Tag          = 0xA
    // Set index    = 0xB
    // Block offset = 0xC

    const auto result = mapper.translate(0xABC);

    REQUIRE(result.tag == 0xA);
    REQUIRE(result.setIndex == 0xB);
    REQUIRE(result.blockOffset == 0xC);
}


// --------------------------------------------------
// ADDRESS BOUNDARIES
// --------------------------------------------------

TEST_CASE(
    "AddressMapper handles the maximum uint64 address",
    "[address-mapper]"
) {
    AddressMapper mapper(
        CACHE_SIZE,
        ASSOCIATIVITY,
        BLOCK_SIZE
    );

    const auto result = mapper.translate(
        std::numeric_limits<uint64_t>::max()
    );

    REQUIRE(result.tag == 0x00FFFFFFFFFFFFFFULL);
    REQUIRE(result.setIndex == 15);
    REQUIRE(result.blockOffset == 15);
}


// --------------------------------------------------
// INVALID ZERO CONFIGURATION
// --------------------------------------------------

TEST_CASE(
    "AddressMapper rejects zero configuration parameters",
    "[address-mapper]"
) {
    SECTION("Zero cache size") {
        REQUIRE_THROWS_AS(
            AddressMapper(0, 4, 16),
            std::invalid_argument
        );
    }

    SECTION("Zero associativity") {
        REQUIRE_THROWS_AS(
            AddressMapper(1024, 0, 16),
            std::invalid_argument
        );
    }

    SECTION("Zero block size") {
        REQUIRE_THROWS_AS(
            AddressMapper(1024, 4, 0),
            std::invalid_argument
        );
    }
}


// --------------------------------------------------
// POWER-OF-TWO VALIDATION
// --------------------------------------------------

TEST_CASE(
    "AddressMapper rejects invalid block sizes",
    "[address-mapper]"
) {
    REQUIRE_THROWS_AS(
        AddressMapper(1024, 1, 3),
        std::invalid_argument
    );

    REQUIRE_THROWS_AS(
        AddressMapper(1024, 1, 24),
        std::invalid_argument
    );
}

TEST_CASE(
    "AddressMapper rejects invalid associativity",
    "[address-mapper]"
) {
    REQUIRE_THROWS_AS(
        AddressMapper(1024, 3, 16),
        std::invalid_argument
    );

    REQUIRE_THROWS_AS(
        AddressMapper(1024, 6, 16),
        std::invalid_argument
    );
}


// --------------------------------------------------
// INTEGER OVERFLOW
// --------------------------------------------------

TEST_CASE(
    "AddressMapper rejects overflowing cache dimensions",
    "[address-mapper]"
) {
    const uint64_t largeBlockSize =
        uint64_t{1} << 63;

    REQUIRE_THROWS_AS(
        AddressMapper(
            1024,
            2,
            largeBlockSize
        ),
        std::overflow_error
    );
}


// --------------------------------------------------
// CACHE SIZE DIVISIBILITY
// --------------------------------------------------

TEST_CASE(
    "AddressMapper rejects incompatible cache dimensions",
    "[address-mapper]"
) {
    // One set requires:
    // 2 ways * 16 bytes = 32 bytes.
    // 100 is not divisible by 32.

    REQUIRE_THROWS_AS(
        AddressMapper(100, 2, 16),
        std::invalid_argument
    );
}


// --------------------------------------------------
// POWER-OF-TWO SET COUNT
// --------------------------------------------------

TEST_CASE(
    "AddressMapper rejects non-power-of-two set counts",
    "[address-mapper]"
) {
    // 96 / (1 * 16) = 6 sets.

    REQUIRE_THROWS_AS(
        AddressMapper(96, 1, 16),
        std::invalid_argument
    );
}


// --------------------------------------------------
// BIT CALCULATION
// --------------------------------------------------

TEST_CASE(
    "AddressMapper calculates bit widths correctly",
    "[address-mapper]"
) {
    REQUIRE(AddressMapper::calculateBits(1) == 0);
    REQUIRE(AddressMapper::calculateBits(2) == 1);
    REQUIRE(AddressMapper::calculateBits(4) == 2);
    REQUIRE(AddressMapper::calculateBits(8) == 3);
    REQUIRE(AddressMapper::calculateBits(16) == 4);
    REQUIRE(AddressMapper::calculateBits(64) == 6);
}
