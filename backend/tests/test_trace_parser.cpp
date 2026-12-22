// test_trace_parser.cpp


#include <catch2/catch_test_macros.hpp>

#include "utils/trace_parser.h"

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

// ==================================================
// 1. BASIC TRACE PARSING
// ==================================================

TEST_CASE("TraceParser parses a read operation",
          "[trace_parser][basic]") {

    std::istringstream input("R 0x1000");

    const auto entries = TraceParser::parse(input);

    REQUIRE(entries.size() == 1);
    REQUIRE(entries[0].address == 0x1000);
    REQUIRE(entries[0].operation == MemoryOperation::READ);
}

TEST_CASE("TraceParser parses a write operation",
          "[trace_parser][basic]") {

    std::istringstream input("W 0x2000");

    const auto entries = TraceParser::parse(input);

    REQUIRE(entries.size() == 1);
    REQUIRE(entries[0].address == 0x2000);
    REQUIRE(entries[0].operation == MemoryOperation::WRITE);
}

TEST_CASE("TraceParser parses multiple memory operations",
          "[trace_parser][basic]") {

    std::istringstream input(
        "R 0x1000\n"
        "W 0x2000\n"
        "R 0x3000\n"
    );

    const auto entries = TraceParser::parse(input);

    REQUIRE(entries.size() == 3);

    REQUIRE(entries[0].operation == MemoryOperation::READ);
    REQUIRE(entries[1].operation == MemoryOperation::WRITE);
    REQUIRE(entries[2].operation == MemoryOperation::READ);

    REQUIRE(entries[0].address == 0x1000);
    REQUIRE(entries[1].address == 0x2000);
    REQUIRE(entries[2].address == 0x3000);
}

// ==================================================
// 2. HEXADECIMAL ADDRESS HANDLING
// ==================================================

TEST_CASE("TraceParser accepts addresses without a prefix",
          "[trace_parser][address]") {

    std::istringstream input("R 1000");

    const auto entries = TraceParser::parse(input);

    REQUIRE(entries.size() == 1);
    REQUIRE(entries[0].address == 0x1000);
}

TEST_CASE("TraceParser accepts uppercase hexadecimal prefix",
          "[trace_parser][address]") {

    std::istringstream input("R 0XABCD");

    const auto entries = TraceParser::parse(input);

    REQUIRE(entries[0].address == 0xABCD);
}

TEST_CASE("TraceParser accepts uppercase hexadecimal digits",
          "[trace_parser][address]") {

    std::istringstream input("R 0xABCDEF");

    const auto entries = TraceParser::parse(input);

    REQUIRE(entries[0].address == 0xABCDEF);
}

TEST_CASE("TraceParser accepts zero address",
          "[trace_parser][address]") {

    std::istringstream input("R 0x0");

    const auto entries = TraceParser::parse(input);

    REQUIRE(entries[0].address == 0);
}

TEST_CASE("TraceParser accepts maximum uint64 address",
          "[trace_parser][address]") {

    std::istringstream input(
        "R 0xFFFFFFFFFFFFFFFF"
    );

    const auto entries = TraceParser::parse(input);

    REQUIRE(entries.size() == 1);
    REQUIRE(
        entries[0].address ==
        std::numeric_limits<uint64_t>::max()
    );
}

// ==================================================
// 3. WHITESPACE AND COMMENTS
// ==================================================

TEST_CASE("TraceParser ignores blank lines",
          "[trace_parser][format]") {

    std::istringstream input(
        "\n"
        "R 0x1000\n"
        "\n"
        "W 0x2000\n"
        "\n"
    );

    const auto entries = TraceParser::parse(input);

    REQUIRE(entries.size() == 2);
}

TEST_CASE("TraceParser ignores comment lines",
          "[trace_parser][format]") {

    std::istringstream input(
        "# Memory access trace\n"
        "R 0x1000\n"
        "# Another comment\n"
        "W 0x2000\n"
    );

    const auto entries = TraceParser::parse(input);

    REQUIRE(entries.size() == 2);
}

TEST_CASE("TraceParser ignores inline comments",
          "[trace_parser][format]") {

    std::istringstream input(
        "R 0x1000 # Read operation\n"
        "W 0x2000 # Write operation\n"
    );

    const auto entries = TraceParser::parse(input);

    REQUIRE(entries.size() == 2);
    REQUIRE(entries[0].address == 0x1000);
    REQUIRE(entries[1].address == 0x2000);
}

