#pragma once

#include "../Cpu.hpp"
#include "mem_acces.tpp"

namespace Mech {
template <Byte Op>
    requires((Op & 0x03) == 0x00)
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
    }
}

}