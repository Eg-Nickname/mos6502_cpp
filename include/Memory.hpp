#pragma once

#include "Cpu.hpp"
#include "def.hpp"
#include <array>

namespace Mech {

// https://www.nesdev.org/wiki/CPU_addressing_modes
enum class AddresMode : Byte {

    Immediate,       // Immediate
    Zp,              // PEEK(arg)
    ZpX,             // PEEK((arg + X) % 256)
    ZpY,             // PEEK((arg + Y) % 256)
    Abs,             // PEEK(arg)
    AbsX,            // PEEK(arg + X)
    AbsY,            // PEEK(arg + Y)
    IndexedIndirect, // PEEK(PEEK((arg + X) % 256) + PEEK((arg + X + 1) % 256) *
                     // 256)
    IndirectIndexed, // PEEK(PEEK(arg) + PEEK((arg + 1) % 256) * 256 + Y)
    Implied,         // Instruction does not take any parameter
    Accumulator,     // Intruction operates on Accumulator
    Relative,        // Instruction reads adress relative to PC
    Indirect,        // Used for JMP
};

enum class AccessType { Read, Write };

class Memory {
    public:
    void write_byte(Word p_addres, Byte p_data, size_t& p_cycles) {
        ++p_cycles;
        m_data[p_addres] = p_data;
    }

    void write_word(Word p_addres, Word p_data, size_t& p_cycles) {
        p_cycles += 2;
        m_data[p_addres] = static_cast<Byte>(p_data & 0x00FF);
        m_data[(p_addres + 1)] = static_cast<Byte>(p_data >> 8);
    }

    Byte read_byte(Word p_addres, size_t& p_cycles) const {
        ++p_cycles;
        return m_data[p_addres];
    }
    Word read_word(Word p_addres, size_t& p_cycles) const {
        p_cycles += 2;
        return static_cast<Word>(m_data[p_addres]) |
               static_cast<Word>(m_data[p_addres + 1]) << 8;
    }

    protected:
    const Byte& operator[](size_t p_index) const { return m_data[p_index]; }
    Byte& operator[](size_t p_index) { return m_data[p_index]; }

    std::array<Byte, MAX_MEMORY> m_data;
};

}
