#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "ccsds.hpp"
#include "command.hpp"
#include "crc16.hpp"

namespace {

using cdh::CommandDispatcher;
using cdh::RejectReason;

// Builds a well-formed command packet per ICD-005: header, opcode, args, CRC-16.
// Test helpers may allocate; flight code may not.
std::vector<std::uint8_t> build_command(std::uint8_t opcode,
                                        std::vector<std::uint8_t> args = {},
                                        std::uint16_t apid = cdh::kCdhApid,
                                        bool is_telecommand = true) {
    const std::size_t data_field_size = 1 + args.size() + cdh::kCrcSize;

    cdh::PrimaryHeader header;
    header.is_telecommand = is_telecommand;
    header.apid = apid;
    header.sequence_flags = 0b11;
    header.data_length = static_cast<std::uint16_t>(data_field_size - 1);

    std::vector<std::uint8_t> packet(cdh::kPrimaryHeaderSize + data_field_size);
    cdh::encode_primary_header(header, std::span<std::uint8_t, cdh::kPrimaryHeaderSize>(packet.data(), cdh::kPrimaryHeaderSize));
    packet[cdh::kOpcodeOffset] = opcode;
    for (std::size_t i = 0; i < args.size(); ++i) {
        packet[cdh::kOpcodeOffset + 1 + i] = args[i];
    }

    const std::size_t crc_offset = packet.size() - cdh::kCrcSize;
    const std::uint16_t crc = cdh::crc16_ccitt_false(std::span<const std::uint8_t>(packet.data(), crc_offset));
    packet[crc_offset] = static_cast<std::uint8_t>(crc >> 8U);
    packet[crc_offset + 1] = static_cast<std::uint8_t>(crc & 0xFFU);
    return packet;
}

constexpr auto kNoop = static_cast<std::uint8_t>(cdh::Opcode::Noop);
constexpr auto kResetCounters = static_cast<std::uint8_t>(cdh::Opcode::ResetCounters);
constexpr auto kSetHkPeriod = static_cast<std::uint8_t>(cdh::Opcode::SetHkPeriod);

// Receive one packet and process it.
void send(CommandDispatcher& dispatcher, const std::vector<std::uint8_t>& packet) {
    ASSERT_TRUE(dispatcher.receive(packet));
    ASSERT_TRUE(dispatcher.process_next());
}

void expect_rejected_once(const CommandDispatcher& dispatcher, RejectReason reason) {
    EXPECT_EQ(dispatcher.accepted_count(), 0U);
    EXPECT_EQ(dispatcher.rejected_count(), 1U);
    EXPECT_EQ(dispatcher.last_reject_reason(), reason);
}

}  // namespace

// --- Accepted commands ---

// ICD-005, ICD-006, ICD-007, FSW-012: independent known-answer packet (bytes computed outside this code)
TEST(CommandDispatcher, AcceptsKnownNoopPacket) {
    CommandDispatcher dispatcher;
    const std::vector<std::uint8_t> packet{0x11, 0x00, 0xC0, 0x00, 0x00, 0x02, 0x01, 0x3B, 0x2F};
    send(dispatcher, packet);
    EXPECT_EQ(dispatcher.accepted_count(), 1U);
    EXPECT_EQ(dispatcher.rejected_count(), 0U);
    EXPECT_EQ(dispatcher.last_reject_reason(), RejectReason::None);
}

// FSW-013
TEST(CommandDispatcher, SetHkPeriodStoresValueAtBothLimits) {
    CommandDispatcher dispatcher;
    send(dispatcher, build_command(kSetHkPeriod, {cdh::kMinHkPeriodSeconds}));
    EXPECT_EQ(dispatcher.hk_period_seconds(), cdh::kMinHkPeriodSeconds);
    send(dispatcher, build_command(kSetHkPeriod, {cdh::kMaxHkPeriodSeconds}));
    EXPECT_EQ(dispatcher.hk_period_seconds(), cdh::kMaxHkPeriodSeconds);
    EXPECT_EQ(dispatcher.accepted_count(), 2U);
}

