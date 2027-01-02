#include <cstdint>
#include <functional>
#include <iomanip>
#include <iostream>

int main() {

    const uint64_t keys[] = {
        0, 1, 2, 10, 100, 1000,
        1000000, 0xFFFFFFFFULL,
        UINT64_MAX
    };

    for (uint64_t key : keys) {

        const uint64_t hash =
            std::hash<uint64_t>{}(key);

        const uint8_t fingerprint =
            static_cast<uint8_t>((hash >> 57) & 0x7FULL);

        std::cout
            << "Key: " << key
            << " | Hash: 0x"
            << std::hex << hash
            << " | Fingerprint: "
            << std::dec
            << static_cast<unsigned>(fingerprint)
            << '\n';
    }
}
