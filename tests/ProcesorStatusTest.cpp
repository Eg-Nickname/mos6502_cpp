#include <array>

#include <gtest/gtest.h>

#include "ProcesorStatus.hpp"

struct FlagCase {
    Mech::Flags flag;
    Mech::size_t bit_position;
};

constexpr std::array<FlagCase, 7> kFlagCases{{
    {Mech::Flags::Carry, 0b00000001},
    {Mech::Flags::Zero, 0b00000010},
    {Mech::Flags::InterruptDisable, 0b00000100},
    {Mech::Flags::DecimalMode, 0b00001000},
    {Mech::Flags::BreakCommand, 0b00010000},
    {Mech::Flags::Overflow, 0b01000000},
    {Mech::Flags::Negative, 0b10000000},
}};

class ProcesorStatusFlagTest : public testing::TestWithParam<FlagCase> {};

TEST(ProcesorStatusTest, InitializesWithOnlyUnusedBitFiveSet) {
    const Mech::ProcesorStatus l_status;

    EXPECT_EQ(static_cast<Mech::Byte>(l_status), 0x20);
}

TEST_P(ProcesorStatusFlagTest, ReadsAndWritesTheMappedBit) {
    Mech::ProcesorStatus l_status;
    const auto& [l_flag, l_bitPosition] = GetParam();
    const auto l_mask = static_cast<Mech::Byte>(1u << l_bitPosition);

    EXPECT_FALSE(l_status.read_flag(l_flag));
    l_status.set_flag(l_flag, true);
    EXPECT_TRUE(l_status.read_flag(l_flag));
    EXPECT_EQ(static_cast<Mech::Byte>(l_status), 0x20 | l_mask);

    l_status.set_flag(l_flag, false);
    EXPECT_FALSE(l_status.read_flag(l_flag));
    EXPECT_EQ(static_cast<Mech::Byte>(l_status), 0x20);
}

TEST_P(ProcesorStatusFlagTest, ChangingFlagPreservesAllOtherFlags) {
    Mech::ProcesorStatus l_status;
    const auto& [l_flag, l_bitPosition] = GetParam();
    const auto l_mask = static_cast<Mech::Byte>(1u << l_bitPosition);

    for (const auto& flagCase : kFlagCases) {
        l_status.set_flag(flagCase.flag, true);
    }
    ASSERT_EQ(static_cast<Mech::Byte>(l_status), 0xDF);

    l_status.set_flag(l_flag, false);

    EXPECT_FALSE(l_status.read_flag(l_flag));
    EXPECT_EQ(static_cast<Mech::Byte>(l_status), 0xDF ^ l_mask);
}

INSTANTIATE_TEST_SUITE_P(AllFlags, ProcesorStatusFlagTest,
                         testing::ValuesIn(kFlagCases));
