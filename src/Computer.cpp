#include "Computer.hpp"
#include "Memory.hpp"

namespace Mech {

template <>
Byte Computer::read_param<AddresMode::Immediate>() {
    ++m_cpu.pc;
    return m_mem.read_byte(m_cpu.pc, m_cycles);
}

template <>
Byte Computer::read_param<AddresMode::Implied>() {
    return 0; // Dummy value to be returned
}

template <>
Byte Computer::read_param<AddresMode::Accumulator>() {
    // TODO account for cycles used with this mode
    return m_cpu.acc;
}

}