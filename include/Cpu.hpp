#pragma once

#include <stdckdint.h>

#include "Memory.hpp"
#include "ProcesorStatus.hpp"
#include "def.hpp"

namespace Mech {

class Cpu {
    public:
    Word pc;
    Byte sp;
    Byte acc;
    Byte x;
    Byte y;
    ProcesorStatus ps;

    bool m_halted;

    Cpu(Memory& p_mem, size_t& p_cycles)
        : sp(0xFF), m_mem(p_mem), m_cycles(p_cycles) {}

    protected:
    template <AddresMode IdxMode, AccessType Access = AccessType::Read>
    Word get_addr();

    template <AddresMode IdxMode>
    Byte read_param();

    private:
    template <AccessType Access = AccessType::Read>
    Word get_abs_reg(Byte p_register);

    protected:
    using Handler = void (Cpu::*)();

    void push_stack(Byte p_value);
    Byte pop_stack();
    void push_pc_stack(Word p_pc);
    Word pop_pc_stack();

    template <Byte Op>
        requires(0xFF >= Op)
    void exec();

    template <Byte Op>
        requires((Op & 0x03) == 0x00 and Op != 0x9C)
    void exec_ctrl();

    template <Byte Op>
        requires((Op & 0x03) == 0x01)
    void exec_alu();

    template <Byte Op>
        requires((Op & 0x03) == 0x02)
    void exec_rmw();

    template <Byte Op>
        requires((Op & 0x03) == 0x03 or Op == 0x9C)
    void exec_unoficial();

    template <std::size_t... Is>
    static constexpr std::array<Handler, 256>
    make_table(std::index_sequence<Is...>) {
        return {&Cpu::exec<static_cast<Byte>(Is)>...};
    }

    public:
    void execute(Byte opcode) {
        static constexpr auto kDispatchTable =
            make_table(std::make_index_sequence<256>{});
        (this->*kDispatchTable[opcode])();
    }

    protected:
    Memory& m_mem;
    size_t& m_cycles;
};

// Dynamic opcodes generation using decomposition of mos6502
// https://www.nesdev.org/wiki/CPU_unofficial_opcodes
template <Byte Op>
    requires(0xFF >= Op)
void Cpu::exec() {
    constexpr Byte l_opType = Op & 0x03;

    if constexpr (l_opType == 0x00 and Op != 0x9C) {
        exec_ctrl<Op>();
    } else if constexpr (l_opType == 0x01) {
        exec_alu<Op>();
    } else if constexpr (l_opType == 0x02) {
        exec_rmw<Op>();
    } else {
        exec_unoficial<Op>();
    }
}

}

#include "Cpu/exec_alu.tpp"
#include "Cpu/exec_ctrl.tpp"
#include "Cpu/exec_rmw.tpp"
#include "Cpu/exec_unoficial.tpp"
