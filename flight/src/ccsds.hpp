#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace cdh {

inline constexpr std::size_t kPrimaryHeaderSize = 6;

struct PrimaryHeader {
    std::uint8_t version{0};            // 3 bits
    bool is_telecommand{false};         // type bit: 1 = telecommand
    bool has_secondary_header{false};   // 1 bit
    std::uint16_t apid{0};              // 11 bits
    std::uint8_t sequence_flags{0};     // 2 bits
    std::uint16_t sequence_count{0};    // 14 bits
    std::uint16_t data_length{0};       // raw field: data field octets - 1

};

// Writes the 6-octet primary header, big-endian. Fields wider than their
// bit width are masked so they cannot corrupt neighbouring fields.
void encode_primary_header(const PrimaryHeader& header,
                           std::span<std::uint8_t, kPrimaryHeaderSize> out) noexcept;

// Decodes the primary header at the front of a complete packet and validates it
// against the packet size. Returns an empty optional if the packet is shorter than
// a header, the version is not 0, or the data length field does not match.
[[nodiscard]] std::optional<PrimaryHeader> decode_primary_header(
    std::span<const std::uint8_t> packet) noexcept;

}  // namespace cdh