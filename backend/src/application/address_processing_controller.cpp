
#include "address_processing_controller.h"

#include <stdexcept>

uint64_t AddressProcessingController::parseAddress(
    const std::string& hexAddress
) const {
    if (hexAddress.empty()) {
        throw std::invalid_argument(
            "Address cannot be empty."
        );
    }

    std::string value = hexAddress;

    if (value.size() >= 2 &&
        value[0] == '0' &&
        (value[1] == 'x' || value[1] == 'X')) {
        value.erase(0, 2);
    }

    if (value.empty()) {
        throw std::invalid_argument(
            "Invalid hexadecimal address."
        );
    }

    size_t processed = 0;

    uint64_t address = std::stoull(
        value,
        &processed,
        16
    );

    if (processed != value.size()) {
        throw std::invalid_argument(
            "Invalid hexadecimal address."
        );
    }

    return address;
}

