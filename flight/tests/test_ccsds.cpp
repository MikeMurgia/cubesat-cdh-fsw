#include <gtest/gtest.h>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include "ccsds.hpp"

namespace {

// Known-answer header: telecommand, APID 0x123, unsegmented, count 5, 10 data octets.
constexpr std::array<std::uint8_t, cdh::kPrimaryHeaderSize> kKnownHeaderBytes{0x11, 0x23, 0xC0, 0x05, 0x00, 0x09};

cdh::PrimaryHeader known_header() {
    cdh::PrimaryHeader header;
    header.version = 0;
    header.is_telecommand = true;
    header.has_secondary_header = false;
    header.apid = 0x123;
    header.sequence_flags = 0b11;
    header.sequence_count = 5;
    header.data_length = 9;  // 10 data octets - 1
    return header;
}

// A complete packet: the known header followed by 10 data octets.
std::array<std::uint8_t, 16> known_packet() {
    std::array<std::uint8_t, 16> packet{};
    for (std::size_t i = 0; i < kKnownHeaderBytes.size(); ++i) {
        packet[i] = kKnownHeaderBytes[i];
    }
    return packet;
}

void expect_headers_equal(const cdh::PrimaryHeader& actual, const cdh::PrimaryHeader& expected) {
    EXPECT_EQ(actual.version, expected.version);
    EXPECT_EQ(actual.is_telecommand, expected.is_telecommand);
    EXPECT_EQ(actual.has_secondary_header, expected.has_secondary_header);
    EXPECT_EQ(actual.apid, expected.apid);
    EXPECT_EQ(actual.sequence_flags, expected.sequence_flags);
    EXPECT_EQ(actual.sequence_count, expected.sequence_count);
    EXPECT_EQ(actual.data_length, expected.data_length);
}

}  // namespace

// ICD-002, ICD-003, ICD-004
TEST(CcsdsPrimaryHeader, EncodesKnownHeader) {
    std::array<std::uint8_t, cdh::kPrimaryHeaderSize> out{};
    cdh::encode_primary_header(known_header(), out);
    EXPECT_EQ(out, kKnownHeaderBytes);
}

// ICD-002, ICD-003, ICD-004
TEST(CcsdsPrimaryHeader, DecodesKnownHeader) {
    const auto packet = known_packet();
    const auto decoded = cdh::decode_primary_header(packet);
    ASSERT_TRUE(decoded.has_value());
    expect_headers_equal(*decoded, known_header());
}

// ICD-002: maximum field values must not spill into neighbouring fields
TEST(CcsdsPrimaryHeader, MaxFieldValuesRoundTrip) {
    cdh::PrimaryHeader header;
    header.is_telecommand = false;
    header.has_secondary_header = true;
    header.apid = 0x7FF;             // all 11 bits set
    header.sequence_flags = 0b11;
    header.sequence_count = 0x3FFF;  // all 14 bits set
    header.data_length = 0;          // 1 data octet

    std::array<std::uint8_t, cdh::kPrimaryHeaderSize + 1> packet{};
    cdh::encode_primary_header(header, std::span<std::uint8_t, cdh::kPrimaryHeaderSize>(packet.data(), cdh::kPrimaryHeaderSize));

    const auto decoded = cdh::decode_primary_header(packet);
    ASSERT_TRUE(decoded.has_value());
    expect_headers_equal(*decoded, header);
}

// ICD-002: an out-of-range APID is masked and cannot corrupt the type or flag bits
TEST(CcsdsPrimaryHeader, OversizedApidIsMaskedNotSpilled) {
    cdh::PrimaryHeader header = known_header();
    header.apid = 0xFFFF;  // wider than 11 bits

    std::array<std::uint8_t, cdh::kPrimaryHeaderSize> out{};
    cdh::encode_primary_header(header, out);

    EXPECT_EQ(out[0] & 0xF8U, 0x10U);  // version 0, type 1, secondary header 0 unchanged
    EXPECT_EQ(out[0] & 0x07U, 0x07U);  // APID high bits = low 11 bits of 0xFFFF
    EXPECT_EQ(out[1], 0xFFU);
}

// FSW-007
TEST(CcsdsPrimaryHeader, RejectsNonZeroVersion) {
    auto packet = known_packet();
    packet[0] = static_cast<std::uint8_t>(packet[0] | 0x20U);  // version = 1
    EXPECT_FALSE(cdh::decode_primary_header(packet).has_value());
}

// FSW-008
TEST(CcsdsPrimaryHeader, RejectsPacketShorterThanLengthField) {
    const auto packet = known_packet();
    const std::span<const std::uint8_t> one_short(packet.data(), packet.size() - 1);
    EXPECT_FALSE(cdh::decode_primary_header(one_short).has_value());
}

// FSW-008
TEST(CcsdsPrimaryHeader, RejectsPacketLongerThanLengthField) {
    std::array<std::uint8_t, 17> packet{};
    for (std::size_t i = 0; i < kKnownHeaderBytes.size(); ++i) {
        packet[i] = kKnownHeaderBytes[i];
    }
    EXPECT_FALSE(cdh::decode_primary_header(packet).has_value());
}

// FSW-009
TEST(CcsdsPrimaryHeader, RejectsInputShorterThanHeader) {
    const std::array<std::uint8_t, 5> too_short{0x11, 0x23, 0xC0, 0x05, 0x00};
    EXPECT_FALSE(cdh::decode_primary_header(too_short).has_value());
}