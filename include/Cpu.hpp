#pragma once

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
};

}