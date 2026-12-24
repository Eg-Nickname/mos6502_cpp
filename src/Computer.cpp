#include "Cpu.hpp"

namespace Mech {

template <>
Byte Cpu::read_param<AddresMode::Immediate>() {
    ++pc;
    return m_mem.read_byte(pc, m_cycles);
}

template <>
Byte Cpu::read_param<AddresMode::Implied>() {
    return 0; // Dummy value to be returned
}

template <>
Byte Cpu::read_param<AddresMode::Accumulator>() {
    // TODO account for cycles used with this mode
    return acc;
}

}