// FSW-003 (system level): queued commands execute in the order received
TEST(CommandDispatcher, ExecutesQueuedCommandsInOrder) {
    CommandDispatcher dispatcher;
    ASSERT_TRUE(dispatcher.receive(build_command(kSetHkPeriod, {5})));
    ASSERT_TRUE(dispatcher.receive(build_command(kSetHkPeriod, {7})));
    ASSERT_TRUE(dispatcher.process_next());
    EXPECT_EQ(dispatcher.hk_period_seconds(), 5);
    ASSERT_TRUE(dispatcher.process_next());
    EXPECT_EQ(dispatcher.hk_period_seconds(), 7);
}

// FSW-014
TEST(CommandDispatcher, ResetCountersZeroesAllCountersAndIsNotCounted) {
    CommandDispatcher dispatcher;
    send(dispatcher, build_command(kNoop));                       // accepted = 1
    send(dispatcher, build_command(0x7F));                        // rejected = 1
    for (std::size_t i = 0; i < cdh::kCommandQueueCapacity; ++i) {
        ASSERT_TRUE(dispatcher.receive(build_command(kNoop)));
    }
    EXPECT_FALSE(dispatcher.receive(build_command(kNoop)));       // overflow = 1
    for (std::size_t i = 0; i < cdh::kCommandQueueCapacity; ++i) {
        ASSERT_TRUE(dispatcher.process_next());                   // accepted = 9
    }
    ASSERT_EQ(dispatcher.accepted_count(), 9U);
    ASSERT_EQ(dispatcher.rejected_count(), 1U);
    ASSERT_EQ(dispatcher.overflow_count(), 1U);

    send(dispatcher, build_command(kResetCounters));

    EXPECT_EQ(dispatcher.accepted_count(), 0U);
    EXPECT_EQ(dispatcher.rejected_count(), 0U);
    EXPECT_EQ(dispatcher.overflow_count(), 0U);
    EXPECT_EQ(dispatcher.last_reject_reason(), RejectReason::None);
}

// --- Rejected commands: each test proves its specific check by asserting the reason ---

// FSW-002: corrupted command is discarded WITHOUT executing
TEST(CommandDispatcher, RejectsCrcMismatchWithoutExecuting) {
    CommandDispatcher dispatcher;
    auto packet = build_command(kSetHkPeriod, {30});
    packet.back() ^= 0x01U;  // corrupt the CRC trailer
    send(dispatcher, packet);
    expect_rejected_once(dispatcher, RejectReason::CrcMismatch);
    EXPECT_EQ(dispatcher.hk_period_seconds(), cdh::kDefaultHkPeriodSeconds);
}

// FSW-002: a corrupted data bit (not the trailer) is also caught
TEST(CommandDispatcher, RejectsCorruptedArgumentByte) {
    CommandDispatcher dispatcher;
    auto packet = build_command(kSetHkPeriod, {30});
    packet[cdh::kOpcodeOffset + 1] ^= 0x04U;  // 30 -> 26, CRC no longer matches
    send(dispatcher, packet);
    expect_rejected_once(dispatcher, RejectReason::CrcMismatch);
    EXPECT_EQ(dispatcher.hk_period_seconds(), cdh::kDefaultHkPeriodSeconds);
}

// FSW-010, FSW-007
TEST(CommandDispatcher, RejectsInvalidHeader) {
    CommandDispatcher dispatcher;
    auto packet = build_command(kNoop);
    packet[0] |= 0x20U;  // version = 1
    send(dispatcher, packet);
    expect_rejected_once(dispatcher, RejectReason::InvalidHeader);
}

// FSW-010: header valid but too short to hold an opcode and CRC
TEST(CommandDispatcher, RejectsPacketTooShortForOpcodeAndCrc) {
    CommandDispatcher dispatcher;
    const std::vector<std::uint8_t> packet{0x11, 0x00, 0xC0, 0x00, 0x00, 0x00, 0x01};  // 1 data octet
    send(dispatcher, packet);
    expect_rejected_once(dispatcher, RejectReason::TooShort);
}

// FSW-010, ICD-005
TEST(CommandDispatcher, RejectsPacketLongerThanMaximumAtReceive) {
    CommandDispatcher dispatcher;
    const std::vector<std::uint8_t> packet(cdh::kMaxCommandPacketSize + 1, 0x00);
    EXPECT_FALSE(dispatcher.receive(packet));
    expect_rejected_once(dispatcher, RejectReason::TooLong);
    EXPECT_FALSE(dispatcher.process_next());  // nothing was queued
}

