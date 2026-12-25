#include <gtest/gtest.h>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include "crc16.hpp"

TEST(Crc16CcittFalse, MatchesCatalogueCheckValue) {
    constexpr std::array<std::uint8_t, 9> input{'1','2','3','4','5','6','7','8','9'};
    EXPECT_EQ(cdh::crc16_ccitt_false(input), 0x29B1);
}

TEST(Crc16CcittFalse, EmptyInputReturnsInitialValue) {
    constexpr std::span<const std::uint8_t> input{};
    EXPECT_EQ(cdh::crc16_ccitt_false(input), 0xFFFF);
}

TEST(Crc16CcittFalse, SingleBitFlipChangesCrc) {
    std::array<std::uint8_t, 9> input{'1','2','3','4','5','6','7','8','9'};

    for (std::size_t byte_index = 0; byte_index < input.size(); ++byte_index) {
        for (int bit = 0; bit < 8; ++bit) {
            input[byte_index] ^= static_cast<std::uint8_t>(1U << bit);  // more advanced and correct version of this idea: input[byte_index] ^= 0x01;
            EXPECT_NE(cdh::crc16_ccitt_false(input), 0x29B1) << "byte " << byte_index << " bit " << bit;
            input[byte_index] ^= static_cast<std::uint8_t>(1U << bit);
        }
    }
}

TEST(Crc16CcittFalse, SingleByteMatchesReference) {
    constexpr std::array<std::uint8_t, 1> input{0xFF};
    EXPECT_EQ(cdh::crc16_ccitt_false(input), 0xFF00);
}