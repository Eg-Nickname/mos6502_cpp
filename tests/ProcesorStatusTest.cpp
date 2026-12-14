#include <array>

#include <gtest/gtest.h>

#include "ProcesorStatus.hpp"

namespace {

struct FlagCase {
    Mech::Flags flag;
    Mech::size_t bit_position;
};

constexpr std::array<FlagCase, 7> kFlagCases{{
    {Mech::Flags::Carry, 0},
    {Mech::Flags::Zero, 1},
    {Mech::Flags::InterruptDisable, 2},
    {Mech::Flags::DecimalMode, 3},
    {Mech::Flags::BreakCommand, 4},
    {Mech::Flags::Overflow, 6},
    {Mech::Flags::Negative, 7},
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
    ASSERT_EQ(static_cast<Mech::Byte>(l_status), 0xFF);

    l_status.set_flag(l_flag, false);

    EXPECT_FALSE(l_status.read_flag(l_flag));
    EXPECT_EQ(static_cast<Mech::Byte>(l_status), 0xFF ^ l_mask);
}

INSTANTIATE_TEST_SUITE_P(AllFlags, ProcesorStatusFlagTest,
                         testing::ValuesIn(kFlagCases));
}
