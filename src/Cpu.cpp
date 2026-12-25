#include "Cpu.hpp"

namespace Mech {
void Cpu::push_stack(Byte p_value) {
    m_mem.write_byte(0x01 | sp, p_value, m_cycles);
    sp += 1;
}
Byte Cpu::pop_stack() {
    sp -= 1;
    return m_mem.read_byte(0x01 | sp, m_cycles);
}

void Cpu::push_pc_stack(Word p_pc) {
    push_stack((p_pc + 2) >> 8);
    push_stack(static_cast<Byte>(p_pc + 2));
}

Word Cpu::pop_pc_stack() {
    return static_cast<Word>(pop_stack()) << 8 | pop_stack();
}

}