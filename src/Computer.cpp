#include "Computer.hpp"

namespace Mech {

template <>
Word Computer::get_addr<IndexModes::Zp>() {
    ++m_cpu.pc;
    return m_mem.read_byte(m_cpu.pc, m_cycles);
}

template <>
Word Computer::get_addr<IndexModes::ZpX>() {
    Byte l_zp_addr = get_addr<IndexModes::Zp>();

    ++m_cycles;
    return static_cast<Byte>(l_zp_addr + m_cpu.x);
}

template <>
Word Computer::get_addr<IndexModes::ZpY>() {
    Byte l_zp_addr = get_addr<IndexModes::Zp>();

    ++m_cycles;
    return static_cast<Byte>(l_zp_addr + m_cpu.y);
}

template <>
Word Computer::get_addr<IndexModes::Abs>() {
    ++m_cpu.pc;
    Word l_abs_addr = m_mem.read_word(m_cpu.pc, m_cycles);
    ++m_cpu.pc; // Align pc to correct place aftear reading two bytes
    return l_abs_addr;
}

template <>
Word Computer::get_addr<IndexModes::AbsX>() {
    return get_abs_reg(m_cpu.x);
}

template <>
Word Computer::get_addr<IndexModes::AbsY>() {
    return get_abs_reg(m_cpu.y);
}

template <>
Word Computer::get_addr<IndexModes::IndexedIndirect>() {
    Byte l_zp_ptr = static_cast<Byte>(get_addr<IndexModes::Zp>() + m_cpu.x);
    ++m_cycles;

    Byte l_lsb = m_mem.read_byte(l_zp_ptr, m_cycles);
    Byte l_msb = m_mem.read_byte(static_cast<Byte>(l_zp_ptr + 1), m_cycles);

    return (static_cast<Word>(l_msb) << 8) | l_lsb;
}

template <>
Word Computer::get_addr<IndexModes::IndirectIndexed>() {
    Byte l_zp_addr = get_addr<IndexModes::Zp>();

    Byte l_mem_lsfb = m_mem.read_byte(l_zp_addr, m_cycles);
    Byte l_mem_msfb =
        m_mem.read_byte(static_cast<Byte>(l_zp_addr + 1), m_cycles);

    Byte l_lsb_add_result;
    if (ckd_add(&l_lsb_add_result, l_mem_lsfb, m_cpu.y)) {
        ++m_cycles;
        l_mem_msfb += 1;
    }

    return (static_cast<Word>(l_mem_msfb) << 8) | l_lsb_add_result;
}

Word Computer::get_abs_reg(Byte p_register) {
    ++m_cpu.pc;
    Byte l_abs_lsb = m_mem.read_byte(m_cpu.pc, m_cycles);
    ++m_cpu.pc;
    Byte l_abs_msb = m_mem.read_byte(m_cpu.pc, m_cycles);

    Byte l_lsb_add_result;
    if (ckd_add(&l_lsb_add_result, l_abs_lsb, p_register)) {
        ++m_cycles;
        l_abs_msb += 1;
    }

    return static_cast<Word>(l_abs_msb) << 8 | l_lsb_add_result;
}

template <>
Byte Computer::read_param<IndexModes::Im>() {
    ++m_cpu.pc;
    return m_mem.read_byte(m_cpu.pc, m_cycles);
}

}