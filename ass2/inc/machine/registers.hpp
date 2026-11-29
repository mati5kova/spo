#pragma once
#include <cstdint>

using Word24 = uint32_t;
constexpr Word24 WORD24_MASK = 0x00FFFFFF;

using Word48 = uint64_t;
constexpr Word48 WORD48_MASK = 0x0000FFFFFFFFFFFFULL;

// pomembno da se uporabi pri VSAKEM pisanju v kateri koli register
constexpr Word24 mask24(const Word24 value) {
    return value & WORD24_MASK;
}

constexpr int32_t signed24(Word24 value) {
    value &= WORD24_MASK;
    if (value & 0x00800000) {
        return static_cast<int32_t>(value) - 0x01000000;
    }
    return static_cast<int32_t>(value);
}

constexpr Word48 mask48(const Word48 value) {
    return value & WORD48_MASK;
}

struct Registers {
    Word24 A = 0;
    Word24 X = 0;
    Word24 L = 0;
    Word24 B = 0;
    Word24 S = 0;
    Word24 T = 0;
    Word48 F = 0;

    Word24 PC = 0;
    Word24 SW = 0;
};

enum Reg : int {
    REG_A = 0,
    REG_X = 1,
    REG_L = 2,
    REG_B = 3,
    REG_S = 4,
    REG_T = 5,
    REG_F = 6,
    REG_PC = 8,
    REG_SW = 9
};
