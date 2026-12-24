#include <gtest/gtest.h>

#include "Cpu.hpp"

namespace Mech {

class TestableCpu : public Cpu {
    public:
    TestableCpu(Memory& p_mem, size_t& p_cycles) : Cpu(p_mem, p_cycles) {
        pc = 0;
        sp = 0xFF;
        acc = 0;
        x = 0;
        y = 0;
        m_halted = false;
    }

    void set_registers(Word p_pc, Byte p_x = 0, Byte p_y = 0) {
        pc = p_pc;
        x = p_x;
        y = p_y;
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

    Word program_counter() const { return pc; }
    size_t cycles() const { return m_cycles; }
};

class CpuAddressingTest : public ::testing::Test {
    protected:
    Memory m_memory;
    size_t m_cycles = 0;
    TestableCpu m_cpu{m_memory, m_cycles};
};

TEST_F(CpuAddressingTest, ZeroPageReadsOperandAndAdvancesPc) {
    m_cpu.set_registers(0x0200);
    m_cpu.poke(0x0201, 0x45);

    EXPECT_EQ(m_cpu.resolve_address<AddresMode::Zp>(), 0x0045);
    EXPECT_EQ(m_cpu.program_counter(), 0x0201);
    EXPECT_EQ(m_cpu.cycles(), 1);
}

TEST_F(CpuAddressingTest,
       ZeroPageXWrapsWithinZeroPageAndConsumesOneOperandByte) {
    m_cpu.set_registers(0x0200, 0x10);
    m_cpu.poke(0x0201, 0xF8);

    EXPECT_EQ(m_cpu.resolve_address<AddresMode::ZpX>(), 0x0008);
    EXPECT_EQ(m_cpu.program_counter(), 0x0201);
    EXPECT_EQ(m_cpu.cycles(), 2);
}

TEST_F(CpuAddressingTest,
       ZeroPageYWrapsWithinZeroPageAndConsumesOneOperandByte) {
    m_cpu.set_registers(0x0200, 0, 0x20);
    m_cpu.poke(0x0201, 0xF0);

    EXPECT_EQ(m_cpu.resolve_address<AddresMode::ZpY>(), 0x0010);
    EXPECT_EQ(m_cpu.program_counter(), 0x0201);
    EXPECT_EQ(m_cpu.cycles(), 2);
}

TEST_F(CpuAddressingTest,
       AbsoluteReadsLittleEndianAddressAndConsumesTwoOperandBytes) {
    m_cpu.set_registers(0x0200);
    m_cpu.poke(0x0201, 0x34);
    m_cpu.poke(0x0202, 0x12);

    EXPECT_EQ(m_cpu.resolve_address<AddresMode::Abs>(), 0x1234);
    EXPECT_EQ(m_cpu.program_counter(), 0x0202);
    EXPECT_EQ(m_cpu.cycles(), 2);
}

TEST_F(CpuAddressingTest,
       AbsoluteXAddsIndexWithoutExtraCycleWhenNotCrossingPage) {
    m_cpu.set_registers(0x0200, 0x0F);
    m_cpu.poke(0x0201, 0xF0);
    m_cpu.poke(0x0202, 0x12);

    EXPECT_EQ(m_cpu.resolve_address<AddresMode::AbsX>(), 0x12FF);
    EXPECT_EQ(m_cpu.program_counter(), 0x0202);
    EXPECT_EQ(m_cpu.cycles(), 2);
}

TEST_F(CpuAddressingTest, AbsoluteXAddsOneCycleWhenCrossingPage) {
    m_cpu.set_registers(0x0200, 0x20);
    m_cpu.poke(0x0201, 0xF0);
    m_cpu.poke(0x0202, 0x12);

    EXPECT_EQ(m_cpu.resolve_address<AddresMode::AbsX>(), 0x1310);
    EXPECT_EQ(m_cpu.program_counter(), 0x0202);
    EXPECT_EQ(m_cpu.cycles(), 3);
}

TEST_F(CpuAddressingTest,
       AbsoluteYAddsIndexWithoutExtraCycleWhenNotCrossingPage) {
    m_cpu.set_registers(0x0200, 0, 0x0F);
    m_cpu.poke(0x0201, 0xF0);
    m_cpu.poke(0x0202, 0x12);

    EXPECT_EQ(m_cpu.resolve_address<AddresMode::AbsY>(), 0x12FF);
    EXPECT_EQ(m_cpu.program_counter(), 0x0202);
    EXPECT_EQ(m_cpu.cycles(), 2);
}

TEST_F(CpuAddressingTest, AbsoluteYAddsOneCycleWhenCrossingPage) {
    m_cpu.set_registers(0x0200, 0, 0x20);
    m_cpu.poke(0x0201, 0xF0);
    m_cpu.poke(0x0202, 0x12);

    EXPECT_EQ(m_cpu.resolve_address<AddresMode::AbsY>(), 0x1310);
    EXPECT_EQ(m_cpu.program_counter(), 0x0202);
    EXPECT_EQ(m_cpu.cycles(), 3);
}

TEST_F(CpuAddressingTest,
       IndexedIndirectWrapsIndexedPointerWithinZeroPage) {
    m_cpu.set_registers(0x0200, 0x10);
    m_cpu.poke(0x0201, 0xF8);
    m_cpu.poke(0x0008, 0x34);
    m_cpu.poke(0x0009, 0x12);
    m_cpu.poke(0x0108, 0x56);
    m_cpu.poke(0x0109, 0x78);

    EXPECT_EQ(m_cpu.resolve_address<AddresMode::IndexedIndirect>(),
              0x1234);
    EXPECT_EQ(m_cpu.program_counter(), 0x0201);
    EXPECT_EQ(m_cpu.cycles(), 4);
}

TEST_F(CpuAddressingTest, IndexedIndirectWrapsHighByteAtZeroPageBoundary) {
    m_cpu.set_registers(0x0200, 0x0F);
    m_cpu.poke(0x0201, 0xF0);
    m_cpu.poke(0x00FF, 0x34);
    m_cpu.poke(0x0000, 0x12);
    m_cpu.poke(0x0100, 0x78);

    EXPECT_EQ(m_cpu.resolve_address<AddresMode::IndexedIndirect>(),
              0x1234);
    EXPECT_EQ(m_cpu.program_counter(), 0x0201);
    EXPECT_EQ(m_cpu.cycles(), 4);
}

TEST_F(CpuAddressingTest,
       IndirectIndexedDoesNotAddPageCycleWithoutCrossing) {
    m_cpu.set_registers(0x0200, 0, 0x10);
    m_cpu.poke(0x0201, 0x40);
    m_cpu.poke(0x0040, 0x20);
    m_cpu.poke(0x0041, 0x12);

    EXPECT_EQ(m_cpu.resolve_address<AddresMode::IndirectIndexed>(),
              0x1230);
    EXPECT_EQ(m_cpu.program_counter(), 0x0201);
    EXPECT_EQ(m_cpu.cycles(), 3);
}

TEST_F(CpuAddressingTest,
       IndirectIndexedWrapsPointerAndCountsPageCrossing) {
    m_cpu.set_registers(0x0200, 0, 0x20);
    m_cpu.poke(0x0201, 0xFF);
    m_cpu.poke(0x00FF, 0xF0);
    m_cpu.poke(0x0000, 0x12);
    m_cpu.poke(0x0100, 0x34);

    EXPECT_EQ(m_cpu.resolve_address<AddresMode::IndirectIndexed>(),
              0x1310);
    EXPECT_EQ(m_cpu.program_counter(), 0x0201);
    EXPECT_EQ(m_cpu.cycles(), 4);
}

TEST_F(CpuAddressingTest,
       SixteenBitAddressOverflowWrapsCleanlyAndCountsPageCrossing) {
    m_cpu.set_registers(0x0200, 0x20);
    m_cpu.poke(0x0201, 0xF0);
    m_cpu.poke(0x0202, 0xFF);

    EXPECT_EQ(m_cpu.resolve_address<AddresMode::AbsX>(), 0x0010);
    EXPECT_EQ(m_cpu.program_counter(), 0x0202);
    EXPECT_EQ(m_cpu.cycles(), 3);
}

TEST_F(CpuAddressingTest,
       ReadParamImmediateReadsOperandByteAndAdvancesPc) {
    m_cpu.set_registers(0x0200);
    m_cpu.poke(0x0201, 0x7F);
    m_cpu.poke(0x007F, 0xFF);

    EXPECT_EQ(m_cpu.fetch_param<AddresMode::Immediate>(), 0x7F);
    EXPECT_EQ(m_cpu.program_counter(), 0x0201);
    EXPECT_EQ(m_cpu.cycles(), 1);
}

TEST_F(CpuAddressingTest, ReadParamZeroPageFetchesValueAtResolvedAddress) {
    m_cpu.set_registers(0x0200);
    m_cpu.poke(0x0201, 0x42);
    m_cpu.poke(0x0042, 0x99);

    EXPECT_EQ(m_cpu.fetch_param<AddresMode::Zp>(), 0x99);
    EXPECT_EQ(m_cpu.program_counter(), 0x0201);
    EXPECT_EQ(m_cpu.cycles(), 2);
}

TEST_F(CpuAddressingTest,
       ReadParamAbsoluteXFetchesValueAndIncludesPageCrossCycle) {
    m_cpu.set_registers(0x0200, 0x20);
    m_cpu.poke(0x0201, 0xF0);
    m_cpu.poke(0x0202, 0x12);
    m_cpu.poke(0x1310, 0xAB);

    EXPECT_EQ(m_cpu.fetch_param<AddresMode::AbsX>(), 0xAB);
    EXPECT_EQ(m_cpu.program_counter(), 0x0202);
    EXPECT_EQ(m_cpu.cycles(), 4);
}

TEST_F(CpuAddressingTest,
       ReadParamIndexedIndirectFetchesValueFromEffectiveAddress) {
    m_cpu.set_registers(0x0200, 0x04);
    m_cpu.poke(0x0201, 0x20);
    m_cpu.poke(0x0024, 0x00);
    m_cpu.poke(0x0025, 0x30);
    m_cpu.poke(0x3000, 0xCD);

    EXPECT_EQ(m_cpu.fetch_param<AddresMode::IndexedIndirect>(), 0xCD);
    EXPECT_EQ(m_cpu.program_counter(), 0x0201);
    EXPECT_EQ(m_cpu.cycles(), 5);
}

TEST_F(CpuAddressingTest,
       AbsoluteXWriteAddsDummyCycleEvenWithoutPageCross) {
    m_cpu.set_registers(0x0200, 0x0F);
    m_cpu.poke(0x0201, 0xF0);
    m_cpu.poke(0x0202, 0x12);

    EXPECT_EQ(
        (m_cpu.resolve_address<AddresMode::AbsX, AccessType::Write>()),
        0x12FF);
    EXPECT_EQ(m_cpu.cycles(),
              3); // 3 cycles even though no page boundary was crossed
}

TEST_F(CpuAddressingTest,
       IndirectIndexedWriteAddsDummyCycleEvenWithoutPageCross) {
    m_cpu.set_registers(0x0200, 0, 0x10);
    m_cpu.poke(0x0201, 0x40);
    m_cpu.poke(0x0040, 0x20);
    m_cpu.poke(0x0041, 0x12);

    EXPECT_EQ((m_cpu.resolve_address<AddresMode::IndirectIndexed,
                                          AccessType::Write>()),
              0x1230);
    EXPECT_EQ(m_cpu.cycles(),
              4); // 4 cycles even though no page boundary was crossed
}

}
