#include "Computer.hpp"
#include "Memory.hpp"

namespace Mech {

template <>
Byte Computer::read_param<IndexModes::Im>() {
    ++m_cpu.pc;
    return m_mem.read_byte(m_cpu.pc, m_cycles);
}

}