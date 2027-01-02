#include "command.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

#include "ccsds.hpp"
#include "crc16.hpp"

namespace cdh {

namespace {
constexpr unsigned kBitsPerByte = 8;
constexpr std::size_t kHkPeriodArgSize = 1;
}  // namespace

bool CommandDispatcher::receive(std::span<const std::uint8_t> packet) noexcept {
    if (packet.size() > kMaxCommandPacketSize) {
        reject(RejectReason::TooLong);
        return false;
    }
    CommandPacket slot;
    std::copy(packet.begin(), packet.end(), slot.bytes.begin());
    slot.length = packet.size();
    return queue_.push(slot);
}

bool CommandDispatcher::process_next() noexcept {
    const std::optional<CommandPacket> next = queue_.pop();
    if (!next.has_value()) {
        return false;
    }
    const std::span<const std::uint8_t> packet(next->bytes.data(), next->length);
    const RejectReason reason = validate_and_execute(packet);
    if (reason != RejectReason::None) {
        reject(reason);
    }
    return true;
}

RejectReason CommandDispatcher::validate_and_execute(std::span<const std::uint8_t> packet) noexcept {
    const std::optional<PrimaryHeader> header = decode_primary_header(packet);
    if (!header.has_value()) {
        return RejectReason::InvalidHeader;
    }
    if (packet.size() < kMinCommandPacketSize) {
        return RejectReason::TooShort;
    }

    const std::size_t crc_offset = packet.size() - kCrcSize;
    const auto received_crc = static_cast<std::uint16_t>(
        (packet[crc_offset] << kBitsPerByte) | packet[crc_offset + 1]);
    if (crc16_ccitt_false(packet.first(crc_offset)) != received_crc) {
        return RejectReason::CrcMismatch;
    }
    if (!header->is_telecommand) {
        return RejectReason::NotTelecommand;
    }
    if (header->apid != kCdhApid) {
        return RejectReason::WrongApid;
    }

    const std::uint8_t opcode = packet[kOpcodeOffset];
    const std::span<const std::uint8_t> args = packet.subspan(kOpcodeOffset + 1, crc_offset - kOpcodeOffset - 1);

    switch (static_cast<Opcode>(opcode)) {
        case Opcode::Noop:
            if (!args.empty()) {
                return RejectReason::InvalidArguments;
            }
            ++accepted_;
            return RejectReason::None;
        case Opcode::ResetCounters:
            if (!args.empty()) {
                return RejectReason::InvalidArguments;
            }
            reset_counters();  // the reset itself is not counted (DEC-023)
            return RejectReason::None;
        case Opcode::SetHkPeriod: {
            if (args.size() != kHkPeriodArgSize || args[0] < kMinHkPeriodSeconds ||
                args[0] > kMaxHkPeriodSeconds) {
                return RejectReason::InvalidArguments;
            }
            hk_period_seconds_ = args[0];
            ++accepted_;
            return RejectReason::None;
        }
    }
    return RejectReason::UnknownOpcode;
}

void CommandDispatcher::reject(RejectReason reason) noexcept {
    ++rejected_;
    last_reject_reason_ = reason;
}

void CommandDispatcher::reset_counters() noexcept {
    accepted_ = 0;
    rejected_ = 0;
    queue_.reset_overflow_count();
    last_reject_reason_ = RejectReason::None;
}

}  // namespace cdh