#include <gtest/gtest.h>
#include <array>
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
    // code
}

TEST(Crc16CcittFalse, SingleByteMatchesReference) {
    //code
}