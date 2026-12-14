#pragma once

#include <stdckdint.h>

#include "Cpu.hpp"
#include "Memory.hpp"
#include "def.hpp"

namespace Mech {
class Computer {
    protected:
    template <IndexModes IdxMode, AccessType Access = AccessType::Read>
    Word get_addr();

    template <IndexModes IdxMode>
    Byte read_param();

    private:
    template <AccessType Access = AccessType::Read>
    Word get_abs_reg(Byte p_register);

    protected:
    Cpu m_cpu;
    Memory m_mem;
    size_t m_cycles;
};

template <IndexModes Idx, AccessType Access>
Word Computer::get_addr() {
    if constexpr (Idx == IndexModes::Zp) {
        ++m_cpu.pc;
        return m_mem.read_byte(m_cpu.pc, m_cycles);

    } else if constexpr (Idx == IndexModes::ZpX) {
        Byte l_zp_addr = get_addr<IndexModes::Zp>();
        ++m_cycles;
        return static_cast<Byte>(l_zp_addr + m_cpu.x);

    } else if constexpr (Idx == IndexModes::ZpY) {
        Byte l_zp_addr = get_addr<IndexModes::Zp>();
        ++m_cycles;
        return static_cast<Byte>(l_zp_addr + m_cpu.y);

    } else if constexpr (Idx == IndexModes::Abs) {
        ++m_cpu.pc;
        Word l_abs_addr = m_mem.read_word(m_cpu.pc, m_cycles);
        ++m_cpu.pc;
        return l_abs_addr;

    } else if constexpr (Idx == IndexModes::AbsX) {
        return get_abs_reg<Access>(m_cpu.x);

    } else if constexpr (Idx == IndexModes::AbsY) {
        return get_abs_reg<Access>(m_cpu.y);

    } else if constexpr (Idx == IndexModes::IndexedIndirect) {
        Byte l_zp_ptr = static_cast<Byte>(get_addr<IndexModes::Zp>() + m_cpu.x);
        ++m_cycles;

        Byte l_lsb = m_mem.read_byte(l_zp_ptr, m_cycles);
        Byte l_msb = m_mem.read_byte(static_cast<Byte>(l_zp_ptr + 1), m_cycles);
        return (static_cast<Word>(l_msb) << 8) | l_lsb;

    } else if constexpr (Idx == IndexModes::IndirectIndexed) {
        Byte l_zp_addr = get_addr<IndexModes::Zp>();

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

template <IndexModes IdxMode>
Byte Computer::read_param() {
    Word l_addr = get_addr<IdxMode>();
    return m_mem.read_byte(l_addr, m_cycles);
}

template <>
Byte Computer::read_param<IndexModes::Im>();

}
