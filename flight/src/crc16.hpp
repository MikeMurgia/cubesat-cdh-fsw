#pragma once
#include <cstdint>
#include <span>

namespace cdh {

// CRC-16/CCITT-FALSE: width 16, poly 0x1021, init 0xFFFF,
// no input/output reflection, final XOR 0x0000. Check value: 0x29B1.
[[nodiscard]] std::uint16_t crc16_ccitt_false(std::span<const std::uint8_t> data) noexcept;

}  // namespace cdh