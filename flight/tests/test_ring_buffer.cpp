#include <gtest/gtest.h>
#include <cstdint>
#include "ring_buffer.hpp"

// FSW-003
TEST(RingBuffer, PopsInFifoOrder) {
    cdh::RingBuffer<std::uint8_t, 4> buffer;

    ASSERT_TRUE(buffer.push(10));
    ASSERT_TRUE(buffer.push(20));
    ASSERT_TRUE(buffer.push(30));

    auto first = buffer.pop();
    ASSERT_TRUE(first.has_value());
    EXPECT_EQ(*first, 10);

    auto second = buffer.pop();
    ASSERT_TRUE(second.has_value());
    EXPECT_EQ(*second, 20);

    auto third = buffer.pop();
    ASSERT_TRUE(third.has_value());
    EXPECT_EQ(*third, 30);

    EXPECT_TRUE(buffer.empty());
}

// FSW-003 (wraparound)
TEST(RingBuffer, PreservesFifoOrderAcrossWraparound) {
    cdh::RingBuffer<std::uint8_t, 4> buffer;

    // Fill to capacity: [1][2][3][4]
    for (std::uint8_t value = 1; value <= 4; ++value) {
        ASSERT_TRUE(buffer.push(value));
    }

    // Remove the two oldest (1, 2), freeing the first two slots
    ASSERT_EQ(buffer.pop(), 1);
    ASSERT_EQ(buffer.pop(), 2);

    // These two must wrap around to the start of the array: [5][6][3][4]
    ASSERT_TRUE(buffer.push(5));
    ASSERT_TRUE(buffer.push(6));
    EXPECT_TRUE(buffer.full());

    // Order must still be oldest-first: 3, 4, 5, 6
    for (std::uint8_t expected = 3; expected <= 6; ++expected) {
        auto item = buffer.pop();
        ASSERT_TRUE(item.has_value()) << "missing item " << static_cast<int>(expected);
        EXPECT_EQ(*item, expected);
    }
    EXPECT_TRUE(buffer.empty());
}

// FSW-004
TEST(RingBuffer, RejectsPushWhenFullAndCountsOverflow) {
    cdh::RingBuffer<std::uint8_t, 4> buffer;
    for (std::uint8_t value = 1; value <= 4; ++value) {
        ASSERT_TRUE(buffer.push(value));
    }

    EXPECT_FALSE(buffer.push(99));          // newly received item is rejected
    EXPECT_EQ(buffer.overflow_count(), 1U); // counted exactly once
    EXPECT_EQ(buffer.size(), 4U);           // nothing added

    // Previously buffered items are retained, in order, and 99 never appears
    for (std::uint8_t expected = 1; expected <= 4; ++expected) {
        auto item = buffer.pop();
        ASSERT_TRUE(item.has_value());
        EXPECT_EQ(*item, expected);
    }
    EXPECT_TRUE(buffer.empty());
}

// FSW-005
TEST(RingBuffer, PopFromEmptyReturnsNothingAndChangesNothing) {
    cdh::RingBuffer<std::uint8_t, 4> buffer;

    auto item = buffer.pop();

    EXPECT_FALSE(item.has_value());         // "no command packet available"
    EXPECT_TRUE(buffer.empty());            // contents unchanged
    EXPECT_EQ(buffer.size(), 0U);
    EXPECT_EQ(buffer.overflow_count(), 0U); // counters unchanged
}
// FSW-014 support: overflow counter can be reset
TEST(RingBuffer, ResetOverflowCountZeroesCounter) {
    cdh::RingBuffer<std::uint8_t, 1> buffer;
    ASSERT_TRUE(buffer.push(1));
    EXPECT_FALSE(buffer.push(2));
    ASSERT_EQ(buffer.overflow_count(), 1U);
    buffer.reset_overflow_count();
    EXPECT_EQ(buffer.overflow_count(), 0U);
    EXPECT_EQ(buffer.size(), 1U);  // contents untouched
}