#include "machine/utils.hpp"

namespace utils {
// pretvori en hex znak v vrednost 0-15, ob neveljavnem znaku (ali EOF) vrne -1
static int hexDigit(const int c) {
    if ('0' <= c && c <= '9') return c - '0';
    if ('a' <= c && c <= 'f') return c - 'a' + 10;
    if ('A' <= c && c <= 'F') return c - 'A' + 10;
    return -1;
}

// prebere n hex znakov in vrne njihovo vrednost, ob napaki/EOF vrne -1
static int readHex(std::istream &r, const int n) {
    int num = 0;
    for (int i = 0; i < n; i++) {
        const int d = hexDigit(r.get());
        if (d < 0) return -1;

        num = num * 16 + d;
    }
    return num;
}

std::string readString(std::istream &r, const int len) {
    std::string s;
    s.reserve(len);

    for (int i = 0; i < len; i++) {
        const int c = r.get();
        if (c == 0 || c == EOF) return s;

        s += static_cast<char>(c);
    }

    return s;
}

int readByte(std::istream &r) {
    return readHex(r, 2);
}

int readWord(std::istream &r) {
    return readHex(r, 6);
}
} // namespace Utils
