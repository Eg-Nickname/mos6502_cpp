#pragma once

#include "../Cpu.hpp"
#include "mem_acces.tpp"

namespace Mech {

template <Byte Op>
    requires((Op & 0x03) == 0x02)
void Cpu::exec_rmw() {
    constexpr Byte l_groupRow = (Op >> 5) & 0x07;
    constexpr Byte l_addrMode = (Op >> 2) & 0x07;

    if constexpr (l_addrMode == 4 or
                  (l_addrMode == 2 and l_groupRow <= 3)) { // STP
        m_halted = true;
        return;
    }

    constexpr std::array<AddresMode, 8> l_rmwModes = {
        AddresMode::Immediate,
        AddresMode::Zp,
        AddresMode::Implied,
        AddresMode::Abs,
        AddresMode::Implied,
        l_groupRow == 4 or l_groupRow == 5 ? AddresMode::ZpY : AddresMode::ZpX,
        AddresMode::Implied,
        l_groupRow == 4 or l_groupRow == 5 ? AddresMode::AbsY
                                           : AddresMode::AbsX,
    };

    constexpr AddresMode M = l_rmwModes[l_addrMode];

    if constexpr (((l_addrMode == 0 or l_addrMode == 6) and l_groupRow != 5 and
                   (l_addrMode == 6 and l_groupRow != 4)) or
                  (l_groupRow == 7 and l_addrMode == 3)) { // NOP
        read_param<M>();

    } else if constexpr (l_groupRow == 4 and l_addrMode == 2) { // TXA
        acc = x;
        ps.set_zn(acc);

    } else if constexpr (l_groupRow == 4 and l_addrMode == 6) { // TXS
        m_mem.write_byte(sp, x, m_cycles);

    } else if constexpr (l_groupRow == 5 and l_addrMode == 2) { // TAX
        x = acc;
        ps.set_zn(x);

    } else if constexpr (l_groupRow == 5 and l_addrMode == 6) { // TSX
        x = m_mem.read_byte(sp, m_cycles);
        ps.set_zn(x);

    } else if constexpr (Op == 0xCA) { // DEX
        x -= 1;
        ps.set_zn(x);

    } else if constexpr (l_groupRow == 4) { // STX
        const Word l_addr = get_addr<M, AccessType::Write>();
        m_mem.write_byte(l_addr, x, m_cycles);

    } else if constexpr (l_groupRow == 5) { // LDX
        x = read_param<M>();
        ps.set_zn(x);

    } else if constexpr (l_groupRow == 6) { // DEC
        const Byte l_addr = get_addr<M, AccessType::Write>();
        Byte l_result = m_mem.read_byte(l_addr, m_cycles);
        l_result -= 1;
        m_mem.write_byte(l_addr, l_result, m_cycles);
        ps.set_zn(l_result);

    } else if constexpr (l_groupRow == 7) { // INC
        const Byte l_addr = get_addr<M, AccessType::Write>();
        Byte l_result = m_mem.read_byte(l_addr, m_cycles);
        l_result += 1;
        m_mem.write_byte(l_addr, l_result, m_cycles);
        ps.set_zn(l_result);

        // All of this fuctions share the logic togeter differing only in some
        // behaviour that could be easily abstracted away.
    } else { // ASL ROL LSR ROR
        const Byte l_addr =
            get_addr<M,
                     AccessType::Write>(); // Safe for implied mode as it does
                                           // nothing. For implied addresing
                                           // mode we discard this result

        // Depending on addresing mode we operate directly on accumulator or on
        // some value in memory
        Byte l_result = M != AddresMode::Implied
                            ? m_mem.read_byte(l_addr, m_cycles)
                            : acc; // TODO consider some form of abstraction for
                                   // methods that take addres

        // 0 row bit gives information if we use the carry as shifted in bit
        const Byte l_shiftedInBit =
            l_groupRow & 0x01 ? ps.read_flag(Flags::Carry) : 0;

        ps.set_flag(Flags::Carry,
                    l_groupRow & 0x02 ? l_result & 0x80 : l_result & 0x01);

        //   1 row bit gives information on direction of shifted bit
        l_result = l_groupRow & 0x02 ? l_result >> 1 : l_result << 1;
        l_result |= l_shiftedInBit;
        ps.set_zn(l_result);

        if constexpr (M != AddresMode::Implied) {
            m_mem.write_byte(l_addr, l_result, m_cycles);
        } else {
            acc = l_result;
        }
    }
    return;
}

}