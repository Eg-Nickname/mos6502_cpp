#pragma once

#include "def.hpp"
#include <limits>
namespace Mech {

enum class Flags {
    Carry,
    Zero,
    InterruptDisable,
    DecimalMode,
    BreakCommand,
    Overflow,
    Negative
};

class ProcesorStatus {
    public:
    // Bitflag 5 is not used and always set to true
    ProcesorStatus() : m_flags{0b00100000} {};
    constexpr operator Byte() const noexcept { return m_flags; }

    constexpr bool read_flag(const Flags p_flag) const {
        const size_t l_flagPos = get_flag_bit(p_flag);
        return this->m_flags >> l_flagPos & 1;
    }

    constexpr void set_flag(const Flags p_flag, const bool p_value) {
        const size_t l_flagPos = get_flag_bit(p_flag);
        if (p_value) {
            m_flags |= 1 << l_flagPos;
        } else {
            const Byte mask =
                std::numeric_limits<Byte>::max() ^ (1 << l_flagPos);
            m_flags &= mask;
        }
    }

    private:
    constexpr size_t get_flag_bit(const Flags p_flag) const {
        switch (p_flag) {
        case Flags::Carry:
            return 0;
        case Flags::Zero:
            return 1;
        case Flags::InterruptDisable:
            return 2;
        case Flags::DecimalMode:
            return 3;
        case Flags::BreakCommand:
            return 4;
        case Flags::Overflow:
            return 6;
        case Flags::Negative:
            return 7;
        }
    }

    Byte m_flags;
};
}
