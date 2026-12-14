#include <array>

#include <gtest/gtest.h>

#include "Memory.hpp"

namespace {

struct ByteCase {
    Mech::Word address;
    Mech::Byte data;
    Mech::size_t initial_cycles;
};

constexpr std::array<ByteCase, 4> kByteCases{{
    {0x0000, 0x00, 0},
    {0x0001, 0xA5, 3},
    {0x1234, 0x5A, 7},
    {0xFFFF, 0xFF, 11},
}};

class MemoryByteTest : public testing::TestWithParam<ByteCase> {};

TEST_P(MemoryByteTest, ReadsAndWritesByteAndCountsCycles) {
    Mech::Memory l_memory;
    const auto& [l_address, l_data, l_initialCycles] = GetParam();
    auto l_cycles = l_initialCycles;

    l_memory.write_byte(l_address, l_data, l_cycles);
    EXPECT_EQ(l_cycles, l_initialCycles + 1);

    EXPECT_EQ(l_memory.read_byte(l_address, l_cycles), l_data);
    EXPECT_EQ(l_cycles, l_initialCycles + 2);
}

INSTANTIATE_TEST_SUITE_P(AllByteCases, MemoryByteTest,
                         testing::ValuesIn(kByteCases));

struct WordCase {
    Mech::Word address;
    Mech::Word data;
    Mech::size_t initial_cycles;
};

constexpr std::array<WordCase, 4> kWordCases{{
    {0x0000, 0x0000, 0},
    {0x0001, 0x1234, 2},
    {0x1234, 0xA55A, 5},
    {0xFFFE, 0xFFFF, 9},
}};

class MemoryWordTest : public testing::TestWithParam<WordCase> {};

TEST_P(MemoryWordTest, ReadsAndWritesLittleEndianWordAndCountsCycles) {
    Mech::Memory l_memory;
    const auto& [l_address, l_data, l_initialCycles] = GetParam();
    auto l_cycles = l_initialCycles;

    l_memory.write_word(l_address, l_data, l_cycles);
    EXPECT_EQ(l_cycles, l_initialCycles + 2);

    EXPECT_EQ(l_memory.read_byte(l_address, l_cycles),
              static_cast<Mech::Byte>(l_data & 0x00FF));
    EXPECT_EQ(l_memory.read_byte(l_address + 1, l_cycles),
              static_cast<Mech::Byte>(l_data >> 8));
    EXPECT_EQ(l_cycles, l_initialCycles + 4);

    EXPECT_EQ(l_memory.read_word(l_address, l_cycles), l_data);
    EXPECT_EQ(l_cycles, l_initialCycles + 6);
}

INSTANTIATE_TEST_SUITE_P(AllWordCases, MemoryWordTest,
                         testing::ValuesIn(kWordCases));

}
