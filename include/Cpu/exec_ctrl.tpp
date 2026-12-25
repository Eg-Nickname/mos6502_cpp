#pragma once

#include "../Cpu.hpp"
#include "mem_acces.tpp"
#include <bit>

namespace Mech {

template <Byte Op>
    requires((Op & 0x03) == 0x00 and Op != 0x9C)
void Cpu::exec_ctrl() {
    constexpr Byte l_groupRow = (Op >> 5) & 0x07;
    constexpr Byte l_addrMode = (Op >> 2) & 0x07;

    constexpr std::array<AddresMode, 8> l_ctrlModes = {
        l_groupRow == 1 ? AddresMode::Abs : AddresMode::Immediate,
        AddresMode::Zp,
        AddresMode::Implied,
        l_groupRow == 3 ? AddresMode::Indirect : AddresMode::Abs,
        AddresMode::Relative,
        AddresMode::ZpX,
        AddresMode::Implied,
        AddresMode::AbsX,
    };

    constexpr AddresMode M = l_ctrlModes[l_addrMode];

    if constexpr (((l_addrMode == 5 or l_addrMode == 7) and
                   (l_groupRow != 4 or l_groupRow != 5)) or
                  (l_addrMode == 1 and l_groupRow < 4 and l_groupRow != 1) or
                  (l_groupRow == 0 and l_addrMode == 3) or
                  (l_groupRow == 4 and l_addrMode == 0)) { // NOP
        read_param<M>();

    } else if constexpr (Op == 0x00) { // BRK
        push_pc_stack(pc);
        push_stack(ps | 0b00110000);
        ps.set_flag(Flags::InterruptDisable, true);
        m_cycles += 3;

    } else if constexpr (Op == 0x20) { // JSR
        push_pc_stack(pc);
        pc = m_mem.read_word(++pc, m_cycles);

    } else if constexpr (Op == 0x40) { // RTI
        ps = ps | (pop_stack() & 0b11001111);
        pc = pop_pc_stack();

    } else if constexpr (Op == 0x40) { // RTS
        pc = pop_pc_stack() + 1;

    } else if constexpr (Op == 0x08) { // PHP
        push_stack(ps | 0b00110000);

    } else if constexpr (Op == 0x28) { // PLP
        ps = pop_stack() & 0b11001111;

    } else if constexpr (Op == 0x48) { // PHA
        push_stack(acc);

    } else if constexpr (Op == 0x68) { // PLA
        acc = pop_stack();
        ps.set_zn(acc);

    } else if constexpr (Op == 0x68) { // DEY
        --y;
        ps.set_zn(y);

    } else if constexpr (Op == 0x68) { // TAY
        y = acc;
        ps.set_zn(y);

    } else if constexpr (Op == 0x68) { // INY
        ++y;
        ps.set_zn(y);

    } else if constexpr (Op == 0x68) { // INX
        ++x;
        ps.set_zn(x);
    } else if constexpr (Op == 0x18) { // CLC
        ps.set_flag(Flags::Carry, false);

    } else if constexpr (Op == 0x38) { // SEC
        ps.set_flag(Flags::Carry, true);

    } else if constexpr (Op == 0x58) { // CLI
        ps.set_flag(Flags::InterruptDisable, false);

    } else if constexpr (Op == 0x78) { // SEI
        ps.set_flag(Flags::InterruptDisable, true);

    } else if constexpr (Op == 0x98) { // TYA
        acc = y;
        ps.set_zn(acc);

    } else if constexpr (Op == 0xB8) { // CLV
        ps.set_flag(Flags::Overflow, false);

    } else if constexpr (Op == 0xD8) { // CLD
        ps.set_flag(Flags::DecimalMode, false);

    } else if constexpr (Op == 0xF8) { // SED
        ps.set_flag(Flags::DecimalMode, true);

        // BRANCH INSTRUCTIONS
    } else if constexpr (l_addrMode == 4) {
        bool l_branchTaken = false;
        // Opcode dependant decision
        if constexpr (Op == 0x10) {
        } else if constexpr (Op == 0x0) { // BPL
            l_branchTaken = !ps.read_flag(Flags::Negative);
        } else if constexpr (Op == 0x0) { // BMI
            l_branchTaken = ps.read_flag(Flags::Negative);
        } else if constexpr (Op == 0x0) { // BVC
            l_branchTaken = !ps.read_flag(Flags::Overflow);
        } else if constexpr (Op == 0x0) { // BVS
            l_branchTaken = ps.read_flag(Flags::Overflow);
        } else if constexpr (Op == 0x0) { // BCC
            l_branchTaken = !ps.read_flag(Flags::Carry);
        } else if constexpr (Op == 0x0) { // BCS
            l_branchTaken = ps.read_flag(Flags::Carry);
        } else if constexpr (Op == 0x0) { // BNE
            l_branchTaken = !ps.read_flag(Flags::Zero);
        } else if constexpr (Op == 0x0) { // BEQ
            l_branchTaken = ps.read_flag(Flags::Zero);
        }

        Byte l_offset = read_param<AddresMode::Immediate>();
        if (l_branchTaken) {
            // l_offset is signed
            Word l_newPc = pc + (0x7F & l_offset) - (0x80 & l_offset);
            if ((pc & 0xFF00) != (l_newPc & 0xFF00)) {
                ++m_cycles;
            }
        }

    } else if constexpr (l_groupRow == 2) { // BIT
        const Byte l_param = read_param<M>();
        ps.set_flag(Flags::Zero, (acc & l_param) == 0);
        ps.set_flag(Flags::Overflow, (l_param >> 6) & 1);
        ps.set_flag(Flags::Negative, (l_param >> 7) & 1);

    } else if constexpr (Op == 0x4C or Op == 0x6C) { // JMP
        pc = get_addr<M>();

    } else if constexpr (l_groupRow == 4) { // STY
        const Word l_addr = get_addr<M, AccessType::Write>();
        m_mem.write_byte(l_addr, y, m_cycles);

    } else if constexpr (l_groupRow == 5) { // LDY
        y = read_param<M>();
        ps.set_zn(y);
    } else if constexpr (l_groupRow > 5) { // CPY
        const Byte l_param = read_param<M>();
        const Byte l_reg = l_groupRow == 5 ? y : x;
        const Byte l_result = l_reg - l_param;
        ps.set_zn(l_result);
        ps.set_flag(Flags::Carry, l_reg >= l_param);
    }
}
}