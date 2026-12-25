#pragma once

#include "../Cpu.hpp"

namespace Mech {
    
template <AddresMode Idx, AccessType Access>
Word Cpu::get_addr() {
    if constexpr (Idx == AddresMode::Zp) {
        ++pc;
        return m_mem.read_byte(pc, m_cycles);

    } else if constexpr (Idx == AddresMode::ZpX) {
        Byte l_zp_addr = get_addr<AddresMode::Zp>();
        ++m_cycles;
        return static_cast<Byte>(l_zp_addr + x);

    } else if constexpr (Idx == AddresMode::ZpY) {
        Byte l_zp_addr = get_addr<AddresMode::Zp>();
        ++m_cycles;
        return static_cast<Byte>(l_zp_addr + y);

    } else if constexpr (Idx == AddresMode::Abs) {
        ++pc;
        Word l_abs_addr = m_mem.read_word(pc, m_cycles);
        ++pc;
        return l_abs_addr;

    } else if constexpr (Idx == AddresMode::AbsX) {
        return get_abs_reg<Access>(x);

    } else if constexpr (Idx == AddresMode::AbsY) {
        return get_abs_reg<Access>(y);

    } else if constexpr (Idx == AddresMode::IndexedIndirect) {
        Byte l_zp_ptr = static_cast<Byte>(get_addr<AddresMode::Zp>() + x);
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
        bool l_crossed = ckd_add(&l_lsb_add_result, l_mem_lsfb, y);
        if (l_crossed) {
            l_mem_msfb += 1;
        }

        if constexpr (Access == AccessType::Write) {
            ++m_cycles;
        } else if (l_crossed) {
            ++m_cycles;
        }

        return (static_cast<Word>(l_mem_msfb) << 8) | l_lsb_add_result;
    } else if (Idx == AddresMode::Indirect) {
        ++pc;
        const Word l_addr = m_mem.read_word(pc, m_cycles);
        return m_mem.read_word(l_addr, m_cycles);
    } else {
        return 0xFFFF;
    }
}

template <AccessType Access>
Word Cpu::get_abs_reg(Byte p_register) {
    ++pc;
    Byte l_abs_lsb = m_mem.read_byte(pc, m_cycles);
    ++pc;
    Byte l_abs_msb = m_mem.read_byte(pc, m_cycles);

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
Byte Cpu::read_param() {
    Word l_addr = get_addr<IdxMode>();
    return m_mem.read_byte(l_addr, m_cycles);
}

template <>
Byte Cpu::read_param<AddresMode::Immediate>();

template <>
Byte Cpu::read_param<AddresMode::Implied>();

template <>
Byte Cpu::read_param<AddresMode::Accumulator>();

}
