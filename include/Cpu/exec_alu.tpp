#pragma once

#include "../Cpu.hpp"
#include "mem_acces.tpp"

namespace Mech {

template <Byte Op>
    requires((Op & 0x03) == 0x01)
void Cpu::exec_alu() {
    constexpr Byte l_groupRow = (Op >> 5) & 0x07;
    constexpr Byte l_addrMode = (Op >> 2) & 0x07;

    if constexpr (Op == 0x89) { // NOP
        read_param<AddresMode::Immediate>();
        return;
    }

    constexpr std::array<AddresMode, 8> l_aluModes = {
        AddresMode::IndexedIndirect,
        AddresMode::Zp,
        AddresMode::Immediate,
        AddresMode::Abs,
        AddresMode::IndirectIndexed,
        AddresMode::ZpX,
        AddresMode::AbsY,
        AddresMode::AbsX,
    };
    constexpr AddresMode M = l_aluModes[l_addrMode];

    if constexpr (l_groupRow == 0) { // OR
        const Byte l_param = read_param<M>();
        acc = acc | l_param;
        ps.set_zn(acc);

    } else if constexpr (l_groupRow == 1) { // AND
        const Byte l_param = read_param<M>();
        acc = acc & l_param;
        ps.set_zn(acc);

    } else if constexpr (l_groupRow == 2) { // EOR
        const Byte l_param = read_param<M>();
        acc = acc ^ l_param;
        ps.set_zn(acc);

    } else if constexpr (l_groupRow == 3) { // ADC
        const Byte l_param = read_param<M>();
        Byte l_result = 0;

        const bool l_carry =
            ckd_add(&l_result, acc, l_param) ||
            ckd_add(&l_result, l_result,
                    static_cast<Byte>(ps.read_flag(Flags::Carry)));

        const bool l_overflow = (l_result ^ acc) & (l_result ^ l_param) & 0x80;

        acc = l_result;
        ps.set_flag(Flags::Carry, l_carry);
        ps.set_zn(acc);
        ps.set_flag(Flags::Overflow, l_overflow);

    } else if constexpr (l_groupRow == 4) { // STA
        const Word l_addr = get_addr<M, AccessType::Write>();
        m_mem.write_byte(l_addr, acc, m_cycles);

    } else if constexpr (l_groupRow == 5) { // LDA
        acc = read_param<M>();
        ps.set_zn(acc);

    } else if constexpr (l_groupRow == 6) { // CMP
        const Byte l_param = read_param<M>();

        ps.set_flag(Flags::Carry, acc >= l_param);
        ps.set_flag(Flags::Zero, acc == l_param);
        ps.set_flag(Flags::Negative, acc < l_param);

    } else if constexpr (l_groupRow == 7) { // SBC
        const Byte l_param = read_param<M>();
        Byte l_result = 0;

        const bool l_carry =
            ckd_sub(&l_result, acc, l_param) ||
            ckd_sub(&l_result, l_result,
                    static_cast<Byte>(not ps.read_flag(Flags::Carry)));

        const bool l_overflow =
            (l_result ^ acc) & (l_result ^ (not acc)) & 0x80;

        acc = l_result;
        ps.set_flag(Flags::Carry, l_carry);
        ps.set_zn(acc);
        ps.set_flag(Flags::Overflow, l_overflow);
    }
    return;
}

}
