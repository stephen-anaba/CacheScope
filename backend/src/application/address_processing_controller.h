// This controller handles the submitAddress() system event.
// It validates hexadecimal input and converts it into a 64-bit address

#pragma once

#include <cstdint>
#include <string>

class AddressProcessingController {
public:
    uint64_t parseAddress(const std::string& hexAddress) const;
};


