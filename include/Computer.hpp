#pragma once

#include <exception>
#include <stdckdint.h>

#include "Cpu.hpp"
#include "Memory.hpp"
#include "ProcesorStatus.hpp"
#include "def.hpp"

namespace Mech {
class Computer {
    protected:
    template <AddresMode IdxMode, AccessType Access = AccessType::Read>
    Word get_addr();

    template <AddresMode IdxMode>
    Byte read_param();

    private:
    template <AccessType Access = AccessType::Read>
    Word get_abs_reg(Byte p_register);

    protected:
    Cpu m_cpu;
    Memory m_mem;
    size_t m_cycles;
    bool m_halted;

    private:
    using Handler = void (Computer::*)();

    template <Byte Op>
    void exec();

    template <Byte Op>
    void exec_ctrl();

    template <Byte Op>
    void exec_alu();

    template <Byte Op>
    void exec_rmw();

    template <Byte Op>
    void exec_unoficial();

    template <std::size_t... Is>
    static constexpr std::array<Handler, 256>
    make_table(std::index_sequence<Is...>) {
        return {&Computer::exec<static_cast<Byte>(Is)>...};
    }

    public:
    void execute(Byte opcode) {
        static constexpr auto kDispatchTable =
            make_table(std::make_index_sequence<256>{});
        (this->*kDispatchTable[opcode])();
    }
};

template <AddresMode Idx, AccessType Access>
Word Computer::get_addr() {
    if constexpr (Idx == AddresMode::Zp) {
        ++m_cpu.pc;
        return m_mem.read_byte(m_cpu.pc, m_cycles);

    } else if constexpr (Idx == AddresMode::ZpX) {
        Byte l_zp_addr = get_addr<AddresMode::Zp>();
        ++m_cycles;
        return static_cast<Byte>(l_zp_addr + m_cpu.x);

    } else if constexpr (Idx == AddresMode::ZpY) {
        Byte l_zp_addr = get_addr<AddresMode::Zp>();
        ++m_cycles;
        return static_cast<Byte>(l_zp_addr + m_cpu.y);

    } else if constexpr (Idx == AddresMode::Abs) {
        ++m_cpu.pc;
        Word l_abs_addr = m_mem.read_word(m_cpu.pc, m_cycles);
        ++m_cpu.pc;
        return l_abs_addr;

    } else if constexpr (Idx == AddresMode::AbsX) {
        return get_abs_reg<Access>(m_cpu.x);

    } else if constexpr (Idx == AddresMode::AbsY) {
        return get_abs_reg<Access>(m_cpu.y);

    } else if constexpr (Idx == AddresMode::IndexedIndirect) {
        Byte l_zp_ptr = static_cast<Byte>(get_addr<AddresMode::Zp>() + m_cpu.x);
        ++m_cycles;

        Byte l_lsb = m_mem.read_byte(l_zp_ptr, m_cycles);
        Byte l_msb = m_mem.read_byte(static_cast<Byte>(l_zp_ptr + 1), m_cycles);
        return (static_cast<Word>(l_msb) << 8) | l_lsb;

    } else if constexpr (Idx == AddresMode::IndirectIndexed) {
        Byte l_zp_addr = get_addr<AddresMode::Zp>();

        Byte l_mem_lsfb = m_mem.read_byte(l_zp_addr, m_cycles);
        Byte l_mem_msfb =
            m_mem.read_byte(static_cast<Byte>(l_zp_addr + 1), m_cycles);

        Byte l_lsb_add_result;
        bool l_crossed = ckd_add(&l_lsb_add_result, l_mem_lsfb, m_cpu.y);
        if (l_crossed) {
            l_mem_msfb += 1;
        }

        if constexpr (Access == AccessType::Write) {
            ++m_cycles;
        } else if (l_crossed) {
            ++m_cycles;
        }

        return (static_cast<Word>(l_mem_msfb) << 8) | l_lsb_add_result;
    } else {
        return 0xFFFF;
    }
}

template <AccessType Access>
Word Computer::get_abs_reg(Byte p_register) {
    ++m_cpu.pc;
    Byte l_abs_lsb = m_mem.read_byte(m_cpu.pc, m_cycles);
    ++m_cpu.pc;
    Byte l_abs_msb = m_mem.read_byte(m_cpu.pc, m_cycles);

    Byte l_lsb_add_result;
    const bool l_overflow = ckd_add(&l_lsb_add_result, l_abs_lsb, p_register);

    l_abs_msb += l_overflow;

    if constexpr (AccessType::Read == Access) {
        m_cycles += l_overflow;
    } else {
        ++m_cycles;
    }

    return static_cast<Word>(l_abs_msb) << 8 | l_lsb_add_result;
}

template <AddresMode IdxMode>
Byte Computer::read_param() {
    Word l_addr = get_addr<IdxMode>();
    return m_mem.read_byte(l_addr, m_cycles);
}

template <>
Byte Computer::read_param<AddresMode::Immediate>();

template <>
Byte Computer::read_param<AddresMode::Implied>();

template <>
Byte Computer::read_param<AddresMode::Accumulator>();

// Dynamic opcodes generation using decomposition of mos6502
// https://www.nesdev.org/wiki/CPU_unofficial_opcodes
template <Byte Op>
void Computer::exec() {
    constexpr Byte l_opType = Op & 0x03;

    if constexpr (l_opType == 0x00) {
        exec_ctrl<Op>();
    } else if constexpr (l_opType == 0x01) {
        exec_alu<Op>();
    } else if constexpr (l_opType == 0x10) {
        exec_rmw<Op>();
    } else {
        exec_unoficial<Op>();
    }
}

template <Byte Op>
void Computer::exec_alu() {
    constexpr Byte l_groupRow = (Op >> 5) & 0x07;
    constexpr Byte l_addrMode = (Op >> 2) & 0x07;

    if constexpr (Op == 0x89) { // NOP
        read_param<AddresMode::Immediate>();
        return;
    }

    constexpr std::array<AddresMode, 8> l_aluModes = {
        AddresMode::IndexedIndirect,
        AddresMode::Zp,
        AddresMode::Immediate,
        AddresMode::Abs,
        AddresMode::IndirectIndexed,
        AddresMode::ZpX,
        AddresMode::AbsY,
        AddresMode::AbsX,
    };
    constexpr AddresMode M = l_aluModes[l_addrMode];

    if constexpr (l_groupRow == 0) { // OR
        const Byte l_param = read_param<M>();
        m_cpu.acc = m_cpu.acc | l_param;
        m_cpu.ps.set_zn(m_cpu.acc);

    } else if constexpr (l_groupRow == 1) { // AND
        const Byte l_param = read_param<M>();
        m_cpu.acc = m_cpu.acc & l_param;
        m_cpu.ps.set_zn(m_cpu.acc);

    } else if constexpr (l_groupRow == 2) { // EOR
        const Byte l_param = read_param<M>();
        m_cpu.acc = m_cpu.acc ^ l_param;
        m_cpu.ps.set_zn(m_cpu.acc);

    } else if constexpr (l_groupRow == 3) { // ADC
        const Byte l_param = read_param<M>();
        Byte l_result = 0;

        const bool l_carry =
            ckd_add(&l_result, m_cpu.acc, l_param) |
            ckd_add(&l_result, l_result,
                    static_cast<Byte>(m_cpu.ps.read_flag(Flags::Carry)));

        const bool l_overflow =
            (l_result ^ m_cpu.acc) & (l_result ^ l_param) & 0x80;

        m_cpu.acc = l_result;
        m_cpu.ps.set_flag(Flags::Carry, l_carry);
        m_cpu.ps.set_zn(m_cpu.acc);
        m_cpu.ps.set_flag(Flags::Overflow, l_overflow);

    } else if constexpr (l_groupRow == 4) { // STA
        const Word l_addr = get_addr<M, AccessType::Write>();
        m_mem.write_byte(l_addr, m_cpu.acc, m_cycles);

    } else if constexpr (l_groupRow == 5) { // LDA
        m_cpu.acc = read_param<M>();
        m_cpu.ps.set_zn(m_cpu.acc);

    } else if constexpr (l_groupRow == 6) { // CMP
        const Byte l_param = read_param<M>();

        m_cpu.ps.set_flag(Flags::Carry, m_cpu.acc >= l_param);
        m_cpu.ps.set_flag(Flags::Zero, m_cpu.acc == l_param);
        m_cpu.ps.set_flag(Flags::Negative, m_cpu.acc < l_param);

    } else if constexpr (l_groupRow == 7) { // SBC
        const Byte l_param = read_param<M>();
        Byte l_result = 0;

        const bool l_carry =
            ckd_sub(&l_result, m_cpu.acc, l_param) |
            ckd_sub(&l_result, l_result,
                    static_cast<Byte>(not m_cpu.ps.read_flag(Flags::Carry)));

        const bool l_overflow =
            (l_result ^ m_cpu.acc) & (l_result ^ (not m_cpu.acc)) & 0x80;

        m_cpu.acc = l_result;
        m_cpu.ps.set_flag(Flags::Carry, l_carry);
        m_cpu.ps.set_zn(m_cpu.acc);
        m_cpu.ps.set_flag(Flags::Overflow, l_overflow);
    }
    return;
}

template <Byte Op>
void Computer::exec_rmw() {
    constexpr Byte l_groupRow = (Op >> 5) & 0x07;
    constexpr Byte l_addrMode = (Op >> 2) & 0x07;

    if constexpr (l_addrMode == 4 or
                  (l_addrMode == 2 and l_groupRow <= 3)) { // STP
        m_halted = true;
        return;
    }

    constexpr std::array<AddresMode, 8> l_rmwModes = {
        AddresMode::Immediate,
        AddresMode::Zp,
        AddresMode::Implied,
        AddresMode::Abs,
        AddresMode::Implied,
        l_groupRow == 4 or l_groupRow == 5 ? AddresMode::ZpY : AddresMode::ZpX,
        AddresMode::Implied,
        l_groupRow == 4 or l_groupRow == 5 ? AddresMode::AbsY
                                           : AddresMode::AbsX,
    };

    constexpr AddresMode M = l_rmwModes[l_addrMode];

    if constexpr (((l_addrMode == 0 or l_addrMode == 6) and l_groupRow != 5 and
                   (l_addrMode == 6 and l_groupRow != 4)) or
                  (l_groupRow == 7 and l_addrMode == 3)) { // NOP
        read_param<M>();

    } else if constexpr (l_groupRow == 4 and l_addrMode == 2) { // TXA
        m_cpu.acc = m_cpu.x;
        m_cpu.ps.set_zn(m_cpu.acc);

    } else if constexpr (l_groupRow == 4 and l_addrMode == 6) { // TXS
        m_mem.write_byte(m_cpu.sp, m_cpu.x, m_cycles);

    } else if constexpr (l_groupRow == 5 and l_addrMode == 2) { // TAX
        m_cpu.x = m_cpu.acc;
        m_cpu.ps.set_zn(m_cpu.x);

    } else if constexpr (l_groupRow == 5 and l_addrMode == 6) { // TSX
        m_cpu.x = m_mem.read_byte(m_cpu.sp, m_cycles);
        m_cpu.ps.set_zn(m_cpu.x);

    } else if constexpr (l_groupRow == 6) { // DEX
        m_cpu.x -= 1;
        m_cpu.ps.set_zn(m_cpu.x);

    } else if constexpr (l_groupRow == 7) { // INC
        const Byte l_addr = get_addr<M, AccessType::Write>();
        Byte l_result = m_mem.read_byte(l_addr, m_cycles);
        l_result += 1;
        m_mem.write_byte(l_addr, l_result, m_cycles);
        m_cpu.ps.set_zn(l_result >> 1);

        // All of this fuctions share the logic togeter differing only in some
        // behaviour that could be easily abstracted away.
    } else { // ASL ROL LSR ROR
        const Byte l_addr =
            get_addr<M,
                     AccessType::Write>(); // Safe for implied mode as it does
                                           // nothing. For implied addresing
                                           // mode we discard this result

        // Depending on addresing mode we operate directly on accumulator or on
        // some value in memory
        Byte l_result = M != AddresMode::Implied
                            ? m_mem.read_byte(l_addr, m_cycles)
                            : m_cpu.acc;

        // 0 row bit gives information if we use the carry as shifted in bit
        const Byte l_shiftedInBit =
            l_groupRow & 0x01 ? m_cpu.ps.read_flag(Flags::Carry) : 0;

        m_cpu.ps.set_flag(Flags::Carry, l_groupRow & 0x02 ? l_result & 0x80
                                                          : l_result & 0x01);

        //   1 row bit gives information on direction of shifted bit
        l_result = l_groupRow & 0x02 ? l_result >> 1 : l_result << 1;
        l_result |= l_shiftedInBit;
        m_cpu.ps.set_zn(l_result);

        if constexpr (M != AddresMode::Implied) {
            m_mem.write_byte(l_addr, l_result, m_cycles);
        } else {
            m_cpu.acc = l_result;
        }
    }
    return;
}

}
