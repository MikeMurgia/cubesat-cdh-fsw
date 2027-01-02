#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "ccsds.hpp"
#include "ring_buffer.hpp"

namespace cdh {

// Command packet layout (ICD-005):
// | primary header (6) | opcode (1) | arguments (0..N) | CRC-16 (2) |
inline constexpr std::uint16_t kCdhApid = 0x100;                        // ICD-006
inline constexpr std::size_t kOpcodeOffset = kPrimaryHeaderSize;         // byte 6
inline constexpr std::size_t kCrcSize = 2;
inline constexpr std::size_t kMinCommandPacketSize = kPrimaryHeaderSize + 1 + kCrcSize;  // 9
inline constexpr std::size_t kMaxCommandPacketSize = 64;
inline constexpr std::size_t kCommandQueueCapacity = 8;

// Command set (ICD-007)
enum class Opcode : std::uint8_t {
    Noop = 0x01,
    ResetCounters = 0x02,
    SetHkPeriod = 0x03,
};

inline constexpr std::uint8_t kMinHkPeriodSeconds = 1;
inline constexpr std::uint8_t kMaxHkPeriodSeconds = 60;
inline constexpr std::uint8_t kDefaultHkPeriodSeconds = 10;

// Why the most recent command was rejected (FSW-011)
enum class RejectReason : std::uint8_t {
    None = 0,
    TooLong,
    InvalidHeader,
    TooShort,
    CrcMismatch,
    NotTelecommand,
    WrongApid,
    UnknownOpcode,
    InvalidArguments,
};

// A received command packet stored in a fixed-size slot (no dynamic allocation)
struct CommandPacket {
    std::array<std::uint8_t, kMaxCommandPacketSize> bytes{};
    std::size_t length{0};
};

class CommandDispatcher {
public:
    // Queue a received packet for processing. Returns false if the packet is longer
    // than kMaxCommandPacketSize (counted as rejected) or the queue is full (counted
    // as overflow).
    [[nodiscard]] bool receive(std::span<const std::uint8_t> packet) noexcept;

    // Validate and execute the oldest queued packet. Returns false if the queue was empty.
    [[nodiscard]] bool process_next() noexcept;

    [[nodiscard]] std::uint32_t accepted_count() const noexcept { return accepted_; }
    [[nodiscard]] std::uint32_t rejected_count() const noexcept { return rejected_; }
    [[nodiscard]] std::uint32_t overflow_count() const noexcept { return queue_.overflow_count(); }
    [[nodiscard]] RejectReason last_reject_reason() const noexcept { return last_reject_reason_; }
    [[nodiscard]] std::uint8_t hk_period_seconds() const noexcept { return hk_period_seconds_; }

private:
    [[nodiscard]] RejectReason validate_and_execute(std::span<const std::uint8_t> packet) noexcept;
    void reject(RejectReason reason) noexcept;
    void reset_counters() noexcept;

    RingBuffer<CommandPacket, kCommandQueueCapacity> queue_;
    std::uint32_t accepted_{0};
    std::uint32_t rejected_{0};
    RejectReason last_reject_reason_{RejectReason::None};
    std::uint8_t hk_period_seconds_{kDefaultHkPeriodSeconds};
};

}  // namespace cdh