#include "crc16.hpp"
#include <cstdint>
#include <span>

namespace cdh {

namespace {
constexpr std::uint16_t kInitialValue = 0xFFFF;
constexpr std::uint16_t kPolynomial   = 0x1021;
constexpr std::uint16_t kFinalXor     = 0x0000;
constexpr std::uint16_t kTopBit       = 0x8000;
constexpr int kBitsPerByte = 8;
}  // namespace

std::uint16_t crc16_ccitt_false(std::span<const std::uint8_t> data) noexcept {
    std::uint16_t crc = kInitialValue;                              // Step 1

    for (const std::uint8_t byte : data) {                          // Step 2
        crc = static_cast<std::uint16_t>(crc ^ (byte << kBitsPerByte));  // XOR the byte into the top 8 bits of crc

        for (int bit = 0; bit < kBitsPerByte; ++bit) {                      // Step 3
            const bool top_bit_set = (crc & kTopBit) != 0;          // check BEFORE shifting
            crc = static_cast<std::uint16_t>(crc << 1);
            if (top_bit_set) {
                crc = static_cast<std::uint16_t>(crc ^ kPolynomial);
            }
        }
    }

    return static_cast<std::uint16_t>(crc ^ kFinalXor);            // Step 4
}

}  // namespace cdh