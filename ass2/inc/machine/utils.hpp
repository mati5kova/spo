#pragma once
#include <istream>
#include <string>

// pomozne funkcije za branje .obj datotek
namespace utils {
std::string readString(std::istream &r, int len);

int readByte(std::istream &r); // 2 hex znaka

int readWord(std::istream &r); // 6 hex znakov
} // namespace Utils
