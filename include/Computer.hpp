#pragma once

#include <exception>

#include "Cpu.hpp"
#include "Memory.hpp"
#include "ProcesorStatus.hpp"
#include "def.hpp"

namespace Mech {
class Computer {
    public:
    Computer() : m_cpu(m_mem, m_cycles) {}

    protected:
    Memory m_mem;
    size_t m_cycles = 0;
    Cpu m_cpu;
};

}