TEST_CASE("TraceParser accepts surrounding whitespace",
          "[trace_parser][format]") {

    std::istringstream input(
        "   R   0x1000   \n"
        "\tW\t0x2000\t\n"
    );

    const auto entries = TraceParser::parse(input);

    REQUIRE(entries.size() == 2);
}

// ==================================================
// 4. INVALID OPERATIONS
// ==================================================

TEST_CASE("TraceParser rejects invalid operation",
          "[trace_parser][validation]") {

    std::istringstream input("X 0x1000");

    REQUIRE_THROWS_AS(
        TraceParser::parse(input),
        TraceParseError
    );
}

TEST_CASE("TraceParser rejects lowercase operation",
          "[trace_parser][validation]") {

    std::istringstream input("r 0x1000");

    REQUIRE_THROWS_AS(
        TraceParser::parse(input),
        TraceParseError
    );
}

// ==================================================
// 5. INVALID ADDRESSES
// ==================================================

TEST_CASE("TraceParser rejects missing address",
          "[trace_parser][validation]") {

    std::istringstream input("R");

    REQUIRE_THROWS_AS(
        TraceParser::parse(input),
        TraceParseError
    );
}

TEST_CASE("TraceParser rejects empty hexadecimal address",
          "[trace_parser][validation]") {

    std::istringstream input("R 0x");

    REQUIRE_THROWS_AS(
        TraceParser::parse(input),
        TraceParseError
    );
}

TEST_CASE("TraceParser rejects invalid hexadecimal characters",
          "[trace_parser][validation]") {

    std::istringstream input("R 0x12G4");

    REQUIRE_THROWS_AS(
        TraceParser::parse(input),
        TraceParseError
    );
}

TEST_CASE("TraceParser rejects decimal overflow",
          "[trace_parser][validation]") {

    std::istringstream input(
        "R 0x10000000000000000"
    );

    REQUIRE_THROWS_AS(
        TraceParser::parse(input),
        TraceParseError
    );
}

// ==================================================
// 6. INVALID TRACE FORMATS
// ==================================================

TEST_CASE("TraceParser rejects additional tokens",
          "[trace_parser][validation]") {

    std::istringstream input(
        "R 0x1000 EXTRA"
    );

    REQUIRE_THROWS_AS(
        TraceParser::parse(input),
        TraceParseError
    );
}

TEST_CASE("TraceParser reports the correct error line",
          "[trace_parser][errors]") {

    std::istringstream input(
        "R 0x1000\n"
        "W 0x2000\n"
        "X 0x3000\n"
    );

    try {
        TraceParser::parse(input);
        FAIL("Expected TraceParseError.");
    }
    catch (const TraceParseError& error) {
        REQUIRE(error.getLineNumber() == 3);
    }
}

TEST_CASE("TraceParser includes line number in error message",
          "[trace_parser][errors]") {

    std::istringstream input(
        "R 0x1000\n"
        "R\n"
    );

    try {
        TraceParser::parse(input);
        FAIL("Expected TraceParseError.");
    }
    catch (const TraceParseError& error) {
        REQUIRE(
            std::string(error.what()).find("line 2") !=
            std::string::npos
        );
    }
}

// ==================================================
// 7. EMPTY TRACE FILES AND STREAMS
// ==================================================

TEST_CASE("TraceParser accepts an empty stream",
          "[trace_parser][empty]") {

    std::istringstream input("");

    const auto entries = TraceParser::parse(input);

    REQUIRE(entries.empty());
}

TEST_CASE("TraceParser accepts a comment-only stream",
          "[trace_parser][empty]") {

    std::istringstream input(
        "# First comment\n"
        "# Second comment\n"
    );

    const auto entries = TraceParser::parse(input);

    REQUIRE(entries.empty());
}

// ==================================================
// 8. FILE PARSING
// ==================================================

TEST_CASE("TraceParser parses an existing trace file",
          "[trace_parser][file]") {

    const std::filesystem::path filePath =
        std::filesystem::temp_directory_path() /
        "cachescope_trace_parser_test.trace";

    {
        std::ofstream file(filePath);

        REQUIRE(file.is_open());

        file << "R 0x1000\n";
        file << "W 0x2000\n";
    }

    const auto entries =
        TraceParser::parseFile(filePath.string());

    REQUIRE(entries.size() == 2);
    REQUIRE(entries[0].address == 0x1000);
    REQUIRE(entries[1].address == 0x2000);

    std::filesystem::remove(filePath);
}

TEST_CASE("TraceParser rejects a nonexistent trace file",
          "[trace_parser][file]") {

    REQUIRE_THROWS_AS(
        TraceParser::parseFile(
            "nonexistent_cachescope_trace.trace"
        ),
        std::runtime_error
    );
}

