#include "machine/device.hpp"

#include <cstdint>
#include <fstream>

std::uint8_t InputDevice::read() {
    const int c = in_.get();
    return c == EOF ? 0 : static_cast<std::uint8_t>(c);
}

void OutputDevice::write(const std::uint8_t value) {
    out_.put(static_cast<char>(value));
    out_.flush();
}

FileDevice::FileDevice(const std::string &name) {
    constexpr auto mode = std::ios::in | std::ios::out | std::ios::binary;
    file_.open(name, mode);
    if (!file_.is_open()) {
        // file ne obstaja -> zato ga ustvari, zapri in ponovno odpri za in/out
        file_.open(name, std::ios::out | std::ios::binary);
        file_.close();
        file_.open(name, mode);
    }
}

bool FileDevice::test() {
    return file_.is_open();
}

std::uint8_t FileDevice::read() {
    const int c = file_.get();
    return c == EOF ? 0 : static_cast<std::uint8_t>(c);
}

void FileDevice::write(const std::uint8_t value) {
    file_.put(static_cast<char>(value));
    file_.flush();
}
