#include "machine/machine.hpp"

#include <algorithm>
#include <cassert>
#include <format>
#include <unistd.h>
#include <limits>
#include <span>

#include "machine/opcode.hpp"
#include "machine/utils.hpp"

Machine::Machine() {
    // ustvari stdin, stdout in stderr, ostale naprave se naredijo po potrebi
    devices_[0] = std::make_unique<InputDevice>(std::cin);
    devices_[1] = std::make_unique<OutputDevice>(std::cout);
    devices_[2] = std::make_unique<OutputDevice>(std::cerr);
}

// registri
Word48 Machine::getReg(const int reg) const {
    switch (reg) {
        case REG_A: return getA();
        case REG_X: return getX();
        case REG_L: return getL();
        case REG_B: return getB();
        case REG_S: return getS();
        case REG_T: return getT();
        case REG_F: return getF();
        case REG_PC: return getPC();
        case REG_SW: return getSW();
        default: exit(EXIT_FAILURE);
    }
}

void Machine::setReg(const int reg, const Word24 val) {
    switch (reg) {
        case REG_A: return setA(mask24(val));
        case REG_X: return setX(mask24(val));
        case REG_L: return setL(mask24(val));
        case REG_B: return setB(mask24(val));
        case REG_S: return setS(mask24(val));
        case REG_T: return setT(mask24(val));
        case REG_F: return setF(mask48(val));
        case REG_PC: return setPC(mask24(val));
        case REG_SW: return setSW(mask24(val));
        default: exit(EXIT_FAILURE);
    }
}

// predznaceno
void Machine::setReg(const int reg, const int32_t val) {
    switch (reg) {
        case REG_A: return setA(signed24(val));
        case REG_X: return setX(signed24(val));
        case REG_L: return setL(signed24(val));
        case REG_B: return setB(signed24(val));
        case REG_S: return setS(signed24(val));
        case REG_T: return setT(signed24(val));
        case REG_F: return setF(val); // TODO float obnasanje
        case REG_PC: return setPC(signed24(val));
        case REG_SW: return setSW(signed24(val));
        default: exit(EXIT_FAILURE);
    }
}

Word24 Machine::getA() const { return regs_.A; }
void Machine::setA(const Word24 val) { regs_.A = mask24(val); }

Word24 Machine::getX() const { return regs_.X; }
void Machine::setX(const Word24 val) { regs_.X = mask24(val); }

Word24 Machine::getL() const { return regs_.L; }
void Machine::setL(const Word24 val) { regs_.L = mask24(val); }

Word24 Machine::getB() const { return regs_.B; }
void Machine::setB(const Word24 val) { regs_.B = mask24(val); }

Word24 Machine::getS() const { return regs_.S; }
void Machine::setS(const Word24 val) { regs_.S = mask24(val); }

Word24 Machine::getT() const { return regs_.T; }
void Machine::setT(const Word24 val) { regs_.T = mask24(val); }

Word48 Machine::getF() const { return regs_.F; }
void Machine::setF(const Word48 val) { regs_.F = mask48(val); }

Word24 Machine::getPC() const { return regs_.PC; }
void Machine::setPC(const Word24 val) { regs_.PC = mask24(val); }

Word24 Machine::getSW() const { return regs_.SW; }
void Machine::setSW(const Word24 val) { regs_.SW = mask24(val); }

static constexpr Word24 CC_LT = 0x00;
static constexpr Word24 CC_EQ = 0x40;
static constexpr Word24 CC_GT = 0x80;
static constexpr Word24 CC_MASK = 0xC0;
Word24 Machine::getCC() const { return regs_.SW & CC_MASK; }
void Machine::setCC(const Word24 cc) { regs_.SW = (regs_.SW & ~CC_MASK) | (cc & CC_MASK); }

// primerjava je PREDZNACENA (24-bitni dvojiski komplement)
static Word24 calculateCC(const Word24 a, const Word24 b) {
    const auto sa = signed24(a);
    const auto sb = signed24(b);
    if (sa == sb) return CC_EQ;
    if (sa > sb) return CC_GT;
    return CC_LT;
}

