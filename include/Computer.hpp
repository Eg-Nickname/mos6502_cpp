#pragma once

#include <stdckdint.h>

#include "Cpu.hpp"
#include "Memory.hpp"
#include "def.hpp"

namespace Mech {
class Computer {
    protected:
    template <IndexModes IdxMode>
    Word get_addr();

    template <IndexModes IdxMode>
    Byte read_param();

    private:
    Word get_abs_reg(Byte p_register);

    protected:
    Cpu m_cpu;
    Memory m_mem;
    size_t m_cycles;
};

template <>
Word Computer::get_addr<IndexModes::Zp>();

template <>
Word Computer::get_addr<IndexModes::ZpX>();

template <>
Word Computer::get_addr<IndexModes::ZpY>();

template <>
Word Computer::get_addr<IndexModes::Abs>();

template <>
Word Computer::get_addr<IndexModes::AbsX>();

template <>
Word Computer::get_addr<IndexModes::AbsY>();

template <>
Word Computer::get_addr<IndexModes::IndexedIndirect>();

template <>
Word Computer::get_addr<IndexModes::IndirectIndexed>();

template <IndexModes IdxMode>
Byte Computer::read_param() {
    Word l_addr = get_addr<IdxMode>();
    return m_mem.read_byte(l_addr, m_cycles);
}

template <>
Byte Computer::read_param<IndexModes::Im>();

}
