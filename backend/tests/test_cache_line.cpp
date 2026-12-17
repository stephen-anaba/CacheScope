// test_cache_line.cpp


#include <catch2/catch_test_macros.hpp>

#include "cache/cache_line.h"

// --------------------------------------------------
// CACHE LINE INITIALIZATION
// --------------------------------------------------

TEST_CASE(
    "CacheLine initializes with an invalid state",
    "[cache-line]"
) {
    CacheLine line;

    REQUIRE_FALSE(line.isValid());
    REQUIRE_FALSE(line.isDirty());

    REQUIRE(line.getTag() == 0);
    REQUIRE(line.getLastAccessTime() == 0);
    REQUIRE(line.getInsertionTime() == 0);
}


// --------------------------------------------------
// CACHE LINE INSERTION
// --------------------------------------------------

TEST_CASE(
    "CacheLine stores inserted block information",
    "[cache-line]"
) {
    CacheLine line;

    line.insert(42, 10);

    REQUIRE(line.isValid());
    REQUIRE_FALSE(line.isDirty());

    REQUIRE(line.getTag() == 42);
    REQUIRE(line.getLastAccessTime() == 10);
    REQUIRE(line.getInsertionTime() == 10);
}


// --------------------------------------------------
// DIRTY STATE
// --------------------------------------------------

TEST_CASE(
    "CacheLine can be marked dirty",
    "[cache-line]"
) {
    CacheLine line;

    line.insert(100, 5);
    line.markDirty();

    REQUIRE(line.isValid());
    REQUIRE(line.isDirty());
}


// --------------------------------------------------
// ACCESS TIMESTAMP
// --------------------------------------------------

TEST_CASE(
    "CacheLine updates its last access timestamp",
    "[cache-line]"
) {
    CacheLine line;

    line.insert(20, 1);
    line.access(15);

    REQUIRE(line.getLastAccessTime() == 15);

    // FIFO insertion time must remain unchanged.
    REQUIRE(line.getInsertionTime() == 1);
}


// --------------------------------------------------
// INVALIDATION
// --------------------------------------------------

TEST_CASE(
    "CacheLine invalidation restores its initial state",
    "[cache-line]"
) {
    CacheLine line;

    line.insert(50, 10);
    line.markDirty();

    line.invalidate();

    REQUIRE_FALSE(line.isValid());
    REQUIRE_FALSE(line.isDirty());

    REQUIRE(line.getTag() == 0);
    REQUIRE(line.getLastAccessTime() == 0);
    REQUIRE(line.getInsertionTime() == 0);
}