Machine::LRACCESSED_T Machine::getLastRead() const noexcept { return lastRead_; }
Machine::LRACCESSED_T Machine::getLastWrite() const noexcept { return lastWrite_; }
Machine::LRACCESSED_T Machine::getCurrInstruction() const noexcept { return currInstruction_; }

// pomnilnik
uint8_t Machine::getByte(const std::uint32_t addr) {
    assert(addr < MAX_ADDRESS);
    lastRead_ = {addr, 1};
    return memory_[addr];
}

std::span<const std::uint8_t> Machine::getBytes(const std::uint32_t addr, const std::uint32_t amount) const {
    const auto start = std::min(addr, MAX_ADDRESS);
    return std::span{memory_}.subspan(
        start,
        std::min(amount, MAX_ADDRESS - start)
    );
}

void Machine::setByte(const std::uint32_t addr, const std::uint8_t val) {
    assert(addr < MAX_ADDRESS);
    lastWrite_ = {addr, 1};
    memory_[addr] = val;
}

Word24 Machine::getWord24(const std::uint32_t addr) {
    assert(addr <= MAX_ADDRESS - 3);
    lastRead_ = {addr, 3};

    const auto a = static_cast<std::uint32_t>(memory_[addr]);
    const auto b = static_cast<std::uint32_t>(memory_[addr + 1]);
    const auto c = static_cast<std::uint32_t>(memory_[addr + 2]);

    return mask24((a << 16) | (b << 8) | c);
}

void Machine::setWord24(const std::uint32_t addr, Word24 val) {
    assert(addr <= MAX_ADDRESS - 3);
    lastWrite_ = {addr, 3};

    val = mask24(val);

    memory_[addr] = (val >> 16) & 0xFF;
    memory_[addr + 1] = (val >> 8) & 0xFF;
    memory_[addr + 2] = val & 0xFF;
}

Word48 Machine::getWord48(const std::uint32_t addr) const {
    assert(addr <= MAX_ADDRESS - 6);

    const auto a = static_cast<std::uint64_t>(memory_[addr]);
    const auto b = static_cast<std::uint64_t>(memory_[addr + 1]);
    const auto c = static_cast<std::uint64_t>(memory_[addr + 2]);
    const auto d = static_cast<std::uint64_t>(memory_[addr + 3]);
    const auto e = static_cast<std::uint64_t>(memory_[addr + 4]);
    const auto f = static_cast<std::uint64_t>(memory_[addr + 5]);

    return mask48((a << 40) | (b << 32) | (c << 24) | (d << 16) | (e << 8) | f);
}

void Machine::setWord48(const std::uint32_t addr, Word48 val) {
    assert(addr <= MAX_ADDRESS - 6);

    val = mask48(val);

    memory_[addr] = (val >> 40) & 0xFF;
    memory_[addr + 1] = (val >> 32) & 0xFF;
    memory_[addr + 2] = (val >> 24) & 0xFF;
    memory_[addr + 3] = (val >> 16) & 0xFF;
    memory_[addr + 4] = (val >> 8) & 0xFF;
    memory_[addr + 5] = val & 0xFF;
}

// naprave
Device &Machine::getDevice(const std::uint8_t num) {
    if (!devices_[num].get()) {
        // naprava se ne obstaja (na zacetku obstajajo samo stdin, stdout in stderr)
        devices_[num] = std::make_unique<FileDevice>(std::format("{:02X}.dev", num));
    }
    return *devices_[num].get();
}

void Machine::setDevice(const std::uint8_t num, std::unique_ptr<Device> device) {
    devices_[num] = std::move(device);
}

// obravnava tezav
// vse tri izpisejo napako na err_ in ustavijo izvajanje
void Machine::notImplemented(const std::string &mnemonic) {
    *err_ << std::format("[PC=0x{:06X}] ukaz ni implementiran: {}\n", getPC(), mnemonic);
    halt(); // da ne moremo nadaljevati iz broken stanja
}

void Machine::invalidOpcode(const int opcode) {
    *err_ << std::format("[PC=0x{:06X}] neveljaven opcode: 0x{:02X}\n", getPC(), opcode);
    halt(); // -||-
}

