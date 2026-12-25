#pragma once

#include "../Cpu.hpp"
#include "mem_acces.tpp"

namespace Mech {
template <Byte Op>
    requires((Op & 0x03) == 0x03 or Op == 0x9C)
void Cpu::exec_unoficial() {
    return; // TODO
}

}