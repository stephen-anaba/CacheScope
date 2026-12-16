// The parser is deliberately independent of SimulationManager. This follows the Single Responsibility Principle: parsing a trace should not execute a simulation.

#pragma once

#include "../cache/cache.h"

#include <cstdint>
#include <istream>
#include <stdexcept>
#include <string>
#include <vector>

// Represents one parsed memory operation from a trace file.
struct MemoryTraceEntry {
    uint64_t address;
    MemoryOperation operation;
};

// Provides information about a malformed trace entry.
class TraceParseError : public std::runtime_error {
private:
    size_t lineNumber_;

public:
    TraceParseError(
        size_t lineNumber,
        const std::string& message
    );

    // Returns the line containing the parsing error.
    size_t getLineNumber() const noexcept;
};

// Reads and validates memory-access trace files.
class TraceParser {
public:
    // Parses a trace file from disk.
    static std::vector<MemoryTraceEntry> parseFile(
        const std::string& filePath
    );

    // Parses an existing input stream.
    // This also makes the parser easy to test independently.
    static std::vector<MemoryTraceEntry> parse(
        std::istream& input
    );
};

