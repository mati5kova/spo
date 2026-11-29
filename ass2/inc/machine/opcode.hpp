#pragma once

// @formatter:off
namespace opcode {
constexpr int OP_MASK = 0xFC; // zgornjih 6b je opcode
constexpr int XBPE_MASK = 0xF0;
constexpr int F3F4_OPCODE_MASK = 0xFC;
constexpr int EXTENDED_FORMAT_MASK = 0x10; // nad operandom

// F1
constexpr int FLOAT = 0xC0;
constexpr int FIX = 0xC4;
constexpr int NORM = 0xC8;
constexpr int SIO = 0xF0;
constexpr int HIO = 0xF4;
constexpr int TIO = 0xF8;

constexpr bool isF1(const int opcode) {
    switch (opcode) {
        case FLOAT: case FIX: case NORM:
        case SIO:   case HIO: case TIO: return true;
        default:                        return false;
    }
}

// F2
constexpr int ADDR = 0x90;
constexpr int SUBR = 0x94;
constexpr int MULR = 0x98;
constexpr int DIVR = 0x9C;
constexpr int COMPR = 0xA0;
constexpr int SHIFTL = 0xA4;
constexpr int SHIFTR = 0xA8;
constexpr int RMO = 0xAC;
constexpr int SVC = 0xB0;
constexpr int CLEAR = 0xB4;
constexpr int TIXR = 0xB8;

constexpr bool isF2(const int opcode) {
    switch (opcode) {
        case ADDR: case SUBR:  case MULR:
        case DIVR: case COMPR: case SHIFTL: case SHIFTR:
        case RMO:  case SVC:   case CLEAR:  case TIXR: return true;
        default:                                       return false;
    }
}

// SIC, F3, F4
constexpr int LDA = 0x00;
constexpr int LDX = 0x04;
constexpr int LDL = 0x08;
constexpr int STA = 0x0C;
constexpr int STX = 0x10;
constexpr int STL = 0x14;
constexpr int ADD = 0x18;
constexpr int SUB = 0x1C;
constexpr int MUL = 0x20;
constexpr int DIV = 0x24;
constexpr int COMP = 0x28;
constexpr int TIX = 0x2C;
constexpr int JEQ = 0x30;
constexpr int JGT = 0x34;
constexpr int JLT = 0x38;
constexpr int J = 0x3C;
constexpr int AND = 0x40;
constexpr int OR = 0x44;
constexpr int JSUB = 0x48;
constexpr int RSUB = 0x4C;
constexpr int LDCH = 0x50;
constexpr int STCH = 0x54;
constexpr int ADDF = 0x58;
constexpr int SUBF = 0x5C;
constexpr int MULF = 0x60;
constexpr int DIVF = 0x64;
constexpr int LDB = 0x68;
constexpr int LDS = 0x6C;
constexpr int LDF = 0x70;
constexpr int LDT = 0x74;
constexpr int STB = 0x78;
constexpr int STS = 0x7C;
constexpr int STF = 0x80;
constexpr int STT = 0x84;
constexpr int COMPF = 0x88;
constexpr int LPS = 0xD0;
constexpr int STI = 0xD4;
constexpr int RD = 0xD8;
constexpr int WD = 0xDC;
constexpr int TD = 0xE0;
constexpr int STSW = 0xE8;
constexpr int SSK = 0xEC;

constexpr bool isF3F4(const int opcode) {
    switch (opcode) {
        case LDA:  case LDX:  case LDL:  case STA:  case STX:   case STL:
        case ADD:  case SUB:  case MUL:  case DIV:  case COMP:  case TIX:
        case JEQ:  case JGT:  case JLT:  case J:    case AND:   case OR:
        case JSUB: case RSUB: case LDCH: case STCH: case ADDF:  case SUBF:
        case MULF: case DIVF: case LDB:  case LDS:  case LDF:   case LDT:
        case STB:  case STS:  case STF:  case STT:  case COMPF: case LPS:
        case STI:  case RD:   case WD:   case TD:   case STSW:  case SSK: return true;
        default:                                                          return false;
    }
}
} // namespace Opcode
