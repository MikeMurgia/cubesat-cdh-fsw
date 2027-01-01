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
    // YOUR CODE. Each check returns its RejectReason as soon as it fails.
    // Order matters: integrity checks come before content checks (DEC-024).
    //
    // 1. Decode the header with decode_primary_header(packet).
    //    Empty optional -> return RejectReason::InvalidHeader;       (FSW-007..009)
    // 2. packet.size() < kMinCommandPacketSize -> RejectReason::TooShort
    // 3. CRC check (FSW-002):
    //    - crc_offset = packet.size() - kCrcSize
    //    - read the received CRC big-endian from packet[crc_offset] and packet[crc_offset + 1]
    //      (same pattern as the CCSDS decoder)
    //    - compare with crc16_ccitt_false(packet.first(crc_offset))
    //    - mismatch -> RejectReason::CrcMismatch
    // 4. !header->is_telecommand -> RejectReason::NotTelecommand    (ICD-006)
    // 5. header->apid != kCdhApid -> RejectReason::WrongApid        (ICD-006)
    // 6. opcode = packet[kOpcodeOffset]
    //    args   = packet.subspan(kOpcodeOffset + 1, crc_offset - kOpcodeOffset - 1)
    // 7. switch (static_cast<Opcode>(opcode)):
    //    - Noop:          args must be empty, else InvalidArguments; ++accepted_; return None
    //    - ResetCounters: args must be empty, else InvalidArguments;
    //                     reset_counters(); return None  (NOT counted, DEC-023)
    //    - SetHkPeriod:   exactly kHkPeriodArgSize arg byte, value in
    //                     [kMinHkPeriodSeconds, kMaxHkPeriodSeconds], else InvalidArguments;
    //                     store it in hk_period_seconds_; ++accepted_; return None
    // 8. After the switch (opcode matched no case): return RejectReason::UnknownOpcode
    (void)packet;  // placeholder: remove when implemented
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