#pragma once
#include <cstdint>
#include <fstream>
#include <string>



// primitivna naprava ki ne dela nic
class Device {
public:
    virtual ~Device() = default;

    virtual bool test() { return true; }

    virtual std::uint8_t read() { return 0; }

    virtual void write(std::uint8_t value) {
    }
};

class InputDevice : public Device {
public:
    explicit InputDevice(std::istream &in)
        : in_(in) {
    }

    std::uint8_t read() override;

private:
    std::istream &in_;
};

class OutputDevice : public Device {
public:
    explicit OutputDevice(std::ostream &out)
        : out_(out) {
    }

    void write(std::uint8_t value) override;

private:
    std::ostream &out_;
};

class FileDevice : public Device {
public:
    explicit FileDevice(const std::string &name);

    bool test() override;

    std::uint8_t read() override;

    void write(std::uint8_t value) override;

private:
    std::fstream file_;
};