void Machine::invalidAddressing() {
    *err_ << std::format("[PC=0x{:06X}] neveljavno naslavljanje\n", getPC());
    halt(); // -||-
}

void Machine::setErrorStream(std::ostream &stream) { err_ = &stream; }

void Machine::halt() {
    running_.store(false);
    halted_.store(true);
}

bool Machine::isHalted() const noexcept {
    return halted_.load();
}

// izvajalnik
int Machine::fetch() {
    const auto pc = getPC();
    assert(pc < MAX_ADDRESS);
    const auto byte = memory_[pc];
    setPC(pc + 1);
    currInstruction_->second += 1; // povecamo dolzino curr instructiona
    return static_cast<int>(byte);
}

void Machine::execute() {
    using namespace opcode;

    lastRead_.reset();
    lastWrite_.reset();
    currInstruction_ = {getPC(), 0};

    const auto byte0 = fetch();
    const auto op = byte0 & OP_MASK;

    if (isF1(op)) {
        if (const bool success = execF1(op); !success) {
            notImplemented(std::format("F1 opcode 0x{:02X}", op));
        }
        return;
    }

    if (isF2(op)) {
        const auto operand = fetch();
        if (const bool success = execF2(op, operand); !success) {
            notImplemented(std::format("F2 opcode 0x{:02X}", op));
        }
        return;
    }

    if (isF3F4(op)) {
        const auto byte1 = fetch();
        const auto byte2 = fetch();

        const auto n = byte0 & 0b0000'0010;
        const auto i = byte0 & 0b0000'0001;
        const auto x = byte1 & 0b1000'0000;
        const auto b = byte1 & 0b0100'0000;
        const auto p = byte1 & 0b0010'0000;
        const auto e = byte1 & 0b0001'0000;

        // target address
        std::uint32_t TA = 0;

        // backwards compatibility: SIC ukaz
        if (!n && !i) {
            TA = ((byte1 & 0b0111'1111) << 8) | byte2;
        } else if (e) {
            if (b || p) {
                invalidAddressing();
                return;
            }

            const auto byte3 = fetch();
            TA = ((byte1 & 0b0000'1111) << 16) | (byte2 << 8) | byte3;
        } else if (!e) {
            // F3
            const auto disp = ((byte1 & 0b0000'1111) << 8) | byte2;

            if (!b && !p) {
                // direct mode; TA = disp [0, 4095]
                assert(0 <= disp && disp <= 4095);
                TA = disp;
            } else if (!b && p) {
                // PC-relative; TA = PC + signed12 disp
                const auto pc = getPC();

                // sign extendamo 12bitni displacement
                const int delta =
                        (disp & 0x800) // ce je displacement predznacen (-)
                            ? static_cast<int>(disp) - 0x1000
                            : static_cast<int>(disp);

                const int target = static_cast<int>(pc) + delta;

                assert(target >= 0 && target < MAX_ADDRESS);

                TA = static_cast<uint32_t>(target);
            } else if (b && !p) {
                // bazno-relativno; TA = B + unsigned disp
                const auto B = getB();
                const auto baseJump = B + static_cast<unsigned int>(disp);
                assert(baseJump < MAX_ADDRESS);
                TA = baseJump;
            } else if (b && p) {
                // invalid
                return invalidAddressing();
            }
        }

        if (x) {
            // indeksno naslavljanje za vse enako
            TA += getX();
        }
        TA = mask24(TA);

        // n|i
        // 11 (00 za SIC) mode=simple -> operand = TA (naslov operanda)
        // 01 mode = immediate -> operand = TA (ze vrednost)
        // 10 mode = indirect -> operand = mem[TA] (naslov operanda je zapisan na TA)
        // v vrednost ga po potrebi pretvori execSICF3F4 (glej operandWord24_)

        std::uint32_t operand = TA;

        // samo za posredno naslavljanje najprej enkrat dereferenciramo da je potem logika v exec...F3/4 bolj enostavna
        // saj je uniformno za vse load ukaze
        if (n && !i) {
            operand = getWord24(TA);
        }

        if (const bool success = execSICF3F4(op, n | i, operand); !success) {
            notImplemented(std::format("SIC/F3/F4 opcode 0x{:02X}", op));
        }
        return;
    }

    invalidOpcode(byte0);
}

// vrednost operanda za ukaze, ki BEREJO besedo (LDA, LDX, LDT, ..., ADD, COMP, ...):
// immediate (ni == 01) -> operand je ze vrednost, sicer -> beseda na naslovu operand
Word24 Machine::operandWord24_(const std::uint32_t ni, const std::uint32_t operand) {
    return ni == 0b01 ? mask24(operand) : getWord24(operand);
}

// vrednost operanda za ukaze, ki BEREJO en bajt (LDCH, RD/WD/TD - stevilka naprave):
// immediate (ni == 01) -> spodnji bajt operanda, sicer -> bajt na naslovu operand
std::uint8_t Machine::operandByte_(const std::uint32_t ni, const std::uint32_t operand) {
    return ni == 0b01 ? static_cast<std::uint8_t>(operand & 0xFFU) : getByte(operand);
}

void Machine::clockLoop_(const std::stop_token &stopToken) {
    using namespace std::chrono;
    auto last = steady_clock::now();
    double owedInstrCount = 0;

    while (!stopToken.stop_requested() && running_) {
        std::this_thread::sleep_for(10ms);
        const auto now = steady_clock::now();
        const double hz = getSpeed();
        // duration<double> = sekunde; cap vsaj 1, sicer pod 20 Hz nikoli ne pride do 1
        owedInstrCount = std::min(
            owedInstrCount + duration<double>(now - last).count() * hz,
            std::max(hz * 0.05, 1.0)
        );
        last = now;

        std::scoped_lock lock(stateMutex_);
        for (; owedInstrCount >= 1 && running_ && !halted_; owedInstrCount -= 1.0) {
            execute();
        }
    }
    running_.store(false);
}

bool Machine::execF1(const int opcode) {
    using namespace opcode;
    switch (opcode) {
        case FLOAT:
        case FIX:
        case NORM:
        case SIO:
        case HIO:
        case TIO:
        default: return false;
    }
}

bool Machine::execF2(const int opcode, const int operand) {
    using namespace opcode;

    const auto r1 = (operand & 0x00F0) >> 4;
    const auto r2 = (operand & 0x0F);

    const auto r1val = [&] { return mask24(static_cast<Word24>(getReg(r1))); };
    const auto r2val = [&] { return mask24(static_cast<Word24>(getReg(r2))); };

    switch (opcode) {
        case ADDR: {
            setReg(r2, mask24(r1val() + r2val()));
            return true;
        }
        case SUBR: {
            setReg(r2, mask24(r2val() - r1val()));
            return true;
        }
        case MULR: {
            setReg(r2, mask24(r1val() * r2val()));
            return true;
        }
        case DIVR: {
            setReg(r2, signed24(r2val()) / signed24(r1val()));
            return true;
        }
        case COMPR: {
            const auto a = signed24(r1val());
            const auto b = signed24(r2val());

            setCC(calculateCC(a, b));
            return true;
        }
        case SHIFTL: {
            // poglej papir dokumentacijo
            // SHIFTL A, 0 je invalid instruction
            // r2 = n - 1
            // ne more biti uporabljeno npr. kot NOP
            const auto n = r2 + 1; // [1, 16]
            auto val = r1val();

            for (int i = 0; i < n; i++) {
                const std::uint32_t bitToWrap = (val >> 23) & 1U;
                val = ((val << 1) & 0xFFFFFFU) | bitToWrap;
            }

            setReg(r1, mask24(val));
            return true;
        }
        case SHIFTR: {
            auto val = r1val();
            const auto sign = (val >> 23) & 1U;
            const auto n = r2 + 1; // -||-

            val >>= n;
            if (sign) {
                val |= (0x00FFFFFFU << (24 - n));
            }

            setReg(r1, mask24(val));
            return true;
        }
        case RMO: {
            setReg(r2, r1val());
            return true;
        }
        case SVC: return false;
        case CLEAR: {
            setReg(r1, 0);
            return true;
        }
        case TIXR: {
            setX(getX() + 1U);
            const auto x = getX();
            const auto val = r1val();

            setCC(calculateCC(x, val));
            return true;
        }
        default: return false;
    }
}

bool Machine::execSICF3F4(const std::uint32_t opcode, const std::uint32_t ni, const std::uint32_t operand) {
    using namespace opcode;

    switch (opcode) {
        case LDA: {
            setA(operandWord24_(ni, operand));
            return true;
        }
        case LDX: {
            setX(operandWord24_(ni, operand));
            return true;
        }
        case LDL: {
            setL(operandWord24_(ni, operand));
            return true;
        }
        case STA: {
            setWord24(operand, getA());
            return true;
        }
        case STX: {
            setWord24(operand, getX());
            return true;
        }
        case STL: {
            setWord24(operand, getL());
            return true;
        }
        case ADD: {
            setA(mask24(getA() + operandWord24_(ni, operand)));
            return true;
        }
        case SUB: {
            setA(mask24(getA() - operandWord24_(ni, operand)));
            return true;
        }
        case MUL: {
            setA(mask24(getA() * operandWord24_(ni, operand)));
            return true;
        }
        case DIV: {
            setA(mask24(signed24(getA()) / signed24(operandWord24_(ni, operand))));
            return true;
        }
        case COMP: {
            const auto a = getA();
            const auto b = operandWord24_(ni, operand);

            setCC(calculateCC(a, b));
            return true;
        }
        case TIX: {
            setX(getX() + 1);
            const auto x = getX();
            const auto val = operandWord24_(ni, operand);

            setCC(calculateCC(x, val));
            return true;
        }
        // skoki: operand je ze ciljni naslov (posredno je razreseno v execute),
        // zato setPC(operand) in NE operandWord24_ (logicno)
        case JEQ: {
            if (getCC() == CC_EQ) setPC(operand);
            return true;
        }
        case JGT: {
            if (getCC() == CC_GT) setPC(operand);
            return true;
        }
        case JLT: {
            if (getCC() == CC_LT) setPC(operand);
            return true;
        }
        case J: {
            if (operand == getPC() - 3) {
                // halt J halt: 0x3F2FFD
                halt();
                return true;
            }
            setPC(operand);
            return true;
        }
        case AND: {
            setA(mask24(getA() & operandWord24_(ni, operand)));
            return true;
        }
        case OR: {
            setA(mask24(getA() | operandWord24_(ni, operand)));
            return true;
        }
        case JSUB: {
            setL(getPC());
            setPC(operand);
            return true;
        }
        case RSUB: {
            setPC(getL());
            return true;
        }
        case LDCH: {
            setA(mask24((getA() & ~0xFFU) | operandByte_(ni, operand)));
            return true;
        }
        case STCH: {
            setByte(operand, getA() & 0xFFU);
            return true;
        }
        case ADDF: return false;
        case SUBF: return false;
        case MULF: return false;
        case DIVF: return false;
        case LDB: {
            setB(operandWord24_(ni, operand));
            return true;
        }
        case LDS: {
            setS(operandWord24_(ni, operand));
            return true;
        }
        case LDF: return false;
        case LDT: {
            setT(operandWord24_(ni, operand));
            return true;
        }
        case STB: {
            setWord24(operand, getB());
            return true;
        }
        case STS: {
            setWord24(operand, getS());
            return true;
        }
        case STF: {
            setWord48(operand, getF());
            return true;
        }
        case STT: {
            setWord24(operand, getT());
            return true;
        }
        case COMPF: return false;
        case LPS: return false;
        case STI: return false;
        case RD: {
            const std::uint8_t deviceId = operandByte_(ni, operand);
            auto &device = getDevice(deviceId);

            const auto data = device.read();

            setA(mask24((getA() & ~0xFFU) | data));
            return true;
        }
        case WD: {
            const std::uint8_t deviceId = operandByte_(ni, operand);
            auto &device = getDevice(deviceId);

            device.write(getA() & 0xFFU);
            return true;
        }
        case TD: {
            const std::uint8_t deviceId = operandByte_(ni, operand);
            auto &device = getDevice(deviceId);

            // pripravljena -> CC = LT, ni pripravljena -> CC = EQ (program caka z JEQ)
            setCC(device.test() ? CC_LT : CC_EQ);
            return true;
        }
        case STSW: {
            setWord24(operand, getSW());
            return true;
        }
        case SSK: return false;
        default: return false;
    }

    return false;
}

// ura
void Machine::start() {
    // dovoli automatic run samo ce ni halted in ni running
    if (halted_ || running_) return;

    running_.store(true);

    clock_ = std::jthread([this](const std::stop_token &token) {
        clockLoop_(token);
    });
}

void Machine::stop() {
    running_.store(false);
    clock_ = {};
}

void Machine::step() {
    // stop() MORA biti pred zaklepom: caka na konec niti ure, ta pa caka na isti mutex -> deadlock
    stop();

    std::scoped_lock lock(stateMutex_);

    if (halted_) return;

    execute();
}

void Machine::reset(std::istream &reader) {
    stop();

    std::scoped_lock lock(stateMutex_);

    memory_.fill(0);

    lastRead_.reset();
    lastWrite_.reset();
    currInstruction_.reset();

    regs_ = {};

    reader.clear();
    reader.seekg(0);

    loadSection(reader);
}

bool Machine::isRunning() const noexcept { return running_.load(); }
std::uint32_t Machine::getSpeed() const noexcept { return speedHz_.load(); }

// vse spremembe frekvence gredo cez setSpeed -> vedno na intevalu [MIN_FREQ, MAX_FREQ]
void Machine::setSpeed(const std::uint32_t hz) {
    speedHz_.store(std::clamp(hz, MIN_FREQ, MAX_FREQ));
}

void Machine::incSpeed(const std::uint32_t hz) {
    const std::uint64_t next = std::uint64_t{speedHz_.load()} + hz; // 64-bit: brez overflowa
    setSpeed(static_cast<std::uint32_t>(std::min<std::uint64_t>(next, MAX_FREQ)));
}

void Machine::decSpeed(const std::uint32_t hz) {
    const auto current = speedHz_.load();
    setSpeed(current > hz ? current - hz : MIN_FREQ);
}

// nalagalnik
bool Machine::loadSection(std::istream &reader) {
    bool seenHeader = false;
    halted_.store(false);
    running_.store(false);

    while (true) {
        const int c = reader.get();
        if (c == EOF) return false; // konec datoteke brez zapisa E (END first)
        if (c == '\n' || c == '\r') continue; // preskoci konce vrstic

        switch (c) {
            // H ime(6) zacetek(6) dolzina(6)
            case 'H': {
                std::string name = utils::readString(reader, 6);
                const int start = utils::readWord(reader);
                const int length = utils::readWord(reader);

                if (name.size() != 6 || start < 0 || length < 0) return false;

                if (static_cast<std::uint32_t>(start) + length > MAX_ADDRESS) return false;

                seenHeader = true;
                break;
            }
            // T naslov(6) dolzina(2) bajti(2*dolzina)
            case 'T': {
                if (!seenHeader) return false;

                const int addr = utils::readWord(reader);
                const int len = utils::readByte(reader);

                // dosezen EOF verjetno
                if (addr < 0 || len < 0) return false;

                // hocemo pisati izven pomnilnika
                if (static_cast<std::uint32_t>(addr) + len > MAX_ADDRESS) return false;

                for (int i = 0; i < len; i++) {
                    const int b = utils::readByte(reader);
                    if (b < 0) return false;

                    //setByte(addr + i, static_cast<std::uint8_t>(b));
                    memory_[addr + i] = b;
                }
                break;
            }
            case 'M': // relokacija - absolutni nalagalnik jo ignorira
            case 'D': // EXTDEF
            case 'R': // EXTREF
                // samo skippaj do konca vrstice
                reader.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                break;
            // E naslov prvega ukaza(6)
            case 'E': {
                if (!seenHeader) return false;

                const int firstInstruction = utils::readWord(reader);
                if (firstInstruction < 0) return false;

                setPC(static_cast<Word24>(firstInstruction));

                return true;
            }
            default:
                return false; // neznan tip zapisa
        }
    }
}

std::mutex &Machine::stateMutex() const noexcept {
    return stateMutex_;
}

Machine::~Machine() {
    stop();
}