// FSW-010, ICD-006
TEST(CommandDispatcher, RejectsTelemetryTypePacket) {
    CommandDispatcher dispatcher;
    send(dispatcher, build_command(kNoop, {}, cdh::kCdhApid, false));
    expect_rejected_once(dispatcher, RejectReason::NotTelecommand);
}

// FSW-010, ICD-006
TEST(CommandDispatcher, RejectsWrongApid) {
    CommandDispatcher dispatcher;
    send(dispatcher, build_command(kNoop, {}, cdh::kCdhApid + 1));
    expect_rejected_once(dispatcher, RejectReason::WrongApid);
}

// FSW-010, ICD-007
TEST(CommandDispatcher, RejectsUnknownOpcode) {
    CommandDispatcher dispatcher;
    send(dispatcher, build_command(0x7F));
    expect_rejected_once(dispatcher, RejectReason::UnknownOpcode);
}

// FSW-010, ICD-007
TEST(CommandDispatcher, RejectsHkPeriodOutsideRange) {
    for (const std::uint8_t value : {static_cast<std::uint8_t>(cdh::kMinHkPeriodSeconds - 1),
                                     static_cast<std::uint8_t>(cdh::kMaxHkPeriodSeconds + 1)}) {
        CommandDispatcher dispatcher;
        send(dispatcher, build_command(kSetHkPeriod, {value}));
        expect_rejected_once(dispatcher, RejectReason::InvalidArguments);
        EXPECT_EQ(dispatcher.hk_period_seconds(), cdh::kDefaultHkPeriodSeconds) << "value " << static_cast<int>(value);
    }
}

// FSW-010, ICD-007
TEST(CommandDispatcher, RejectsWrongArgumentCount) {
    CommandDispatcher noop_with_arg;
    send(noop_with_arg, build_command(kNoop, {1}));
    expect_rejected_once(noop_with_arg, RejectReason::InvalidArguments);

    CommandDispatcher reset_with_arg;
    send(reset_with_arg, build_command(kResetCounters, {1}));
    expect_rejected_once(reset_with_arg, RejectReason::InvalidArguments);

    CommandDispatcher hk_without_arg;
    send(hk_without_arg, build_command(kSetHkPeriod));
    expect_rejected_once(hk_without_arg, RejectReason::InvalidArguments);

    CommandDispatcher hk_with_two_args;
    send(hk_with_two_args, build_command(kSetHkPeriod, {10, 10}));
    expect_rejected_once(hk_with_two_args, RejectReason::InvalidArguments);
}

// FSW-004 (system level)
TEST(CommandDispatcher, CountsOverflowWhenQueueFull) {
    CommandDispatcher dispatcher;
    for (std::size_t i = 0; i < cdh::kCommandQueueCapacity; ++i) {
        ASSERT_TRUE(dispatcher.receive(build_command(kNoop)));
    }
    EXPECT_FALSE(dispatcher.receive(build_command(kNoop)));
    EXPECT_EQ(dispatcher.overflow_count(), 1U);
    EXPECT_EQ(dispatcher.rejected_count(), 0U);  // overflow is counted separately (DEC-017)
}

// FSW-005 (system level)
TEST(CommandDispatcher, ProcessNextOnEmptyQueueReturnsFalse) {
    CommandDispatcher dispatcher;
    EXPECT_FALSE(dispatcher.process_next());
    EXPECT_EQ(dispatcher.accepted_count(), 0U);
    EXPECT_EQ(dispatcher.rejected_count(), 0U);
}

// A rejected command does not block the commands queued behind it
TEST(CommandDispatcher, RejectionDoesNotBlockLaterCommands) {
    CommandDispatcher dispatcher;
    ASSERT_TRUE(dispatcher.receive(build_command(0x7F)));
    ASSERT_TRUE(dispatcher.receive(build_command(kNoop)));
    ASSERT_TRUE(dispatcher.process_next());
    ASSERT_TRUE(dispatcher.process_next());
    EXPECT_EQ(dispatcher.rejected_count(), 1U);
    EXPECT_EQ(dispatcher.accepted_count(), 1U);
}