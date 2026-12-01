#pragma once
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <istream>
#include <memory>
#include <mutex>
#include <optional>
#include <span>
#include <string>
#include <thread>

#include "machine/device.hpp"
#include "machine/registers.hpp"

// velikost naslovnega prostora (zadnji veljaven naslov je MAX_ADDRESS - 1)
static constexpr std::uint32_t MAX_ADDRESS = (1UL << 20);
static constexpr std::uint32_t MIN_FREQ = 1U; // 1Hz
static constexpr std::uint32_t MAX_FREQ = 200000000U; // 200MHz

class Machine {
public:
    Machine();

    // registri
    Word48 getReg(int reg) const;
    void setReg(int reg, Word24 val);
    void setReg(int reg, std::int32_t val);

    Word24 getA() const;  void setA(Word24 val);
    Word24 getX() const;  void setX(Word24 val);
    Word24 getL() const;  void setL(Word24 val);
    Word24 getB() const;  void setB(Word24 val);
    Word24 getS() const;  void setS(Word24 val);
    Word24 getT() const;  void setT(Word24 val);
    Word48 getF() const;  void setF(Word48 val);
    Word24 getPC() const; void setPC(Word24 val);
    Word24 getSW() const; void setSW(Word24 val);
    Word24 getCC() const; void setCC(Word24 cc);


    // pomnilnik
    using LRACCESSED_T = std::optional<std::pair<std::uint32_t, std::uint32_t>>;
    LRACCESSED_T lastRead_{}, lastWrite_{}, currInstruction_{}; // zadnje branje / pisanje / instruction
    LRACCESSED_T getLastRead() const noexcept;
    LRACCESSED_T getLastWrite() const noexcept;
    LRACCESSED_T getCurrInstruction() const noexcept;
    std::uint8_t getByte(std::uint32_t addr);
    std::span<const std::uint8_t> getBytes(std::uint32_t addr, std::uint32_t amount) const;
    void setByte(std::uint32_t addr, std::uint8_t val);
    Word24 getWord24(std::uint32_t addr);
    void setWord24(std::uint32_t addr, Word24 val);
    Word48 getWord48(std::uint32_t addr) const;
    void setWord48(std::uint32_t addr, Word48 val);

    // naprave (0 = stdin, 1 = stdout, 2 = stderr, >2 = FileDevice)
    Device &getDevice(std::uint8_t num);
    void setDevice(std::uint8_t num, std::unique_ptr<Device> device);

    // obravnava tezav
    void notImplemented(const std::string& mnemonic);
    void invalidOpcode(int opcode);
    void invalidAddressing();
    void setErrorStream(std::ostream& stream);

    // halt
    void halt() ;
    bool isHalted() const noexcept;

    // izvajalnik
    int fetch();
    void execute();
    static bool execF1(int opcode);
    bool execF2(int opcode, int operand);
    bool execSICF3F4(std::uint32_t opcode, std::uint32_t ni, std::uint32_t operand);

    // ura
    void start();
    void stop();
    void step();
    void reset(std::istream &reader);
    bool isRunning() const noexcept;
    std::uint32_t getSpeed() const noexcept;
    void setSpeed(std::uint32_t hz);
    void incSpeed(std::uint32_t hz = 1000U);
    void decSpeed(std::uint32_t hz = 1000U);

    // nalagalnik
    bool loadSection(std::istream& reader);

    // mutex getter
    std::mutex &stateMutex() const noexcept;

    ~Machine();

private:
    // vrednost operanda za ukaze, ki berejo besedo (immediate -> operand, sicer mem[operand])
    Word24 operandWord24_(std::uint32_t ni, std::uint32_t operand);
    // vrednost operanda za ukaze, ki berejo bajt (immediate -> operand & 0xFF, sicer mem[operand])
    std::uint8_t operandByte_(std::uint32_t ni, std::uint32_t operand);

    Registers regs_;
    std::array<std::uint8_t, MAX_ADDRESS> memory_{};
    std::array<std::unique_ptr<Device>, 256> devices_;
    std::ostream *err_ = &std::cerr;

    std::jthread clock_;
    std::atomic_bool running_{false};
    std::atomic_bool halted_{false};
    void clockLoop_(const std::stop_token& stopToken);

    std::atomic_uint32_t speedHz_{10000};

    mutable std::mutex stateMutex_;
};
