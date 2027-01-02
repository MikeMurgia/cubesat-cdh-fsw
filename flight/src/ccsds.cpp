#include "ccsds.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace cdh {

namespace {
// Field masks (how many bits each field may use)
constexpr std::uint16_t kVersionMask = 0x7;          // 3 bits
constexpr std::uint16_t kApidMask = 0x7FF;           // 11 bits
constexpr std::uint16_t kSequenceFlagsMask = 0x3;    // 2 bits
constexpr std::uint16_t kSequenceCountMask = 0x3FFF; // 14 bits

// Bit positions within each 16-bit word
constexpr unsigned kVersionShift = 13;
constexpr unsigned kTypeShift = 12;
constexpr unsigned kSecondaryHeaderShift = 11;
constexpr unsigned kSequenceFlagsShift = 14;
constexpr unsigned kBitsPerByte = 8;
constexpr std::uint16_t kLowByteMask = 0xFF;

// Byte offsets of the three 16-bit words within the header
constexpr std::size_t kWord1Offset = 0;
constexpr std::size_t kWord2Offset = 2;
constexpr std::size_t kWord3Offset = 4;

// Write a 16-bit word big-endian (high byte first) at a fixed offset
template <std::size_t Offset>
void put_be16(std::span<std::uint8_t, kPrimaryHeaderSize> out, std::uint16_t word) noexcept {
    static_assert(Offset + 1 < kPrimaryHeaderSize, "word must fit inside the header");
    out[Offset] = static_cast<std::uint8_t>(word >> kBitsPerByte);
    out[Offset + 1] = static_cast<std::uint8_t>(word & kLowByteMask);
}

// Read a 16-bit big-endian word at a fixed offset (caller has checked the size)
template <std::size_t Offset>
std::uint16_t get_be16(std::span<const std::uint8_t> packet) noexcept {
    const auto bytes = packet.subspan<Offset, 2>();
    return static_cast<std::uint16_t>((bytes[0] << kBitsPerByte) | bytes[1]);
}
}  // namespace

void encode_primary_header(const PrimaryHeader& header,
                           std::span<std::uint8_t, kPrimaryHeaderSize> out) noexcept {
    // Word 1: version (3) | type (1) | secondary header flag (1) | APID (11)
    const auto word1 = static_cast<std::uint16_t>(
        ((header.version & kVersionMask) << kVersionShift) |
        ((header.is_telecommand ? 1U : 0U) << kTypeShift) |
        ((header.has_secondary_header ? 1U : 0U) << kSecondaryHeaderShift) |
        (header.apid & kApidMask));

    // Word 2: sequence flags (2) | sequence count (14)
    const auto word2 = static_cast<std::uint16_t>(
        ((header.sequence_flags & kSequenceFlagsMask) << kSequenceFlagsShift) |
        (header.sequence_count & kSequenceCountMask));

    // Word 3: packet data length (16)
    const std::uint16_t word3 = header.data_length;

    put_be16<kWord1Offset>(out, word1);
    put_be16<kWord2Offset>(out, word2);
    put_be16<kWord3Offset>(out, word3);
}

std::optional<PrimaryHeader> decode_primary_header(std::span<const std::uint8_t> packet) noexcept {
    if (packet.size() < kPrimaryHeaderSize) {
        return std::nullopt;  // FSW-009
    }

    // Rebuild the three 16-bit words from big-endian bytes
    const std::uint16_t word1 = get_be16<kWord1Offset>(packet);
    const std::uint16_t word2 = get_be16<kWord2Offset>(packet);
    const std::uint16_t word3 = get_be16<kWord3Offset>(packet);

    // Shift each field down, then mask off its neighbours
    PrimaryHeader header;
    header.version = static_cast<std::uint8_t>((word1 >> kVersionShift) & kVersionMask);
    header.is_telecommand = ((word1 >> kTypeShift) & 1U) != 0;
    header.has_secondary_header = ((word1 >> kSecondaryHeaderShift) & 1U) != 0;
    header.apid = static_cast<std::uint16_t>(word1 & kApidMask);
    header.sequence_flags = static_cast<std::uint8_t>((word2 >> kSequenceFlagsShift) & kSequenceFlagsMask);
    header.sequence_count = static_cast<std::uint16_t>(word2 & kSequenceCountMask);
    header.data_length = word3;

    if (header.version != 0) {
        return std::nullopt;  // FSW-007
    }
    if (packet.size() != kPrimaryHeaderSize + header.data_length + 1U) {
        return std::nullopt;  // FSW-008
    }
    return header;
}

}  // namespace cdh