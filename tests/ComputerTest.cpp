#include <gtest/gtest.h>

#include "Computer.hpp"

namespace Mech {

class TestableComputer : public Computer {
    public:
    TestableComputer() {
        m_mem = Memory{};
        m_cpu.pc = 0;
        m_cpu.x = 0;
        m_cpu.y = 0;
        m_cycles = 0;
    }

    void set_registers(Word p_pc, Byte p_x = 0, Byte p_y = 0) {
        m_cpu.pc = p_pc;
        m_cpu.x = p_x;
        m_cpu.y = p_y;
    }

    void poke(Word p_address, Byte p_value) {
        size_t l_ignored_cycles = 0;
        m_mem.write_byte(p_address, p_value, l_ignored_cycles);
    }

    template <AddresMode IdxMode>
    Byte fetch_param() {
        return read_param<IdxMode>();
    }

    template <AddresMode IdxMode, AccessType Access = AccessType::Read>
    Word resolve_address() {
        return get_addr<IdxMode, Access>();
    }

    Word pc() const { return m_cpu.pc; }
    size_t cycles() const { return m_cycles; }
};

class ComputerAddressingTest : public ::testing::Test {
    protected:
    TestableComputer m_computer;
};

TEST_F(ComputerAddressingTest, ZeroPageReadsOperandAndAdvancesPc) {
    m_computer.set_registers(0x0200);
    m_computer.poke(0x0201, 0x45);

    EXPECT_EQ(m_computer.resolve_address<AddresMode::Zp>(), 0x0045);
    EXPECT_EQ(m_computer.pc(), 0x0201);
    EXPECT_EQ(m_computer.cycles(), 1);
}

TEST_F(ComputerAddressingTest,
       ZeroPageXWrapsWithinZeroPageAndConsumesOneOperandByte) {
    m_computer.set_registers(0x0200, 0x10);
    m_computer.poke(0x0201, 0xF8);

    EXPECT_EQ(m_computer.resolve_address<AddresMode::ZpX>(), 0x0008);
    EXPECT_EQ(m_computer.pc(), 0x0201);
    EXPECT_EQ(m_computer.cycles(), 2);
}

TEST_F(ComputerAddressingTest,
       ZeroPageYWrapsWithinZeroPageAndConsumesOneOperandByte) {
    m_computer.set_registers(0x0200, 0, 0x20);
    m_computer.poke(0x0201, 0xF0);

    EXPECT_EQ(m_computer.resolve_address<AddresMode::ZpY>(), 0x0010);
    EXPECT_EQ(m_computer.pc(), 0x0201);
    EXPECT_EQ(m_computer.cycles(), 2);
}

TEST_F(ComputerAddressingTest,
       AbsoluteReadsLittleEndianAddressAndConsumesTwoOperandBytes) {
    m_computer.set_registers(0x0200);
    m_computer.poke(0x0201, 0x34);
    m_computer.poke(0x0202, 0x12);

    EXPECT_EQ(m_computer.resolve_address<AddresMode::Abs>(), 0x1234);
    EXPECT_EQ(m_computer.pc(), 0x0202);
    EXPECT_EQ(m_computer.cycles(), 2);
}

TEST_F(ComputerAddressingTest,
       AbsoluteXAddsIndexWithoutExtraCycleWhenNotCrossingPage) {
    m_computer.set_registers(0x0200, 0x0F);
    m_computer.poke(0x0201, 0xF0);
    m_computer.poke(0x0202, 0x12);

    EXPECT_EQ(m_computer.resolve_address<AddresMode::AbsX>(), 0x12FF);
    EXPECT_EQ(m_computer.pc(), 0x0202);
    EXPECT_EQ(m_computer.cycles(), 2);
}

TEST_F(ComputerAddressingTest, AbsoluteXAddsOneCycleWhenCrossingPage) {
    m_computer.set_registers(0x0200, 0x20);
    m_computer.poke(0x0201, 0xF0);
    m_computer.poke(0x0202, 0x12);

    EXPECT_EQ(m_computer.resolve_address<AddresMode::AbsX>(), 0x1310);
    EXPECT_EQ(m_computer.pc(), 0x0202);
    EXPECT_EQ(m_computer.cycles(), 3);
}

TEST_F(ComputerAddressingTest,
       AbsoluteYAddsIndexWithoutExtraCycleWhenNotCrossingPage) {
    m_computer.set_registers(0x0200, 0, 0x0F);
    m_computer.poke(0x0201, 0xF0);
    m_computer.poke(0x0202, 0x12);

    EXPECT_EQ(m_computer.resolve_address<AddresMode::AbsY>(), 0x12FF);
    EXPECT_EQ(m_computer.pc(), 0x0202);
    EXPECT_EQ(m_computer.cycles(), 2);
}

TEST_F(ComputerAddressingTest, AbsoluteYAddsOneCycleWhenCrossingPage) {
    m_computer.set_registers(0x0200, 0, 0x20);
    m_computer.poke(0x0201, 0xF0);
    m_computer.poke(0x0202, 0x12);

    EXPECT_EQ(m_computer.resolve_address<AddresMode::AbsY>(), 0x1310);
    EXPECT_EQ(m_computer.pc(), 0x0202);
    EXPECT_EQ(m_computer.cycles(), 3);
}

TEST_F(ComputerAddressingTest,
       IndexedIndirectWrapsIndexedPointerWithinZeroPage) {
    m_computer.set_registers(0x0200, 0x10);
    m_computer.poke(0x0201, 0xF8);
    m_computer.poke(0x0008, 0x34);
    m_computer.poke(0x0009, 0x12);
    m_computer.poke(0x0108, 0x56);
    m_computer.poke(0x0109, 0x78);

    EXPECT_EQ(m_computer.resolve_address<AddresMode::IndexedIndirect>(),
              0x1234);
    EXPECT_EQ(m_computer.pc(), 0x0201);
    EXPECT_EQ(m_computer.cycles(), 4);
}

TEST_F(ComputerAddressingTest, IndexedIndirectWrapsHighByteAtZeroPageBoundary) {
    m_computer.set_registers(0x0200, 0x0F);
    m_computer.poke(0x0201, 0xF0);
    m_computer.poke(0x00FF, 0x34);
    m_computer.poke(0x0000, 0x12);
    m_computer.poke(0x0100, 0x78);

    EXPECT_EQ(m_computer.resolve_address<AddresMode::IndexedIndirect>(),
              0x1234);
    EXPECT_EQ(m_computer.pc(), 0x0201);
    EXPECT_EQ(m_computer.cycles(), 4);
}

TEST_F(ComputerAddressingTest,
       IndirectIndexedDoesNotAddPageCycleWithoutCrossing) {
    m_computer.set_registers(0x0200, 0, 0x10);
    m_computer.poke(0x0201, 0x40);
    m_computer.poke(0x0040, 0x20);
    m_computer.poke(0x0041, 0x12);

    EXPECT_EQ(m_computer.resolve_address<AddresMode::IndirectIndexed>(),
              0x1230);
    EXPECT_EQ(m_computer.pc(), 0x0201);
    EXPECT_EQ(m_computer.cycles(), 3);
}

TEST_F(ComputerAddressingTest,
       IndirectIndexedWrapsPointerAndCountsPageCrossing) {
    m_computer.set_registers(0x0200, 0, 0x20);
    m_computer.poke(0x0201, 0xFF);
    m_computer.poke(0x00FF, 0xF0);
    m_computer.poke(0x0000, 0x12);
    m_computer.poke(0x0100, 0x34);

    EXPECT_EQ(m_computer.resolve_address<AddresMode::IndirectIndexed>(),
              0x1310);
    EXPECT_EQ(m_computer.pc(), 0x0201);
    EXPECT_EQ(m_computer.cycles(), 4);
}

TEST_F(ComputerAddressingTest,
       SixteenBitAddressOverflowWrapsCleanlyAndCountsPageCrossing) {
    m_computer.set_registers(0x0200, 0x20);
    m_computer.poke(0x0201, 0xF0);
    m_computer.poke(0x0202, 0xFF);

    EXPECT_EQ(m_computer.resolve_address<AddresMode::AbsX>(), 0x0010);
    EXPECT_EQ(m_computer.pc(), 0x0202);
    EXPECT_EQ(m_computer.cycles(), 3);
}

TEST_F(ComputerAddressingTest,
       ReadParamImmediateReadsOperandByteAndAdvancesPc) {
    m_computer.set_registers(0x0200);
    m_computer.poke(0x0201, 0x7F);
    m_computer.poke(0x007F, 0xFF);

    EXPECT_EQ(m_computer.fetch_param<AddresMode::Immediate>(), 0x7F);
    EXPECT_EQ(m_computer.pc(), 0x0201);
    EXPECT_EQ(m_computer.cycles(), 1);
}

TEST_F(ComputerAddressingTest, ReadParamZeroPageFetchesValueAtResolvedAddress) {
    m_computer.set_registers(0x0200);
    m_computer.poke(0x0201, 0x42);
    m_computer.poke(0x0042, 0x99);

    EXPECT_EQ(m_computer.fetch_param<AddresMode::Zp>(), 0x99);
    EXPECT_EQ(m_computer.pc(), 0x0201);
    EXPECT_EQ(m_computer.cycles(), 2);
}

TEST_F(ComputerAddressingTest,
       ReadParamAbsoluteXFetchesValueAndIncludesPageCrossCycle) {
    m_computer.set_registers(0x0200, 0x20);
    m_computer.poke(0x0201, 0xF0);
    m_computer.poke(0x0202, 0x12);
    m_computer.poke(0x1310, 0xAB);

    EXPECT_EQ(m_computer.fetch_param<AddresMode::AbsX>(), 0xAB);
    EXPECT_EQ(m_computer.pc(), 0x0202);
    EXPECT_EQ(m_computer.cycles(), 4);
}

TEST_F(ComputerAddressingTest,
       ReadParamIndexedIndirectFetchesValueFromEffectiveAddress) {
    m_computer.set_registers(0x0200, 0x04);
    m_computer.poke(0x0201, 0x20);
    m_computer.poke(0x0024, 0x00);
    m_computer.poke(0x0025, 0x30);
    m_computer.poke(0x3000, 0xCD);

    EXPECT_EQ(m_computer.fetch_param<AddresMode::IndexedIndirect>(), 0xCD);
    EXPECT_EQ(m_computer.pc(), 0x0201);
    EXPECT_EQ(m_computer.cycles(), 5);
}

TEST_F(ComputerAddressingTest,
       AbsoluteXWriteAddsDummyCycleEvenWithoutPageCross) {
    m_computer.set_registers(0x0200, 0x0F);
    m_computer.poke(0x0201, 0xF0);
    m_computer.poke(0x0202, 0x12);

    EXPECT_EQ(
        (m_computer.resolve_address<AddresMode::AbsX, AccessType::Write>()),
        0x12FF);
    EXPECT_EQ(m_computer.cycles(),
              3); // 3 cycles even though no page boundary was crossed
}

TEST_F(ComputerAddressingTest,
       IndirectIndexedWriteAddsDummyCycleEvenWithoutPageCross) {
    m_computer.set_registers(0x0200, 0, 0x10);
    m_computer.poke(0x0201, 0x40);
    m_computer.poke(0x0040, 0x20);
    m_computer.poke(0x0041, 0x12);

    EXPECT_EQ((m_computer.resolve_address<AddresMode::IndirectIndexed,
                                          AccessType::Write>()),
              0x1230);
    EXPECT_EQ(m_computer.cycles(),
              4); // 4 cycles even though no page boundary was crossed
}

}