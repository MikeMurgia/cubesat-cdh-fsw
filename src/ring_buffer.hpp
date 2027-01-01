#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace cdh {

template <typename T, std::size_t Capacity>
class RingBuffer {
    static_assert(Capacity > 0, "RingBuffer capacity must be at least 1");

public:
    [[nodiscard]] bool push(const T& item) noexcept {
        if (full()) {
            ++overflow_;
            return false;
        }
        // NOLINTNEXTLINE(cppcoreguidelines-pro-bounds-constant-array-index): tail_ is always < Capacity (wrapped with % Capacity)
        data_[tail_] = item;
        tail_ = (tail_ + 1) % Capacity;
        ++count_;
        return true;
    }

    [[nodiscard]] std::optional<T> pop() noexcept {
        if (empty()) {
            return std::nullopt;
        }
        // NOLINTNEXTLINE(cppcoreguidelines-pro-bounds-constant-array-index): head_ is always < Capacity (wrapped with % Capacity)
        T value = data_[head_];
        head_ = (head_ + 1) % Capacity;
        --count_;
        return value;
    }

    [[nodiscard]] std::size_t size() const noexcept { return count_; }
    [[nodiscard]] bool empty() const noexcept { return count_ == 0; }
    [[nodiscard]] bool full() const noexcept { return count_ == Capacity; }
    [[nodiscard]] std::uint32_t overflow_count() const noexcept { return overflow_; }
    void reset_overflow_count() noexcept { overflow_ = 0; }

private:
    std::array<T, Capacity> data_{};
    std::size_t head_{0};
    std::size_t tail_{0};
    std::size_t count_{0};
    std::uint32_t overflow_{0};
};

}  // namespace cdh