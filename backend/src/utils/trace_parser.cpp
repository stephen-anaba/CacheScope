
#include "trace_parser.h"

#include <charconv>
#include <fstream>
#include <sstream>
#include <system_error>
#include <utility>

TraceParseError::TraceParseError(
    size_t lineNumber,
    const std::string& message
)
    : std::runtime_error(
        "Trace error on line " +
        std::to_string(lineNumber) +
        ": " + message
    ),
      lineNumber_(lineNumber) {
}

size_t TraceParseError::getLineNumber() const noexcept {
    return lineNumber_;
}

std::vector<MemoryTraceEntry> TraceParser::parseFile(
    const std::string& filePath
) {
    // Open the requested trace file.
    std::ifstream file(filePath);

    if (!file.is_open()) {
        throw std::runtime_error(
            "Unable to open trace file: " + filePath
        );
    }

    // Delegate parsing to the stream-based implementation.
    return parse(file);
}

std::vector<MemoryTraceEntry> TraceParser::parse(
    std::istream& input
) {
    std::vector<MemoryTraceEntry> entries;

    std::string line;
    size_t lineNumber = 0;

    // Process the trace one line at a time.
    while (std::getline(input, line)) {
        ++lineNumber;

        // Remove comments.
        const size_t commentPosition = line.find('#');

        if (commentPosition != std::string::npos) {
            line.erase(commentPosition);
        }

        // Tokenize the remaining line.
        std::istringstream lineStream(line);

        std::string operationToken;
        std::string addressToken;
        std::string extraToken;

        // Ignore blank lines.
        if (!(lineStream >> operationToken)) {
            continue;
        }

        // Each entry must contain an operation and an address.
        if (!(lineStream >> addressToken)) {
            throw TraceParseError(
                lineNumber,
                "Missing memory address."
            );
        }

        // Reject unexpected additional fields.
        if (lineStream >> extraToken) {
            throw TraceParseError(
                lineNumber,
                "Unexpected additional token: " + extraToken
            );
        }

        // Validate the memory operation.
        MemoryOperation operation;

        if (operationToken == "R") {
            operation = MemoryOperation::READ;
        }
        else if (operationToken == "W") {
            operation = MemoryOperation::WRITE;
        }
        else {
            throw TraceParseError(
                lineNumber,
                "Invalid operation. Expected R or W."
            );
        }

        // Remove an optional hexadecimal prefix.
        if (addressToken.size() >= 2 &&
            addressToken[0] == '0' &&
            (addressToken[1] == 'x' ||
             addressToken[1] == 'X')) {

            addressToken.erase(0, 2);
        }

        // An address must contain at least one hexadecimal digit.
        if (addressToken.empty()) {
            throw TraceParseError(
                lineNumber,
                "Memory address cannot be empty."
            );
        }

        // Convert the hexadecimal address to uint64_t.
        uint64_t address = 0;

        const char* begin = addressToken.data();
        const char* end = begin + addressToken.size();

        const auto conversion = std::from_chars(
            begin,
            end,
            address,
            16
        );

        // Validate conversion errors and incomplete parsing.
        if (conversion.ec == std::errc::result_out_of_range) {
            throw TraceParseError(
                lineNumber,
                "Memory address exceeds the 64-bit address range."
            );
        }

        if (conversion.ec != std::errc{} ||
            conversion.ptr != end) {

            throw TraceParseError(
                lineNumber,
                "Invalid hexadecimal memory address: " +
                addressToken
            );
        }

        // Store the successfully parsed memory access.
        entries.push_back({
            address,
            operation
        });
    }

    // Detect file or stream reading errors.
    if (input.bad()) {
        throw std::runtime_error(
            "An error occurred while reading the trace."
        );
    }

    return entries;
}

/* Example Usage:
#include "utils/trace_parser.h"

#include <iostream>

int main() {
    try {
        // Load the trace file.
        const auto entries =
            TraceParser::parseFile("traces/example.trace");

        // Display the parsed operations.
        for (const MemoryTraceEntry& entry : entries) {
            std::cout
                << (entry.operation == MemoryOperation::READ
                    ? "READ "
                    : "WRITE ")
                << "0x" << std::hex << entry.address
                << '\n';
        }
    }
    catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }

    return 0;
} 

*/
